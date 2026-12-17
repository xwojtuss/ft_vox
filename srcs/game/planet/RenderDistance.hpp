#pragma once

#include <glm/vec3.hpp>
#include <vector>

namespace game::planet {
	using RenderDistance = glm::vec<3, unsigned short>;

	constexpr unsigned short defaultUnloadMargin = 1;

	[[nodiscard]] bool           coversNothing(const RenderDistance& distance);
	[[nodiscard]] bool           isWithinRenderDistance(glm::ivec3 chunkOffset, const RenderDistance& distance);
	[[nodiscard]] glm::ivec3     renderDistanceReach(const RenderDistance& distance);
	[[nodiscard]] RenderDistance widenedBy(const RenderDistance& distance, unsigned short chunksPerSide);
	[[nodiscard]] std::vector<glm::ivec3> chunkOffsetsWithin(const RenderDistance& distance);
}
