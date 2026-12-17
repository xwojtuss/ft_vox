#include "game/planet/ChunkStreamer.hpp"

#include <ranges>
#include <utility>
#include <vector>

#include "error/Assert.hpp"
#include "game/planet/ChunkEvents.hpp"
#include "log/Log.hpp"

using namespace game::planet;

ChunkStreamer::ChunkStreamer(ecs::Dispatcher& dispatcher, concurrency::IThreadPool& pool, profiling::ServerStats& stats,
							 const Seed seed, const ChunkStreamSettings settings) :
	m_chunkLoader(seed), m_dispatcher(dispatcher), m_pool(pool), m_stats(stats), m_settings(settings),
	m_nearOffsets(chunkOffsetsWithin(settings.renderDistance)) {
	ASSERT(settings.queuedJobsPerWorker > 0, "a job queue of zero never starts any chunk generation");
}

ChunkStreamer::~ChunkStreamer() {
	for (const auto& token: m_inFlight | std::views::values)
		token.cancel();
	m_pool.waitUntilIdle();
}

void ChunkStreamer::setViewer(const Viewer& viewer) {
	m_viewer = viewer;
}

void ChunkStreamer::requestChunk(const glm::ivec3 chunkPosition) {
	concurrency::cancelAndErase(m_inFlight, chunkPosition);
	m_waiting.insert(chunkPosition);
	m_dispatcher.emit(ChunkRequestedEvent(chunkPosition));
}

bool ChunkStreamer::eraseLoadedChunk(const glm::ivec3 chunkPosition) {
	const auto chunk = m_chunks.find(chunkPosition);
	if (chunk == m_chunks.end())
		return false;

	m_chunkDataBytes -= chunk->second.dataBytes();
	m_chunks.erase(chunk);
	return true;
}

void ChunkStreamer::removeChunk(const glm::ivec3 chunkPosition) {
	const bool wasWaiting  = m_waiting.erase(chunkPosition) > 0;
	const bool wasInFlight = concurrency::cancelAndErase(m_inFlight, chunkPosition);
	const bool wasLoaded   = eraseLoadedChunk(chunkPosition);

	if (wasWaiting || wasInFlight || wasLoaded)
		m_dispatcher.emit(ChunkUnloadedEvent(chunkPosition));
}

void ChunkStreamer::update() {
	integrateGeneratedChunks();
	followViewer();
	startGenerationJobs();
	refreshStats();
}

void ChunkStreamer::followViewer() {
	if (!m_viewer.has_value())
		return;

	const glm::ivec3 viewerChunk = chunkContaining(m_viewer->position);
	if (m_viewerChunk == viewerChunk)
		return;
	m_viewerChunk = viewerChunk;

	if (coversNothing(m_settings.renderDistance))
		return;

	unloadFarChunks(viewerChunk);
	requestNearChunks(viewerChunk);
}

void ChunkStreamer::unloadFarChunks(const glm::ivec3 viewerChunk) {
	const RenderDistance keptDistance = widenedBy(m_settings.renderDistance, m_settings.unloadMargin);
	const auto           isFar        = [&](const glm::ivec3& position) {
        return !isWithinRenderDistance(position - viewerChunk, keptDistance);
	};

	std::vector<glm::ivec3> farChunks;
	const auto              collectFar = [&](const auto& positions) {
        for (const glm::ivec3& position: positions) {
            if (isFar(position))
                farChunks.push_back(position);
        }
	};
	collectFar(m_chunks | std::views::keys);
	collectFar(m_waiting);
	collectFar(m_inFlight | std::views::keys);

	for (const glm::ivec3& position: farChunks)
		removeChunk(position);
}

void ChunkStreamer::requestNearChunks(const glm::ivec3 viewerChunk) {
	for (const glm::ivec3& offset: m_nearOffsets) {
		const glm::ivec3 position = viewerChunk + offset;
		if (!m_chunks.contains(position) && !m_waiting.contains(position) && !m_inFlight.contains(position))
			requestChunk(position);
	}
}

void ChunkStreamer::integrateGeneratedChunks() {
	for (GeneratedChunk& result: m_generated->drain()) {
		--m_runningJobs;
		if (result.token.isCancelled())
			continue;
		if (!result.chunk) {
			giveUpOn(result.position);
			continue;
		}

		m_inFlight.erase(result.position);
		eraseLoadedChunk(result.position);
		const Chunk& stored = m_chunks.emplace(result.position, std::move(*result.chunk)).first->second;
		m_chunkDataBytes += stored.dataBytes();
		m_dispatcher.emit(ChunkLoadedEvent(result.position, stored));
	}
}

void ChunkStreamer::giveUpOn(const glm::ivec3 chunkPosition) {
	m_inFlight.erase(chunkPosition);
	logging::app().error("Chunk ({}, {}, {}) could not be generated; it is requested again when the player enters "
						 "another chunk",
						 chunkPosition.x, chunkPosition.y, chunkPosition.z);

	if (const auto loaded = m_chunks.find(chunkPosition); loaded != m_chunks.end())
		m_dispatcher.emit(ChunkLoadedEvent(chunkPosition, loaded->second));
	else
		m_dispatcher.emit(ChunkUnloadedEvent(chunkPosition));
}

void ChunkStreamer::startGenerationJobs() {
	const std::size_t count = jobsToStart(jobQueueLimit(m_pool, m_settings.queuedJobsPerWorker), m_runningJobs);
	if (m_waiting.empty() || count == 0)
		return;

	const Viewer viewer = m_viewer.value_or(Viewer{});
	for (const glm::ivec3& position: mostUrgentChunks(m_waiting, count, viewer)) {
		m_waiting.erase(position);
		submitGenerationJob(position, viewer);
	}
}

void ChunkStreamer::submitGenerationJob(const glm::ivec3 chunkPosition, const Viewer& viewer) {
	const concurrency::CancelToken token;
	m_inFlight[chunkPosition] = token;
	++m_runningJobs;

	m_pool.submit(chunkJobPriority(ChunkJob::Generate, chunkOrderCost(chunkPosition, viewer)),
				  [loader = &m_chunkLoader, chunkPosition, token, results = m_generated] {
					  results->pushOrFallback(
						  [&] {
							  return GeneratedChunk{.position = chunkPosition,
													.token    = token,
													.chunk    = token.isCancelled() ? nullptr
																					: loader->loadChunk(chunkPosition)};
						  },
						  {.position = chunkPosition, .token = token, .chunk = nullptr});
				  });
}

bool ChunkStreamer::isIdle() const {
	return m_waiting.empty() && m_inFlight.empty();
}

void ChunkStreamer::refreshStats() const {
	m_stats.loadedChunks      = m_chunks.size();
	m_stats.pendingGeneration = m_waiting.size() + m_inFlight.size();
	m_stats.chunkDataBytes    = m_chunkDataBytes;
}
