#pragma once

#include <cstdint>

#include "assets/Resources.hpp"

namespace assets {
	[[nodiscard]] TextureData missingTexture(std::uint32_t size = 64);
}
