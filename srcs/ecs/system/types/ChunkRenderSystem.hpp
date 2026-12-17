#pragma once

#include "assets/ITextureRepository.hpp"
#include "ecs/component/Components.hpp"
#include "ecs/system/DispatcherEvents.hpp"
#include "ecs/system/System.hpp"
#include "render/chunks/ChunkRenderer.hpp"

namespace ecs {
	class Registry;

	class ChunkRenderSystem : public System<const component::Transform, const component::Camera> {
	private:
		render::chunks::ChunkRenderer m_chunkRenderer;

	public:
		ChunkRenderSystem(Registry& registry, render::IRenderer& renderer,
						  assets::ITextureRepository& textureRepository, concurrency::IThreadPool& pool,
						  profiling::ClientStats& stats, render::chunks::ChunkRenderSettings settings = {});

		void onRender(const RenderEvent& event);
		void bindEvents(Dispatcher& dispatcher) override;
	};
}
