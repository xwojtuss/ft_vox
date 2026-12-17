#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

#include "error/Exception.hpp"
#include "game/block/BlockData.hpp"
#include "game/block/BlockPalette.hpp"
#include "game/block/FsBlockRepository.hpp"
#include "support/Blocks.hpp"
#include "support/FakeTextureRepository.hpp"
#include "support/TemporaryDirectory.hpp"

namespace {
	game::block::BlockDatas makeBlocks() {
		game::block::BlockDatas blocks;

		game::block::BlockData dirt;
		dirt.blockName = "dirt";
		dirt.packName  = "base";
		blocks.add(dirt);

		game::block::BlockData lava;
		lava.blockName = "lava";
		lava.packName  = "custom";
		blocks.add(lava);

		return blocks;
	}

	std::string blockJson(const std::string& prettyName) {
		return R"({ "prettyName": ")" + prettyName + R"(", "isUnique": false })";
	}
}

SCENARIO("A block palette round-trips through JSON", "[block][palette]") {
	GIVEN("a registry with pack-qualified blocks") {
		const game::block::BlockDatas blocks  = makeBlocks();
		const BlockPalette            palette = BlockPalette::fromBlockDatas(blocks);

		THEN("the palette keeps every id and pack-qualified name, with air implicit at id zero") {
			REQUIRE(palette.entries().size() == 2);
			REQUIRE(palette.entries().at(0).id == 1);
			REQUIRE(palette.entries().at(0).name == "base:dirt");
			REQUIRE(palette.entries().at(1).id == 2);
			REQUIRE(palette.entries().at(1).name == "custom:lava");
		}

		WHEN("it is written and read back") {
			const test::TemporaryDirectory directory("palette");
			const std::filesystem::path    path = directory.path() / "blocks.json";

			palette.save(path);
			const BlockPalette restored = BlockPalette::deserialize(path);

			THEN("the ids and names are unchanged") {
				REQUIRE(restored.entries().size() == palette.entries().size());
				for (std::size_t i = 0; i < palette.entries().size(); ++i) {
					REQUIRE(restored.entries().at(i).id == palette.entries().at(i).id);
					REQUIRE(restored.entries().at(i).name == palette.entries().at(i).name);
				}
			}
		}
	}
}

SCENARIO("A corrupt block palette is reported", "[block][palette]") {
	GIVEN("a file that is not valid JSON") {
		const test::TemporaryDirectory directory("palette-corrupt");
		const std::filesystem::path    path = directory.path() / "blocks.json";
		directory.write("blocks.json", "{ not json");

		THEN("deserializing throws an asset error") {
			REQUIRE_THROWS_AS(BlockPalette::deserialize(path), error::AssetError);
		}
	}
}

SCENARIO("Id zero is reserved and cannot be stored in a palette", "[block][palette]") {
	GIVEN("a palette that tries to save a block at id zero") {
		const test::TemporaryDirectory directory("palette-air");
		const std::filesystem::path    path = directory.path() / "blocks.json";
		directory.write("blocks.json", R"([{ "id": 0, "name": "air" }])");

		THEN("deserializing throws an asset error") {
			REQUIRE_THROWS_AS(BlockPalette::deserialize(path), error::AssetError);
		}
	}
}

SCENARIO("A palette fixes the id order and keeps missing blocks", "[block][repository][palette]") {
	GIVEN("a pack with two blocks") {
		const test::TemporaryDirectory pack("palette-order");
		test::FakeTextureRepository    textures;
		FsBlockRepository              repository(textures, test::makeCubeMesh());

		pack.write("blocks/base/dirt.json", blockJson("dirt"));
		pack.write("blocks/base/gravel.json", blockJson("gravel"));
		pack.write("blocks/custom/lava.json", blockJson("lava"));

		WHEN("a palette puts lava first and references an uninstalled block") {
			const BlockPalette palette(
				std::vector<BlockPaletteEntry>{{1, "custom:lava"}, {2, "custom:missing"}, {3, "base:dirt"}});

			repository.loadBlocks(pack.path(), palette);

			THEN("names follow the palette ids, then the remaining blocks are appended") {
				REQUIRE(repository.names() ==
						std::vector<std::string>{"custom:lava", "custom:missing", "base:dirt", "base:gravel"});
			}
			AND_THEN("the uninstalled block becomes a placeholder") {
				REQUIRE(repository.get("custom:missing").isPlaceholder);
			}
			AND_THEN("the placeholder is a cube that asks for a texture under its own name") {
				const game::block::BlockData& missing = repository.get("custom:missing");

				REQUIRE(missing.meshData.vertices.size() == test::makeCubeMesh().vertices.size());
				REQUIRE(missing.textureId == "custom:missing");
			}
		}
	}
}
