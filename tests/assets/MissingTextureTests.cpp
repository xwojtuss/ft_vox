#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "assets/MissingTexture.hpp"

namespace {
	using Texel = std::vector<std::uint8_t>;

	Texel texelAt(const assets::TextureData& texture, const std::uint32_t x, const std::uint32_t y) {
		const auto offset = static_cast<std::ptrdiff_t>(((static_cast<std::size_t>(y) * texture.width) + x) * 4);
		return {texture.pixels.begin() + offset, texture.pixels.begin() + offset + 4};
	}
}

SCENARIO("The missing texture is an opaque square of the requested size", "[assets][missing-texture]") {
	GIVEN("a requested size") {
		const std::uint32_t       size    = GENERATE(8U, 16U, 32U);
		const assets::TextureData texture = assets::missingTexture(size);

		THEN("it has that size and every texel is opaque") {
			REQUIRE(texture.width == size);
			REQUIRE(texture.height == size);
			REQUIRE(texture.pixels.size() == static_cast<std::size_t>(size) * size * 4);
			for (std::size_t alpha = 3; alpha < texture.pixels.size(); alpha += 4)
				REQUIRE(texture.pixels[alpha] == 255);
		}
	}
}

SCENARIO("Every face of the missing texture shows the same highway-yellow warning sign", "[assets][missing-texture]") {
	GIVEN("the default 64 x 64 missing texture, a 4 x 4 grid of 16 x 16 faces") {
		const assets::TextureData texture = assets::missingTexture();

		THEN("the sign is highway yellow with a black exclamation mark, on black") {
			REQUIRE(texelAt(texture, 7, 3) == Texel{0xFF, 0xB0, 0x00, 0xFF});
			REQUIRE(texelAt(texture, 7, 6) == Texel{0x00, 0x00, 0x00, 0xFF});
			REQUIRE(texelAt(texture, 0, 0) == Texel{0x00, 0x00, 0x00, 0xFF});
		}
		AND_THEN("every face is identical to the first") {
			for (std::uint32_t y = 0; y < 64; ++y)
				for (std::uint32_t x = 0; x < 64; ++x)
					REQUIRE(texelAt(texture, x, y) == texelAt(texture, x % 16, y % 16));
		}
	}
}
