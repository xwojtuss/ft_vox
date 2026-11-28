#include "BlockPalette.hpp"

#include "platform/filesystem/filesystemUtils.hpp"

#include <memory>
#include <fstream>

BlockPalette::BlockPalette(std::vector<BlockPaletteEntry> entries) : m_entries{std::move(entries)} {
}

bool BlockPalette::jsonExists(std::filesystem::path p) {
	return std::filesystem::exists(p) && std::filesystem::is_regular_file(p) &&
		   hasAllowedExtension(p.filename(), {".json"});
}

BlockPalette BlockPalette::fromBlockDatas(const game::block::BlockDatas& blockDatas) {
	const auto& blocks = blockDatas.getBlockDatas();

	std::vector<BlockPaletteEntry> resultVec{};
	resultVec.reserve(blockDatas.size());

	for (std::size_t i = 0; i < blockDatas.size(); i++) {
		auto entry = blocks.at(i);
		resultVec.emplace_back(i, entry.blockName);
	}
	return BlockPalette{std::move(resultVec)};
}

nlohmann::json BlockPalette::serialize() const {
	nlohmann::json j = nlohmann::json::array();

	for (const auto& [id, name]: m_entries) {
		j.push_back({{JSON_ID_KEY, id}, {JSON_NAME_KEY, name}});
	}

	return j;
}

BlockPalette BlockPalette::deserialize(std::filesystem::path p) {
	std::ifstream file(p);

	nlohmann::json j{};
	file >> j;

	BlockPalette palette{};

	for (const auto& entry: j) {
		palette.m_entries.push_back(
			{.id = entry.at(JSON_ID_KEY).get<game::BlockId>(), .name = entry.at(JSON_NAME_KEY).get<std::string>()});
	}

	return palette;
}

std::optional<BlockPaletteEntry> BlockPalette::getEntryById(game::BlockId id) const {
	for (const auto& entry: m_entries) {
		if (entry.id == id) {
			return entry;
		}
	}
	return std::nullopt;
}

std::optional<BlockPaletteEntry> BlockPalette::getEntryByName(const std::string& id) const {
	for (const auto& e: m_entries) {
		if (e.name == id) {
			return e;
		}
	}
	return std::nullopt;
}
