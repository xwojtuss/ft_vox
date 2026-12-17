#include "ecs/system/types/ChunkStreamSystem.hpp"
#include "ecs/Registry.hpp"

#include <optional>
#include <utility>

#include "error/Assert.hpp"

using namespace ecs;

ChunkStreamSystem::ChunkStreamSystem(Registry& registry, concurrency::IThreadPool& pool, profiling::ServerStats& stats,
									 const game::Seed seed, const game::planet::ChunkStreamSettings settings) :
	m_streamer(registry.getSystemManager().getDispatcher(), pool, stats, seed, settings) {
}

void ChunkStreamSystem::onSimulate([[maybe_unused]] const SimulateEvent& event) {
	std::optional<game::planet::Viewer> loader;
	for (auto&& [entity, transform]: entities()) {
		DEBUG_ASSERT(!loader.has_value(), "only one chunk loader is supported", std::to_underlying(entity));
		loader = game::planet::Viewer{.position = transform.position, .forward = transform.forward()};
	}

	if (loader.has_value())
		m_streamer.setViewer(*loader);
	m_streamer.update();
}

void ChunkStreamSystem::bindEvents(Dispatcher& dispatcher) {
	dispatcher.subscribe(this, &ChunkStreamSystem::onSimulate);
}
