#include "FsBlockRepository.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <format>
#include <fstream>
#include <optional>
#include <ranges>
#include <utility>

#include "error/Exception.hpp"
#include "log/Log.hpp"
#include "platform/filesystem/filesystemUtils.hpp"
#include "platform/filesystem/resolvePath.hpp"

namespace {
	game::block::BlockData makePlaceholder(const std::string& qualifiedName, const assets::MeshData& meshData) {
		game::block::BlockData block;
		block.isPlaceholder = true;
		block.meshData      = meshData;
		block.textureId     = qualifiedName;

		if (const auto separator = qualifiedName.find(':'); separator == std::string::npos) {
			block.blockName = qualifiedName;
		} else {
			block.packName  = qualifiedName.substr(0, separator);
			block.blockName = qualifiedName.substr(separator + 1);
		}
		block.prettyName = block.blockName;
		return block;
	}

	std::string packNameFromPath(const std::filesystem::path& blockDir, const std::filesystem::path& file) {
		const std::filesystem::path relative = file.lexically_relative(blockDir);
		const auto                  first    = relative.begin();

		if (first == relative.end() || std::next(first) == relative.end())
			return {};
		return first->string();
	}

	std::string lowercased(const std::string_view value) {
		std::string result(value);
		std::ranges::transform(result, result.begin(), [](const unsigned char character) {
			return static_cast<char>(std::tolower(character));
		});
		return result;
	}

	std::string textureIdFor(const std::string_view packName, const std::string_view prettyName) {
		if (packName.empty()) {
			return lowercased(prettyName);
		}
		return std::format("{}:{}", packName, lowercased(prettyName));
	}
}

FsBlockRepository::FsBlockRepository(assets::ITextureRepository& textureRepository, assets::MeshData defaultMeshData) :
	IBlockRepository(textureRepository), m_defaultMeshData(std::move(defaultMeshData)) {
}

void FsBlockRepository::loadBlocks(const std::filesystem::path& path, std::optional<BlockPalette> palette) {
	namespace fs = std::filesystem;

	const fs::path blockDir = fs::path(resolvePath(path)) / BLOCK_DIR_NAME;
	if (!fs::is_directory(blockDir)) {
		throw error::AssetError(blockDir.string(), "block directory not found");
	}

	std::vector<fs::path> blockFiles;
	for (const auto& entry: fs::recursive_directory_iterator(blockDir, fs::directory_options::skip_permission_denied)) {
		if (fs::is_regular_file(entry) && hasAllowedExtension(entry.path().filename(), {".json"}))
			blockFiles.push_back(entry.path());
	}
	std::ranges::sort(blockFiles);

	for (const fs::path& file: blockFiles) {
		std::ifstream stream(file);
		if (!stream.is_open())
			throw error::AssetError(file.string(), "could not be opened");

		game::block::BlockData blockData = jsonToBlock(stream, file.string());
		const std::string      packName  = packNameFromPath(blockDir, file);

		blockData.meshData  = m_defaultMeshData;
		blockData.packName  = packName;
		blockData.textureId = textureIdFor(packName, blockData.blockName);

		const std::string blockInPack =
			packName.empty() ? blockData.blockName : std::format("{}:{}", packName, blockData.blockName);

		if (auto [it, inserted] = m_blocks.emplace(blockInPack, std::move(blockData)); !inserted)
			throw error::AssetError(it->first, "duplicate block name loading attempt");

		m_names.push_back(blockInPack);
	}

	if (!palette) {
		std::ranges::sort(m_names);
		return;
	}

	std::vector<BlockPaletteEntry> entries = palette->entries();
	std::ranges::sort(entries, {}, &BlockPaletteEntry::id);

	std::vector<std::string> ordered;
	ordered.reserve(entries.size() + m_names.size());

	game::BlockId expectedId = 1;
	for (const BlockPaletteEntry& entry: entries) {
		if (entry.id != expectedId) {
			throw error::AssetError("block palette",
									std::format("id {} is out of sequence, expected {}", entry.id, expectedId));
		}

		if (!m_blocks.contains(entry.name)) {
			logging::app().warn("block '{}' is in the palette but not installed; keeping a placeholder", entry.name);
			m_blocks.emplace(entry.name, makePlaceholder(entry.name, m_defaultMeshData));
		}
		ordered.push_back(entry.name);
		++expectedId;
	}

	std::vector<std::string> remaining;
	for (const std::string& name: m_names) {
		if (std::ranges::find(ordered, name) == ordered.end())
			remaining.push_back(name);
	}
	std::ranges::sort(remaining);
	ordered.insert(ordered.end(), remaining.begin(), remaining.end());
	m_names = std::move(ordered);
}

const game::block::BlockData& FsBlockRepository::get(const std::string_view name) const {
	const auto it = m_blocks.find(std::string(name));
	if (it == m_blocks.end()) {
		throw error::EcsError(std::format("block name={} does not exist", name));
	}
	return it->second;
}

const assets::TextureData& FsBlockRepository::getBlockTexture(const std::string_view name) const {
	return m_textureRepository.get(get(name).textureId);
}

const std::vector<std::string>& FsBlockRepository::names() const {
	return m_names;
}

game::block::BlockData FsBlockRepository::jsonToBlock(std::istream& stream, const std::string& path) {
	try {
		const nlohmann::json parsed = nlohmann::json::parse(stream);

		game::block::BlockData block;
		block.isUnique = parsed.value("isUnique", false);

		const std::string nameCandidate = parsed.at("prettyName").get<std::string>();
		block.blockName                 = normalizePrettyName(nameCandidate);
		block.prettyName                = nameCandidate;

		return block;
	} catch (const nlohmann::json::exception& e) {
		throw error::AssetError(path, std::format("invalid block definition: {}", e.what()));
	}
}

std::string FsBlockRepository::normalizePrettyName(const std::string_view name) {
	assertLegalBlockName(name);

	std::string normalized;
	normalized.reserve(name.size());

	for (const unsigned char c: name) {
		if (std::isspace(c) != 0) {
			normalized += '_';
		} else {
			normalized += static_cast<char>(std::tolower(c));
		}
	}

	if (std::ranges::find(EXCLUDED_BLOCK_NAMES, normalized) != EXCLUDED_BLOCK_NAMES.end()) {
		throw error::AssetError(normalized, "illegal block name. block name is reserved");
	}

	return normalized;
}

/* valid chars: a-z/A-Z, 0-9, _, space */
void FsBlockRepository::assertLegalBlockName(std::string_view name) {
	if (name.empty() || !std::ranges::all_of(name, [](const unsigned char c) {
			return std::isalpha(c) || std::isspace(c) || std::isdigit(c) || c == '_';
		})) {
		throw error::AssetError(std::string{name}, "illegal block name. block names support {a-z, A-Z, 0-9, _, space}");
	}
}
