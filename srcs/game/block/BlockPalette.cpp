#include "BlockPalette.hpp"

#include <format>
#include <fstream>
#include <unordered_set>
#include <utility>

#include "error/Exception.hpp"
#include "platform/filesystem/filesystemUtils.hpp"
#include "platform/filesystem/resolvePath.hpp"

BlockPalette::BlockPalette(std::vector<BlockPaletteEntry> entries) : m_entries{std::move(entries)} {
}

const std::vector<BlockPaletteEntry>& BlockPalette::entries() const {
	return m_entries;
}

bool BlockPalette::jsonExists(const std::filesystem::path& path) {
	const std::filesystem::path resolved(resolvePath(path.string()));

	return std::filesystem::exists(resolved) && std::filesystem::is_regular_file(resolved) &&
		   hasAllowedExtension(resolved.filename(), {".json"});
}

BlockPalette BlockPalette::fromBlockDatas(const game::block::BlockDatas& blockDatas) {
	const auto&                    blocks = blockDatas.getBlockDatas();
	std::vector<BlockPaletteEntry> entries;
	entries.reserve(blockDatas.size());

	// 0 omitted intentionally (air)
	for (std::size_t i = 1; i < blockDatas.size(); ++i) {
		const game::block::BlockData& block = blocks.at(i);
		entries.push_back({.id = static_cast<game::BlockId>(i), .name = block.qualifiedName()});
	}
	return BlockPalette{std::move(entries)};
}

nlohmann::json BlockPalette::serialize() const {
	nlohmann::json json = nlohmann::json::array();

	for (const auto& [id, name]: m_entries)
		json.push_back({{JSON_ID_KEY, id}, {JSON_NAME_KEY, name}});

	return json;
}

BlockPalette BlockPalette::deserialize(const std::filesystem::path& path) {
	const std::filesystem::path resolved(resolvePath(path.string()));
	std::ifstream               file(resolved);
	if (!file.is_open())
		throw error::AssetError(resolved.string(), "could not be opened");

	nlohmann::json json;
	try {
		file >> json;
	} catch (const nlohmann::json::exception& e) {
		throw error::AssetError(resolved.string(), std::format("invalid block palette: {}", e.what()));
	}

	if (!json.is_array())
		throw error::AssetError(resolved.string(), "invalid block palette: expected an array");

	BlockPalette palette;

	try {
		std::unordered_set<game::BlockId> ids;
		std::unordered_set<std::string>   names;

		for (const auto& entry: json) {
			const game::BlockId id   = entry.at(JSON_ID_KEY).get<game::BlockId>();
			const std::string   name = entry.at(JSON_NAME_KEY).get<std::string>();

			if (id == 0)
				throw error::AssetError(resolved.string(), "block id 0 is reserved for air and must not be saved");
			if (!ids.insert(id).second)
				throw error::AssetError(resolved.string(), std::format("duplicate block id {}", id));
			if (!names.insert(name).second)
				throw error::AssetError(resolved.string(), std::format("duplicate block name '{}'", name));

			palette.m_entries.push_back({.id = id, .name = name});
		}
	} catch (const nlohmann::json::exception& e) {
		throw error::AssetError(resolved.string(), std::format("invalid block palette entry: {}", e.what()));
	}
	return palette;
}

void BlockPalette::save(const std::filesystem::path& path) const {
	const std::filesystem::path resolved(resolvePath(path.string()));
	if (resolved.has_parent_path())
		std::filesystem::create_directories(resolved.parent_path());

	std::ofstream file(resolved);
	if (!file.is_open())
		throw error::FileError(resolved.string(), "could not be written");
	file << serialize().dump(2) << '\n';
}

std::optional<BlockPaletteEntry> BlockPalette::getEntryById(const game::BlockId id) const {
	for (const BlockPaletteEntry& entry: m_entries)
		if (entry.id == id)
			return entry;
	return std::nullopt;
}

std::optional<BlockPaletteEntry> BlockPalette::getEntryByName(const std::string& name) const {
	for (const BlockPaletteEntry& entry: m_entries)
		if (entry.name == name)
			return entry;
	return std::nullopt;
}
