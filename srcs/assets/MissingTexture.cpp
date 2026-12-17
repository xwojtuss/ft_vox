#include "assets/MissingTexture.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace {
	using Texel = std::array<std::uint8_t, 4>;

	constexpr std::uint32_t designSize    = 16;
	constexpr std::uint32_t facesPerSide  = 4;
	constexpr Texel         highwayYellow = {0xFF, 0xB0, 0x00, 0xFF};
	constexpr Texel         black         = {0x00, 0x00, 0x00, 0xFF};

	bool isWarningSign(const int x, const int y) {
		const bool inTriangle  = y >= 2 && y <= 14 && std::abs((2 * x) - 15) <= y - 1;
		const bool exclamation = (x == 7 || x == 8) && ((y >= 5 && y <= 10) || y == 12 || y == 13);
		return inTriangle && !exclamation;
	}
}

assets::TextureData assets::missingTexture(const std::uint32_t size) {
	const std::uint32_t faceSize = std::max(size / facesPerSide, 1U);
	TextureData         texture{.width = size, .height = size, .mipLevels = 1, .pixels = {}, .pixelPerfect = true};

	for (std::uint32_t y = 0; y < size; ++y) {
		for (std::uint32_t x = 0; x < size; ++x) {
			const auto   designX = static_cast<int>((x % faceSize) * designSize / faceSize);
			const auto   designY = static_cast<int>((y % faceSize) * designSize / faceSize);
			const Texel& texel   = isWarningSign(designX, designY) ? highwayYellow : black;
			texture.pixels.insert(texture.pixels.end(), texel.begin(), texel.end());
		}
	}
	return texture;
}
