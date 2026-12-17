#include "ecs/system/types/ChunkRenderSystem.hpp"
#include "ecs/Registry.hpp"

#include <optional>
#include <utility>

#include "error/Assert.hpp"

using namespace ecs;

ChunkRenderSystem::ChunkRenderSystem(Registry& registry, render::IRenderer& renderer,
									 assets::ITextureRepository& textureRepository, concurrency::IThreadPool& pool,
									 profiling::ClientStats&                   stats,
									 const render::chunks::ChunkRenderSettings settings) :
	m_chunkRenderer(registry.getBlockDatas(), textureRepository, registry, renderer, pool, stats, settings) {
}

void ChunkRenderSystem::onRender([[maybe_unused]] const RenderEvent& event) {
	std::optional<game::planet::Viewer> camera;
	for (auto&& [entity, transform, cameraComponent]: entities()) {
		static_cast<void>(cameraComponent);
		DEBUG_ASSERT(!camera.has_value(), "only one camera is supported", std::to_underlying(entity));
		camera = game::planet::Viewer{.position = transform.position, .forward = transform.forward()};
	}

	if (camera.has_value())
		m_chunkRenderer.setViewer(*camera);
	m_chunkRenderer.update();
}

void ChunkRenderSystem::bindEvents(Dispatcher& dispatcher) {
	dispatcher.subscribe(&m_chunkRenderer, &render::chunks::ChunkRenderer::onChunkRequested);
	dispatcher.subscribe(&m_chunkRenderer, &render::chunks::ChunkRenderer::onChunkLoaded);
	dispatcher.subscribe(&m_chunkRenderer, &render::chunks::ChunkRenderer::onChunkUnloaded);
	dispatcher.subscribe(&m_chunkRenderer, &render::chunks::ChunkRenderer::onChunkChanged);
	dispatcher.subscribe(this, &ChunkRenderSystem::onRender);
}
