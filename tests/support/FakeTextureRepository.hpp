#pragma once

#include <string>
#include <string_view>

#include "assets/ITextureRepository.hpp"
#include "error/Exception.hpp"

namespace test {
	class FakeTextureRepository : public assets::ITextureRepository {
	public:
		assets::TextureData texture{};
		bool                isMissing = false;

		FakeTextureRepository() {
			texture.width     = 1;
			texture.height    = 1;
			texture.mipLevels = 1;
			texture.pixels    = {0, 0, 0, 255};
		}

		void loadPacks(const std::filesystem::path&) override {
		}

		[[nodiscard]] const assets::TextureData& get(const std::string_view id) const override {
			if (isMissing)
				throw error::AssetError(std::string(id), "texture id does not exist");
			return texture;
		}

		[[nodiscard]] const assets::TextureData* tryGet(std::string_view) const override {
			return isMissing ? nullptr : &texture;
		}
	};
}
