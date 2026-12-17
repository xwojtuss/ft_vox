#include "game/planet/RenderDistance.hpp"

#include <glm/geometric.hpp>
#include <glm/vector_relational.hpp>

using namespace game::planet;

glm::ivec3 game::planet::renderDistanceReach(const RenderDistance& distance) {
	return glm::ivec3(distance) / 2;
}

bool game::planet::coversNothing(const RenderDistance& distance) {
	return glm::any(glm::equal(distance, RenderDistance(0)));
}

bool game::planet::isWithinRenderDistance(const glm::ivec3 chunkOffset, const RenderDistance& distance) {
	if (coversNothing(distance))
		return false;

	const glm::vec3 radii  = glm::vec3(renderDistanceReach(distance)) + 0.5f;
	const glm::vec3 scaled = glm::vec3(chunkOffset) / radii;
	return glm::dot(scaled, scaled) <= 1.0f;
}

RenderDistance game::planet::widenedBy(const RenderDistance& distance, const unsigned short chunksPerSide) {
	return distance + RenderDistance(static_cast<unsigned short>(2 * chunksPerSide));
}

std::vector<glm::ivec3> game::planet::chunkOffsetsWithin(const RenderDistance& distance) {
	const glm::ivec3        reach = renderDistanceReach(distance);
	std::vector<glm::ivec3> offsets;

	for (int x = -reach.x; x <= reach.x; ++x) {
		for (int y = -reach.y; y <= reach.y; ++y) {
			for (int z = -reach.z; z <= reach.z; ++z) {
				if (isWithinRenderDistance({x, y, z}, distance))
					offsets.emplace_back(x, y, z);
			}
		}
	}
	return offsets;
}
