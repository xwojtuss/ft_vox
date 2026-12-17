#include "app/Application.hpp"
#include "ecs/component/Components.hpp"
#include "ecs/system/types/RenderSystem.hpp"
#include "app/ApplicationInfo.hpp"
#include "assets/FsTextureRepository.hpp"
#include "assets/TinyObjLoader.hpp"
#include "game/block/BlockData.hpp"
#include "game/block/FsBlockRepository.hpp"
#include "log/Log.hpp"
#include "ecs/entity/EntityHandle.hpp"
#include "ecs/system/types/CameraSystem.hpp"
#include "ecs/system/types/ChunkRenderSystem.hpp"
#include "ecs/system/types/ChunkStreamSystem.hpp"
#include "ecs/system/types/GuiSystem.hpp"
#include "ecs/system/types/MovementSystem.hpp"
#include "ecs/system/types/PlayerInputSystem.hpp"
#include "ecs/system/types/WindowControlSystem.hpp"
#include "game/block/BlockPalette.hpp"
#include "platform/window/glfw/GLFWWindow.hpp"
#include "profiling/Profiler.hpp"
#include "render/gui/vulkan/ImGuiGui.hpp"
#include "render/vulkan/VulkanRenderer.hpp"

#include <filesystem>
#include <optional>

using namespace app;
using namespace ecs;

Application::Application() {
	m_threadPool        = concurrency::createThreadPool(concurrency::defaultWorkerCount());
	m_window            = std::make_unique<platform::window::glfw::GLFWWindow>();
	auto vulkanRenderer = std::make_unique<render::vulkan::VulkanRenderer>(*m_window);
	m_gui               = std::make_unique<render::gui::vulkan::ImGuiGui>(vulkanRenderer->getContext(),
																		  vulkanRenderer->getSwapchain(), *m_window);
	m_renderer          = std::move(vulkanRenderer);
	m_modelLoader       = std::make_unique<assets::TinyObjLoader>();
	m_textureRepository = std::make_unique<assets::FsTextureRepository>();

	this->m_textureRepository->loadPacks(".");

	const std::filesystem::path palettePath =
		"worlds/default/blocks.json"; // todo: to be loaded based on the world selected
	std::optional<BlockPalette> blockPalette;
	if (BlockPalette::jsonExists(palettePath)) {
		blockPalette = BlockPalette::deserialize(palettePath);
	}

	FsBlockRepository blockRepository(*m_textureRepository, m_modelLoader->toMeshData("models/cube.obj"));
	blockRepository.loadBlocks(".", blockPalette);

	game::block::BlockDatas blockDatas;
	for (const std::string& name: blockRepository.names())
		blockDatas.add(blockRepository.get(name));

	// todo: to be made a part of a broader-scoped world save feature
	BlockPalette::fromBlockDatas(blockDatas).save(palettePath);

	m_registry = std::make_unique<Registry>(std::move(blockDatas));

	m_window->getInputManager().getKeyInputProcessor().resetBindings();

	init();
}

void Application::init() {
	const game::Seed seed = game::Seed::random();
	logging::app().info("World seed: {}", seed.value());

	m_registry->createSystem<CameraSystem>();
	m_registry->createSystem<MovementSystem>();
	m_registry->createSystem<RenderSystem>();
	m_registry->createSystem<WindowControlSystem>(*m_window, *m_gui);
	m_registry->createSystem<PlayerInputSystem>(m_window->getInputManager());
	m_registry->createSystem<GuiSystem>(*m_gui, m_clientStats, m_serverStats);
	m_registry->createSystem<ChunkStreamSystem>(*m_registry, *m_threadPool, m_serverStats, seed);
	m_registry->createSystem<ChunkRenderSystem>(*m_registry, *m_renderer, *m_textureRepository, *m_threadPool,
												m_clientStats);
	m_registry->getSystemManager().onRegistryReady();

	EntityHandle player = m_registry->createEntity();
	player.add(component::Transform{.position = glm::vec3(0.0f, 100.0f, 0.0f)});
	player.add(component::Velocity{.maxSpeed = 10.0f, .acceleration = 4.5f, .deceleration = 10.0f});
	player.add(component::Camera{.fov = 90.0f});
	player.add(component::ChunkLoader{});
	player.add(component::Input{.mouseSensitivity = 0.002f});

	m_renderer->setStats(m_clientStats);
	m_renderer->setClearColor(0x0a2882);
}

void Application::run() {
	FT_PROFILE_THREAD("Main");
	m_lastFrameTime = m_window->getTime();
	while (!m_window->shouldClose()) {
		{
			FT_PROFILE_ZONE("Input");
			m_window->pollEvents();
		}
		simulate();
		update();
		render();
		recordFrameTime();
		FT_PROFILE_FRAME();
	}
}

void Application::update() const {
	FT_PROFILE_FUNCTION();
	m_registry->getSystemManager().onRender(m_window->getAspectRatio(), m_window->getTime());
}

void Application::simulate() {
	const double time = m_window->getTime();
	const double dt   = time - m_lastSimulateTime;

	if (m_window->wasResized() || dt < simulationFrameRate) {
		return;
	}
	m_lastSimulateTime = time;

	FT_PROFILE_ZONE("Simulate");
	m_registry->getSystemManager().onSimulate(static_cast<float>(dt), static_cast<float>(time));
}

void Application::recordFrameTime() {
	const double time = m_window->getTime();
	m_clientStats.frameTimes.record(time, static_cast<float>(time - m_lastFrameTime));
	m_lastFrameTime = time;
}

void Application::render() const {
	m_renderer->render(m_registry->getSystemManager());
}
