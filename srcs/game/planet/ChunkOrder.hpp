#pragma once

#include <cstddef>
#include <cstdint>
#include <glm/gtx/hash.hpp>
#include <glm/vec3.hpp>
#include <unordered_set>
#include <vector>

#include "concurrency/IThreadPool.hpp"

namespace game::planet {
	struct Viewer {
		glm::vec3 position{0.0f};
		glm::vec3 forward{0.0f, 0.0f, -1.0f};
	};

	enum class ChunkJob : std::uint8_t { Generate, Mesh };

	constexpr std::size_t defaultQueuedJobsPerWorker = 128;

	[[nodiscard]] glm::ivec3 chunkContaining(const glm::vec3& position);

	[[nodiscard]] float chunkOrderCost(glm::ivec3 chunk, const Viewer& viewer);

	[[nodiscard]] concurrency::Priority chunkJobPriority(ChunkJob job, float cost);

	[[nodiscard]] std::vector<glm::ivec3> mostUrgentChunks(const std::unordered_set<glm::ivec3>& chunks,
														   std::size_t count, const Viewer& viewer);

	[[nodiscard]] std::size_t jobQueueLimit(const concurrency::IThreadPool& pool, std::size_t jobsPerWorker);

	[[nodiscard]] std::size_t jobsToStart(std::size_t queueLimit, std::size_t unfinishedJobs);
}
