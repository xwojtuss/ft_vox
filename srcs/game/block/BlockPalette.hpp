#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "BlockData.hpp"
#include "nlohmann/json.hpp"

struct BlockPaletteEntry {
	game::BlockId id;
	std::string   name;
};

class BlockPalette {
private:
	std::vector<BlockPaletteEntry> m_entries;

	static constexpr auto JSON_ID_KEY   = "id";
	static constexpr auto JSON_NAME_KEY = "name";

public:
	BlockPalette() = default;
	explicit BlockPalette(std::vector<BlockPaletteEntry> entries);

	[[nodiscard]] const std::vector<BlockPaletteEntry>& entries() const;

	[[nodiscard]] static bool jsonExists(const std::filesystem::path& path);

	[[nodiscard]] static BlockPalette fromBlockDatas(const game::block::BlockDatas& blockDatas);

	[[nodiscard]] nlohmann::json      serialize() const;
	[[nodiscard]] static BlockPalette deserialize(const std::filesystem::path& path);
	void                              save(const std::filesystem::path& path) const;

	[[nodiscard]] std::optional<BlockPaletteEntry> getEntryById(game::BlockId id) const;
	[[nodiscard]] std::optional<BlockPaletteEntry> getEntryByName(const std::string& name) const;
};
