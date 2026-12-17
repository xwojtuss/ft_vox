#include "game/planet/ChunkOrder.hpp"

#include <algorithm>
#include <glm/geometric.hpp>
#include <iterator>
#include <tuple>

#include "game/planet/ChunkSize.hpp"

using namespace game::planet;

namespace {
	constexpr float behindPenaltyInChunks       = 4.0f;
	constexpr float fullPenaltyDistanceInChunks = 2.0f;
	constexpr float tinyLength                  = 1e-4f;

	constexpr unsigned int priorityLevelsPerJob   = 128;
	constexpr unsigned int lowestLevelOfJob       = priorityLevelsPerJob - 1;
	constexpr float        priorityLevelsPerChunk = 2.0f;

	constexpr std::size_t refillFraction = 4;

	constexpr glm::vec3 chunkSize = glm::vec3(chunkXSize, chunkYSize, chunkZSize);

	struct Candidate {
		float      cost{};
		glm::ivec3 chunk{};
	};

	[[nodiscard]] auto urgency(const Candidate& candidate) {
		return std::tuple(candidate.cost, candidate.chunk.x, candidate.chunk.y, candidate.chunk.z);
	}
}

glm::ivec3 game::planet::chunkContaining(const glm::vec3& position) {
	return {glm::floor(position / chunkSize)};
}

float game::planet::chunkOrderCost(const glm::ivec3 chunk, const Viewer& viewer) {
	const glm::vec3 center         = (glm::vec3(chunk) + 0.5f) * chunkSize;
	const glm::vec3 offsetInChunks = (center - viewer.position) / chunkSize;
	const float     distance       = glm::length(offsetInChunks);

	if (distance < tinyLength || glm::length(viewer.forward) < tinyLength)
		return distance;

	const float cosine = glm::dot(glm::normalize(viewer.forward), offsetInChunks / distance);
	const float behind = (1.0f - cosine) * 0.5f;
	const float ramp   = std::clamp(distance / fullPenaltyDistanceInChunks, 0.0f, 1.0f);

	return distance + (behindPenaltyInChunks * behind * ramp);
}

concurrency::Priority game::planet::chunkJobPriority(const ChunkJob job, const float cost) {
	const float        levels   = std::clamp(cost * priorityLevelsPerChunk, 0.0f, static_cast<float>(lowestLevelOfJob));
	const unsigned int nearness = lowestLevelOfJob - static_cast<unsigned int>(levels);
	const unsigned int firstLevel = job == ChunkJob::Mesh ? priorityLevelsPerJob : 0U;

	return static_cast<concurrency::Priority>(firstLevel + nearness);
}

std::vector<glm::ivec3> game::planet::mostUrgentChunks(const std::unordered_set<glm::ivec3>& chunks,
													   const std::size_t count, const Viewer& viewer) {
	std::vector<Candidate> candidates;
	candidates.reserve(chunks.size());
	for (const glm::ivec3& chunk: chunks)
		candidates.push_back({.cost = chunkOrderCost(chunk, viewer), .chunk = chunk});

	const auto kept = candidates.begin() + static_cast<std::ptrdiff_t>(std::min(count, candidates.size()));
	std::ranges::nth_element(candidates, kept, std::less{}, urgency);
	std::ranges::sort(candidates.begin(), kept, std::less{}, urgency);

	std::vector<glm::ivec3> urgent;
	urgent.reserve(static_cast<std::size_t>(kept - candidates.begin()));
	std::ranges::transform(candidates.begin(), kept, std::back_inserter(urgent), &Candidate::chunk);
	return urgent;
}

std::size_t game::planet::jobQueueLimit(const concurrency::IThreadPool& pool, const std::size_t jobsPerWorker) {
	return std::max<std::size_t>(1, pool.workerCount()) * jobsPerWorker;
}

std::size_t game::planet::jobsToStart(const std::size_t queueLimit, const std::size_t unfinishedJobs) {
	if (unfinishedJobs >= queueLimit)
		return 0;

	const std::size_t freeSlots = queueLimit - unfinishedJobs;
	return freeSlots >= std::max<std::size_t>(1, queueLimit / refillFraction) ? freeSlots : 0;
}
