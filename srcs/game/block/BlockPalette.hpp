#pragma once

#include <vector>
#include <filesystem>

#include "Block.hpp"
#include "BlockData.hpp"
#include "nlohmann/json.hpp"

struct BlockPaletteEntry {
	game::BlockId id;
	std::string   name;
};

class BlockPalette {
private:
	std::vector<BlockPaletteEntry> m_entries;

	static constexpr std::string JSON_ID_KEY   = "id";
	static constexpr std::string JSON_NAME_KEY = "name";

public:
	BlockPalette() = default;
	explicit BlockPalette(std::vector<BlockPaletteEntry> entries);

	static bool jsonExists(std::filesystem::path p);

	static BlockPalette fromBlockDatas(const game::block::BlockDatas& blockDatas);

	[[nodiscard]] nlohmann::json serialize() const;
	static BlockPalette          deserialize(std::filesystem::path p);

	[[nodiscard]] std::optional<BlockPaletteEntry> getEntryById(game::BlockId id) const;
	[[nodiscard]] std::optional<BlockPaletteEntry> getEntryByName(const std::string& id) const;
};
