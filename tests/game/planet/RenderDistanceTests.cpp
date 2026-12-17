#include <catch2/catch_test_macros.hpp>

#include <vector>

#include "game/planet/RenderDistance.hpp"
#include "support/RenderArea.hpp"

using game::planet::chunkOffsetsWithin;
using game::planet::isWithinRenderDistance;
using game::planet::RenderDistance;
using game::planet::renderDistanceReach;
using game::planet::widenedBy;

SCENARIO("The render distance is an ellipsoid of chunks around the player", "[render-distance]") {
	GIVEN("the same render distance on every axis") {
		constexpr RenderDistance sphere = {6, 6, 6};

		THEN("the chunk the player stands in is inside") {
			REQUIRE(isWithinRenderDistance({0, 0, 0}, sphere));
		}
		AND_THEN("the chunks as far away as half the render distance are inside on every axis") {
			REQUIRE(isWithinRenderDistance({3, 0, 0}, sphere));
			REQUIRE(isWithinRenderDistance({0, -3, 0}, sphere));
			REQUIRE(isWithinRenderDistance({0, 0, 3}, sphere));
		}
		AND_THEN("chunks beyond that are outside") {
			REQUIRE_FALSE(isWithinRenderDistance({4, 0, 0}, sphere));
			REQUIRE_FALSE(isWithinRenderDistance({0, 0, -4}, sphere));
		}
		AND_THEN("the corners of the surrounding box are outside") {
			REQUIRE_FALSE(isWithinRenderDistance({3, 3, 3}, sphere));
			REQUIRE_FALSE(isWithinRenderDistance({3, 3, 0}, sphere));
		}
		AND_THEN("chunks diagonally inside the sphere are inside") {
			REQUIRE(isWithinRenderDistance({2, 2, 2}, sphere));
			REQUIRE(isWithinRenderDistance({-2, 2, -2}, sphere));
		}
	}

	GIVEN("a shorter render distance vertically than horizontally") {
		constexpr RenderDistance flattened = {10, 2, 10};

		THEN("the area reaches further sideways than up and down") {
			REQUIRE(isWithinRenderDistance({5, 0, 0}, flattened));
			REQUIRE(isWithinRenderDistance({0, 1, 0}, flattened));
			REQUIRE_FALSE(isWithinRenderDistance({0, 2, 0}, flattened));
			REQUIRE_FALSE(isWithinRenderDistance({5, 1, 0}, flattened));
		}
	}

	GIVEN("a render distance of 1 on every axis") {
		THEN("only the player's own chunk is inside") {
			REQUIRE(isWithinRenderDistance({0, 0, 0}, {1, 1, 1}));
			REQUIRE_FALSE(isWithinRenderDistance({1, 0, 0}, {1, 1, 1}));
		}
	}

	GIVEN("a render distance of 0 on one axis") {
		THEN("nothing is inside, not even the player's own chunk") {
			REQUIRE_FALSE(isWithinRenderDistance({0, 0, 0}, {0, 6, 6}));
			REQUIRE_FALSE(isWithinRenderDistance({0, 0, 0}, {6, 6, 0}));
		}
	}
}

SCENARIO("The reach of a render distance is the box that holds its ellipsoid", "[render-distance]") {
	GIVEN("render distances counted across") {
		THEN("the reach is half of them in every direction, rounded down") {
			REQUIRE(renderDistanceReach({6, 4, 2}) == glm::ivec3(3, 2, 1));
			REQUIRE(renderDistanceReach({7, 1, 0}) == glm::ivec3(3, 0, 0));
		}
	}
}

SCENARIO("Widening a render distance adds whole chunks on every side", "[render-distance]") {
	GIVEN("an even and an odd render distance") {
		constexpr RenderDistance even = {4, 2, 4};
		constexpr RenderDistance odd  = {5, 3, 5};

		THEN("one more chunk per side reaches one chunk further, whatever the parity") {
			REQUIRE(renderDistanceReach(widenedBy(even, 1)) == renderDistanceReach(even) + 1);
			REQUIRE(renderDistanceReach(widenedBy(odd, 1)) == renderDistanceReach(odd) + 1);
		}
		AND_THEN("no extra chunk changes nothing") {
			REQUIRE(widenedBy(even, 0) == even);
		}
	}
}

SCENARIO("The chunks within a render distance are listed as offsets from the player", "[render-distance]") {
	GIVEN("a flattened render distance") {
		constexpr RenderDistance flattened = {6, 2, 6};

		THEN("exactly the chunks inside the ellipsoid are listed, each once") {
			const std::vector<glm::ivec3> offsets = chunkOffsetsWithin(flattened);

			REQUIRE(test::toSet(offsets) == test::renderAreaAround({0, 0, 0}, flattened));
			REQUIRE(offsets.size() == test::renderAreaSize(flattened));
		}
	}

	GIVEN("a render distance of 0 on one axis") {
		THEN("nothing is listed") {
			REQUIRE(chunkOffsetsWithin({6, 0, 6}).empty());
		}
	}
}
