#pragma once

#include <cstddef>
#include <glm/gtx/hash.hpp>
#include <glm/vec3.hpp>
#include <unordered_map>
#include <utility>
#include <vector>

#include "ecs/system/Dispatcher.hpp"
#include "game/planet/ChunkEvents.hpp"

namespace test {
	class ChunkEventRecorder {
	public:
		std::vector<glm::ivec3>                                 requested;
		std::vector<std::pair<glm::ivec3, game::planet::Chunk>> loaded;
		std::vector<glm::ivec3>                                 unloaded;
		std::vector<game::planet::ChunkChangedEvent>            changed;
		std::unordered_map<glm::ivec3, game::planet::Chunk>     loadedNow;

		void listenTo(ecs::Dispatcher& dispatcher) {
			dispatcher.subscribe(this, &ChunkEventRecorder::onRequested);
			dispatcher.subscribe(this, &ChunkEventRecorder::onLoaded);
			dispatcher.subscribe(this, &ChunkEventRecorder::onUnloaded);
			dispatcher.subscribe(this, &ChunkEventRecorder::onChanged);
		}

		void onRequested(const game::planet::ChunkRequestedEvent& event) {
			requested.push_back(event.position);
		}

		void onLoaded(const game::planet::ChunkLoadedEvent& event) {
			loaded.emplace_back(event.position, event.chunk);
			loadedNow.insert_or_assign(event.position, event.chunk);
		}

		void onUnloaded(const game::planet::ChunkUnloadedEvent& event) {
			unloaded.push_back(event.position);
			loadedNow.erase(event.position);
		}

		void onChanged(const game::planet::ChunkChangedEvent& event) {
			changed.push_back(event);
		}

		[[nodiscard]] bool isLoaded(const glm::ivec3 position) const {
			return loadedNow.contains(position);
		}

		[[nodiscard]] std::size_t loadedDataBytes() const {
			std::size_t bytes = 0;
			for (const auto& [position, chunk]: loadedNow)
				bytes += chunk.dataBytes();
			return bytes;
		}
	};
}
