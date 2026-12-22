#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>

#include "Jolt/Jolt.h"
#include "Jolt/Core/JobSystemThreadPool.h"
#include "Jolt/Core/TempAllocator.h"
#include "Jolt/Physics/PhysicsSystem.h"
#include "SDL.h"

#include "Game.h"
#include "Options.h"
#include "../Assets/ArenaLevelLibrary.h"
#include "../Assets/BinaryAssetLibrary.h"
#include "../Assets/CityDataFile.h"
#include "../Assets/TextAssetLibrary.h"
#include "../Assets/TextureManager.h"
#include "../Audio/MusicLibrary.h"
#include "../Audio/SoundLibrary.h"
#include "../Collision/Physics.h"
#include "../Collision/PhysicsBodyActivationListener.h"
#include "../Collision/PhysicsContactListener.h"
#include "../Collision/PhysicsLayer.h"
#include "../Entities/CreatureDefinitionLibrary.h"
#include "../Entities/EntityAnimationLibrary.h"
#include "../Entities/EntityDefinitionLibrary.h"
#include "../Input/InputActionName.h"
#include "../Interface/CinematicLibrary.h"
#include "../Interface/CommonUiMVC.h"
#include "../Interface/GameWorldUiState.h"
#include "../Interface/IntroUiMVC.h"
#include "../Items/ItemConditionLibrary.h"
#include "../Items/ItemLibrary.h"
#include "../Items/ItemMaterialLibrary.h"
#include "../Player/PlayerInterface.h"
#include "../Player/PlayerLogic.h"
#include "../Player/SpellAnimationLibrary.h"
#include "../Player/WeaponAnimationLibrary.h"
#include "../Rendering/RenderBackendType.h"
#include "../Rendering/RenderCamera.h"
#include "../Rendering/RenderDrawCommand.h"
#include "../Rendering/Renderer.h"
#include "../Rendering/RendererUtils.h"
#include "../Rendering/RenderFrameSettings.h"
#include "../Stats/CharacterClassLibrary.h"
#include "../Stats/CharacterRaceLibrary.h"
#include "../Time/ClockLibrary.h"
#include "../UI/FontLibrary.h"
#include "../UI/GuiUtils.h"
#include "../UI/Surface.h"
#include "../UI/UiContext.h"
#include "../UI/UiDrawCommand.h"
#include "../UI/UiLibrary.h"
#include "../UI/UiRenderSpace.h"
#include "../Utilities/Platform.h"
#include "../World/MapLogic.h"
#include "../World/MapType.h"
#include "../World/MeshLibrary.h"
#include "../WorldMap/ProvinceLibrary.h"

#include "components/debug/Debug.h"
#include "components/utilities/Directory.h"
#include "components/utilities/File.h"
#include "components/utilities/Path.h"
#include "components/utilities/Profiler.h"
#include "components/utilities/String.h"
#include "components/utilities/TextLinesFile.h"
#include "components/vfs/manager.hpp"

namespace
{
	struct FrameTimer
	{
		std::chrono::nanoseconds maximumFrameDuration; // Longest allowed frame time before engine will run in slow motion.
		std::chrono::nanoseconds minimumFrameDuration; // Shortest allowed frame time if not enough work is happening.
		std::chrono::time_point<std::chrono::high_resolution_clock> previousTimePoint, currentTimePoint;
		double deltaTime; // Difference between frame times in seconds.
		double clampedDeltaTime; // For game logic calculations that become imprecise or break at low FPS.
		int physicsSteps; // 1 unless the engine has to do more steps this frame to keep numeric accuracy.

		FrameTimer()
		{
			this->maximumFrameDuration = std::chrono::nanoseconds(0);
			this->minimumFrameDuration = std::chrono::nanoseconds(0);
			this->deltaTime = 0.0;
			this->clampedDeltaTime = 0.0;
			this->physicsSteps = 0;
		}

		void init()
		{
			this->maximumFrameDuration = std::chrono::nanoseconds(std::nano::den / Options::MIN_FPS);
			this->currentTimePoint = std::chrono::high_resolution_clock::now();
		}

		void startFrame(int targetFPS)
		{
			DebugAssert(targetFPS > 0);
			this->minimumFrameDuration = std::chrono::nanoseconds(std::nano::den / targetFPS);
			this->previousTimePoint = this->currentTimePoint;
			this->currentTimePoint = std::chrono::high_resolution_clock::now();

			auto previousFrameDuration = this->currentTimePoint - this->previousTimePoint;
			if (previousFrameDuration < this->minimumFrameDuration)
			{
				const auto sleepBias = previousFrameDuration / 1000; // Keep slightly above target FPS instead of slightly below.
				const auto sleepDuration = this->minimumFrameDuration - previousFrameDuration - sleepBias;
				const auto reducedSleepDuration = (sleepDuration * 5) / 10; // Sleep less to prevent oversleeping, busy wait the rest.
				std::this_thread::sleep_for(reducedSleepDuration);

				while (true)
				{
					const auto timePointWhileBusyWaiting = std::chrono::high_resolution_clock::now();
					if (timePointWhileBusyWaiting - this->currentTimePoint > sleepDuration)
					{
						break;
					}

					std::this_thread::yield();
				}

				this->currentTimePoint = std::chrono::high_resolution_clock::now();
				previousFrameDuration = this->currentTimePoint - this->previousTimePoint;
			}

			constexpr double timeUnitsReal = static_cast<double>(std::nano::den);
			this->deltaTime = static_cast<double>(previousFrameDuration.count()) / timeUnitsReal;
			this->clampedDeltaTime = std::fmin(previousFrameDuration.count(), this->maximumFrameDuration.count()) / timeUnitsReal;
			this->physicsSteps = MathUtils::ceilToInt(this->clampedDeltaTime / Physics::DeltaTime);
		}
	};

	bool TryGetArenaAssetsDirectory(Span<const std::string> arenaPaths, const std::string &basePath, std::string *outDirectory, bool *outIsFloppyDiskVersion)
	{
		std::vector<std::string> validArenaPaths;
		for (std::string path : arenaPaths)
		{
			if (path.empty())
			{
				continue;
			}

			if (Path::isRelative(path.c_str()))
			{
				path = basePath + path;
			}

			validArenaPaths.emplace_back(std::move(path));
		}

		// In each directory, check for CD version then floppy disk version. The provided paths should be ordered so a
		// user-specified install path in the options can override the default Steam install.
		for (const std::string &path : validArenaPaths)
		{
			const std::filesystem::path fsPath(path);
			std::error_code dummy;
			if (!std::filesystem::exists(fsPath, dummy) || !std::filesystem::is_directory(fsPath, dummy))
			{
				continue;
			}

			const std::string &cdExeName = ExeData::CD_VERSION_EXE_FILENAME;
			const std::filesystem::path cdExePath = fsPath / cdExeName;
			if (std::filesystem::exists(cdExePath, dummy) && std::filesystem::is_regular_file(cdExePath, dummy))
			{
				DebugLogFormat("CD version assets found in \"%s\".", path.c_str());
				*outDirectory = path;
				*outIsFloppyDiskVersion = false;
				return true;
			}

			const std::string &floppyDiskExeName = ExeData::FLOPPY_VERSION_EXE_FILENAME;
			const std::filesystem::path floppyDiskExePath = fsPath / floppyDiskExeName;
			if (std::filesystem::exists(floppyDiskExePath, dummy) && std::filesystem::is_regular_file(floppyDiskExePath, dummy))
			{
				DebugLogFormat("Floppy disk version assets found in \"%s\".", path.c_str());
				*outDirectory = path;
				*outIsFloppyDiskVersion = true;
				return true;
			}
		}

		// No valid Arena .exe found.
		return false;
	}
}

Game::Game()
{
	this->physicsTempAllocator = nullptr;

	this->globalUiContextInstID = -1;
	this->cursorImageElementInstID = -1;
	this->defaultCursorTextureID = -1;
	this->debugTextBoxElementInstID = -1;

	this->shouldSimulateScene = false;
	this->shouldRenderScene = false;
	this->running = true;
}

Game::~Game()
{
	if (this->defaultCursorTextureID >= 0)
	{
		this->renderer.freeUiTexture(this->defaultCursorTextureID);
		this->defaultCursorTextureID = -1;
	}

	if (this->globalUiContextInstID >= 0)
	{
		this->uiManager.freeContext(this->globalUiContextInstID, this->inputManager, this->renderer);
		this->globalUiContextInstID = -1;
		this->cursorImageElementInstID = -1;
		this->debugTextBoxElementInstID = -1;
	}

	this->nextContextName.clear();
	this->uiManager.shutdown(this->renderer);
	this->sceneManager.shutdown(this->renderer);

	this->debugQuadtreeState.free(this->renderer);
}

bool Game::init()
{
	DebugLogFormat("Initializing (Platform: %s).", Platform::getPlatform().c_str());

	// Current working directory (in most cases). This is most relevant for platforms like macOS, where
	// the base path might be in the app's Resources folder.
	const std::string basePath = Platform::getBasePath();
	const std::string dataFolderPath = basePath + "data/";

	// Initialize options from default and changes files if present.
	this->initOptions(basePath);

	// Collect all possible directories an Arena install could be in. In most cases the engine will select
	// the user's Steam install, unless there is an override path for e.g. the floppy disk version.
	const std::string &arenaPathsString = this->options.getMisc_ArenaPaths();
	const Buffer<std::string> arenaPathsFromOptions = String::split(arenaPathsString, ',');
	const std::vector<std::string> arenaPathsFromSteam = Platform::getSteamArenaPaths();
	const std::vector<std::string> arenaPathsFromGog = Platform::getGogArenaPaths();

	std::vector<std::string> allArenaPaths;
	allArenaPaths.insert(allArenaPaths.end(), arenaPathsFromOptions.begin(), arenaPathsFromOptions.end());
	allArenaPaths.insert(allArenaPaths.end(), arenaPathsFromSteam.begin(), arenaPathsFromSteam.end());
	allArenaPaths.insert(allArenaPaths.end(), arenaPathsFromGog.begin(), arenaPathsFromGog.end());

	std::string arenaPath;
	bool isFloppyDiskVersion;
	if (!TryGetArenaAssetsDirectory(allArenaPaths, basePath, &arenaPath, &isFloppyDiskVersion))
	{
		DebugLogError("Couldn't find Arena executable in these directories: " + arenaPathsString);
		return false;
	}

	VFS::Manager::get().initialize(std::string(arenaPath));

	const bool midiPathIsRelative = Path::isRelative(this->options.getAudio_MidiConfig().c_str());
	const std::string midiFilePath = (midiPathIsRelative ? basePath : "") + this->options.getAudio_MidiConfig();
	const std::string audioDataPath = dataFolderPath + "audio/";
	this->audioManager.init(this->options.getAudio_MusicVolume(), this->options.getAudio_SoundVolume(),
		this->options.getAudio_SoundChannels(), this->options.getAudio_SoundResampling(),
		this->options.getAudio_Is3DAudio(), midiFilePath, audioDataPath);

	const RenderBackendType renderBackendType = static_cast<RenderBackendType>(this->options.getGraphics_GraphicsAPI());
	const uint32_t windowAdditionalFlags = (renderBackendType == RenderBackendType::Vulkan) ? SDL_WINDOW_VULKAN : 0;
	if (!this->window.init(this->options.getGraphics_ScreenWidth(), this->options.getGraphics_ScreenHeight(),
		static_cast<RenderWindowMode>(this->options.getGraphics_WindowMode()), windowAdditionalFlags, this->options.getGraphics_LetterboxMode(),
		this->options.getGraphics_ModernInterface()))
	{
		DebugLogErrorFormat("Couldn't init window.");
		return false;
	}

	auto resolutionScaleFunc = [this]()
	{
		return this->options.getGraphics_ResolutionScale();
	};

	const int renderThreadsMode = this->options.getGraphics_RenderThreadsMode();
	const DitheringMode ditheringMode = static_cast<DitheringMode>(this->options.getGraphics_DitheringMode());
	const bool enableValidationLayers = this->options.getMisc_EnableValidationLayers();
	if (!this->renderer.init(&this->window, renderBackendType, resolutionScaleFunc, renderThreadsMode, ditheringMode, enableValidationLayers, dataFolderPath))
	{
		DebugLogErrorFormat("Couldn't init renderer.");
		return false;
	}

	const double logicalToPixelScale = this->window.getLogicalToPixelScale();
	this->inputManager.init(logicalToPixelScale);

	// Load various asset libraries.
	if (!FontLibrary::getInstance().init())
	{
		DebugLogError("Couldn't init font library.");
		return false;
	}

	const std::string meshLibraryPath = dataFolderPath + "meshes/";
	if (!MeshLibrary::getInstance().init(meshLibraryPath.c_str()))
	{
		DebugLogError("Couldn't init mesh library.");
		return false;
	}

	if (!ArenaLevelLibrary::getInstance().init())
	{
		DebugLogError("Couldn't init Arena level library.");
		return false;
	}

	BinaryAssetLibrary &binaryAssetLibrary = BinaryAssetLibrary::getInstance();
	if (!binaryAssetLibrary.init(isFloppyDiskVersion))
	{
		DebugLogError("Couldn't init binary asset library.");
		return false;
	}

	if (!TextAssetLibrary::getInstance().init())
	{
		DebugLogError("Couldn't init text asset library.");
		return false;
	}

	ProvinceLibrary &provinceLibrary = ProvinceLibrary::getInstance();
	provinceLibrary.init(binaryAssetLibrary);

	const std::string clockLibraryPath = dataFolderPath + "Clocks.txt";
	if (!ClockLibrary::getInstance().init(clockLibraryPath.c_str()))
	{
		DebugLogError("Couldn't init clock library with path \"" + clockLibraryPath + "\".");
		return false;
	}

	SoundLibrary::getInstance().init();

	const std::string musicLibraryPath = audioDataPath + "MusicDefinitions.txt";
	if (!MusicLibrary::getInstance().init(musicLibraryPath.c_str()))
	{
		DebugLogError("Couldn't init music library with path \"" + musicLibraryPath + "\".");
		return false;
	}

	CinematicLibrary::getInstance().init();

	const std::string uiDataPath = dataFolderPath + "ui/";
	if (!UiLibrary::getInstance().init(uiDataPath.c_str()))
	{
		DebugLogError("Couldn't init UI library.");
		return false;
	}

	const ExeData &exeData = binaryAssetLibrary.getExeData();
	ItemConditionLibrary::getInstance().init(exeData);
	ItemMaterialLibrary::getInstance().init(exeData);
	ItemLibrary::getInstance().init(exeData);
	SpellAnimationLibrary::getInstance().init(exeData, this->textureManager);
	WeaponAnimationLibrary::getInstance().init(exeData, this->textureManager);
	CreatureDefinitionLibrary::getInstance().init(exeData);

	CharacterClassLibrary &charClassLibrary = CharacterClassLibrary::getInstance();
	charClassLibrary.init(exeData);

	CharacterRaceLibrary::getInstance().init(provinceLibrary, exeData);

	EntityAnimationLibrary &entityAnimLibrary = EntityAnimationLibrary::getInstance();
	entityAnimLibrary.init(binaryAssetLibrary, charClassLibrary, this->textureManager);
	EntityDefinitionLibrary::getInstance().init(exeData, charClassLibrary, entityAnimLibrary);

	this->sceneManager.init(this->textureManager, this->renderer);
	this->sceneManager.renderVoxelChunkManager.init(this->renderer);
	this->sceneManager.renderEntityManager.init(entityAnimLibrary, this->textureManager, this->renderer);
	this->sceneManager.renderSkyManager.init(exeData, this->textureManager, this->renderer);

	if (!this->sceneManager.renderWeatherManager.init(this->textureManager, this->renderer))
	{
		DebugLogError("Couldn't init render weather manager.");
		return false;
	}

	if (!this->sceneManager.renderLightManager.init(this->renderer))
	{
		DebugLogError("Couldn't init render light manager.");
		return false;
	}

	if (!this->uiManager.init(this->renderer))
	{
		DebugLogError("Couldn't init UI manager.");
		return false;
	}

	this->dialogueManager.init(*this);

	this->defaultCursorTextureID = CommonUiView::allocDefaultCursorTexture(this->textureManager, this->renderer);

	const char *globalUiContextName = UiLibrary::GlobalContextName;

	UiContextInitInfo globalUiContextInitInfo;
	globalUiContextInitInfo.name = globalUiContextName;
	globalUiContextInitInfo.drawOrder = 100;
	this->globalUiContextInstID = this->uiManager.createContext(globalUiContextInitInfo);

	UiElementInitInfo cursorImageElementInitInfo;
	cursorImageElementInitInfo.name = "MouseCursor";
	cursorImageElementInitInfo.sizeType = UiTransformSizeType::Manual;
	cursorImageElementInitInfo.drawOrder = 0;
	cursorImageElementInitInfo.renderSpace = UiRenderSpace::Native;
	this->cursorImageElementInstID = this->uiManager.createImage(cursorImageElementInitInfo, this->defaultCursorTextureID, this->globalUiContextInstID, renderer);

	// Default to sword cursor.
	this->setCursorOverride(std::nullopt);

	// Add application-level input event handlers.
	this->uiManager.addApplicationExitListener(
		[this]()
	{
		this->handleApplicationExit();
	}, globalUiContextName, this->inputManager);

	this->uiManager.addWindowResizedListener(
		[this](int width, int height)
	{
		this->handleWindowResized(width, height);
	}, globalUiContextName, this->inputManager);

	this->uiManager.addRenderTargetsResetListener(
		[this]()
	{
		this->renderer.handleRenderTargetsReset();
	}, globalUiContextName, this->inputManager);

	this->uiManager.addInputActionListener(InputActionName::Screenshot,
		[this](const InputActionCallbackValues &values)
	{
		if (values.performed)
		{
			const Surface screenshot = this->renderer.getScreenshot();
			this->saveScreenshot(screenshot);
		}
	}, globalUiContextName, this->inputManager);

	this->uiManager.addInputActionListener(InputActionName::DebugProfiler,
		[this](const InputActionCallbackValues &values)
	{
		if (values.performed)
		{
			Options &options = this->options;

			// Increment or wrap profiler level.
			const int oldProfilerLevel = options.getMisc_ProfilerLevel();
			const int newProfilerLevel = (oldProfilerLevel < Options::MAX_PROFILER_LEVEL) ? (oldProfilerLevel + 1) : Options::MIN_PROFILER_LEVEL;
			options.setMisc_ProfilerLevel(newProfilerLevel);
		}
	}, globalUiContextName, this->inputManager);

	// Initialize window icon.
	const std::string windowIconPath = dataFolderPath + "icon.bmp";
	const Surface windowIconSurface = Surface::loadBMP(windowIconPath.c_str(), RendererUtils::DEFAULT_PIXELFORMAT);
	if (windowIconSurface.get() == nullptr)
	{
		DebugLogError("Couldn't load window icon with path \"" + windowIconPath + "\".");
		return false;
	}

	const uint32_t windowIconColorKey = windowIconSurface.mapRGBA(0, 0, 0, 255);
	SDL_SetColorKey(windowIconSurface.get(), SDL_TRUE, windowIconColorKey);
	this->window.setIcon(windowIconSurface);

	// Random seed.
	this->random.init();

	// Initialize debug display.
	UiElementInitInfo debugTextBoxElementInitInfo;
	debugTextBoxElementInitInfo.name = "DebugTextBox";
	debugTextBoxElementInitInfo.position = Int2(2, 2);
	debugTextBoxElementInitInfo.drawOrder = 1;

	std::string debugTextBoxDummyText;
	for (int i = 0; i < 18; i++)
	{
		if (debugTextBoxDummyText.length() > 0)
		{
			debugTextBoxDummyText += '\n';
		}

		debugTextBoxDummyText += std::string(30, TextRenderUtils::LARGEST_CHAR);
	}

	UiTextBoxInitInfo debugTextBoxInitInfo;
	debugTextBoxInitInfo.worstCaseText = debugTextBoxDummyText;
	debugTextBoxInitInfo.fontName = CommonUiView::DebugInfoFontName;
	debugTextBoxInitInfo.defaultColor = CommonUiView::getDebugInfoTextBoxColor();
	debugTextBoxInitInfo.alignment = CommonUiView::DebugInfoTextAlignment;
	debugTextBoxInitInfo.shadowInfo = TextRenderShadowInfo(1, 1, Colors::Black);
	this->debugTextBoxElementInstID = uiManager.createTextBox(debugTextBoxElementInitInfo, debugTextBoxInitInfo, this->globalUiContextInstID, this->renderer);

	this->debugQuadtreeState = GameWorldUiView::allocDebugVoxelVisibilityQuadtreeState(this->renderer);

	// Use an in-game texture as the cursor instead of system cursor.
	SDL_ShowCursor(SDL_FALSE);

	DebugAssert(this->nextContextName.empty());
	DebugAssert(this->charCreationState == nullptr);

	return true;
}

bool Game::characterCreationIsActive() const
{
	return this->charCreationState.get() != nullptr;
}

CharacterCreationState &Game::getCharacterCreationState() const
{
	DebugAssert(this->characterCreationIsActive());
	return *this->charCreationState.get();
}

bool Game::canPlayerMoveAndTurn() const
{
	return this->player.canMoveAndTurn() && !this->gameState.isCamping();
}

void Game::setNextContext(const char *contextName)
{
	this->nextContextName = std::string(contextName);
}

void Game::setCharacterCreationState(std::unique_ptr<CharacterCreationState> charCreationState)
{
	this->charCreationState = std::move(charCreationState);
}

void Game::setCursorOverride(const std::optional<UiCursorOverrideState> &state)
{
	UiTextureID textureID = this->defaultCursorTextureID;
	UiPivotType pivotType = UiPivotType::TopLeft;
	if (state.has_value())
	{
		textureID = state->textureID;
		pivotType = state->pivotType;
	}

	this->uiManager.setImageTexture(this->cursorImageElementInstID, textureID);
	this->uiManager.setTransformPivot(this->cursorImageElementInstID, pivotType);

	const std::optional<Int2> textureDims = this->renderer.tryGetUiTextureDims(textureID);
	DebugAssert(textureDims.has_value());

	const double cursorScale = this->options.getGraphics_CursorScale();
	const Int2 cursorSize(
		static_cast<int>(static_cast<double>(textureDims->x) * cursorScale),
		static_cast<int>(static_cast<double>(textureDims->y) * cursorScale));

	this->uiManager.setTransformSize(this->cursorImageElementInstID, cursorSize);
}

void Game::initOptions(const std::string &basePath)
{
	const std::string defaultDirectory(basePath + "options/");
	this->options.setDefaultDirectory(defaultDirectory);
	this->options.loadDefaults();

	const std::string &overrideDirectory = this->options.getMisc_OptionsSaveOverridePath();
	std::string changesDirectory;
	if (!overrideDirectory.empty())
	{
		if (Path::isRelative(overrideDirectory.c_str()))
		{
			changesDirectory += basePath;
		}

		changesDirectory += String::addTrailingSlashIfMissing(overrideDirectory);
	}
	else
	{
		changesDirectory = Platform::getOptionsPath();
	}

	this->options.setChangesDirectory(changesDirectory);

	const std::string changesFilePath = changesDirectory + Options::CHANGES_FILENAME;
	if (!File::exists(changesFilePath.c_str()))
	{
		DebugLogFormat("Creating new options file at \"%s\".", changesFilePath.c_str());
		this->options.saveChanges();
	}
	else
	{
		this->options.loadChanges();
	}
}

void Game::resizeWindow(int windowWidth, int windowHeight)
{
	// Resize the window, and the 3D renderer if initialized.
	this->renderer.resize(windowWidth, windowHeight);

	if (this->gameState.isActiveMapValid())
	{
		// Update frustum culling in case the aspect ratio widens while there's a game world pop-up.
		const WorldDouble3 playerPosition = this->player.getEyePosition();
		const double tallPixelRatio = RendererUtils::getTallPixelRatio(this->options.getGraphics_TallPixelCorrection());

		RenderCamera renderCamera;
		renderCamera.init(playerPosition, this->player.angleX, this->player.angleY, this->options.getGraphics_VerticalFOV(), this->window.getSceneViewAspectRatio(), tallPixelRatio);

		constexpr bool isFloatingOriginChanged = false;

		this->gameState.tickVisibility(renderCamera, *this);
		this->gameState.tickRendering(0.0, renderCamera, isFloatingOriginChanged, *this);
	}
}

void Game::saveScreenshot(const Surface &surface)
{
	const std::string directoryName = Platform::getScreenshotPath();
	const char *directoryNamePtr = directoryName.c_str();
	if (!Directory::exists(directoryNamePtr))
	{
		Directory::createRecursively(directoryNamePtr);
	}

	std::error_code code;
	const std::filesystem::directory_iterator dirIter(directoryName, code);
	if (code)
	{
		DebugLogWarning("Couldn't create directory iterator for \"" + std::string(directoryName) + "\": " + code.message());
		return;
	}

	const std::string prefix("screenshot");
	const std::string suffix(".bmp");
	constexpr size_t expectedNumberDigits = 4; // 0-9999; if it reaches 10000 then that one gets overwritten.

	int maxFoundNumber = -1;
	for (const std::filesystem::directory_entry &entry : dirIter)
	{
		if (!entry.is_regular_file())
		{
			continue;
		}

		const std::string entryFilename = entry.path().filename().string();
		const size_t prefixIndex = 0;
		const size_t numberStartIndex = prefixIndex + prefix.size();
		const size_t suffixIndex = entryFilename.find(suffix, numberStartIndex);
		if (suffixIndex == std::string::npos)
		{
			continue;
		}

		const size_t numberEndIndex = suffixIndex;
		const std::string numberStr = entryFilename.substr(numberStartIndex, numberEndIndex - numberStartIndex);
		if (numberStr.size() != expectedNumberDigits)
		{
			continue;
		}

		const int number = std::stoi(numberStr.c_str());
		if (number > maxFoundNumber)
		{
			maxFoundNumber = number;
		}
	}

	const int actualNumber = maxFoundNumber + 1;
	std::stringstream ss;
	ss << std::setw(expectedNumberDigits) << std::setfill('0') << actualNumber;
	const std::string screenshotPath = directoryName + prefix + ss.str() + suffix;
	const int status = SDL_SaveBMP(surface.get(), screenshotPath.c_str());
	if (status == 0)
	{
		DebugLog("Screenshot saved to \"" + screenshotPath + "\".");
	}
	else
	{
		DebugLogError("Failed to save screenshot to \"" + screenshotPath + "\": " + std::string(SDL_GetError()));
	}
}

void Game::handleContextChanges()
{
	if (!this->nextContextName.empty())
	{
		// @todo when setting next context inside a modal onClose callback, this will select the modal context which is undesirable. It should pick the first active context instead
		// (i.e. the game world, not the text modal) so that callback doesn't have to do disableTopMostContext().
		const UiContextInstanceID activeContextID = this->uiManager.getTopMostActiveContext();
		DebugAssert(activeContextID >= 0); // @todo wondering if the global context should be a secret one that is ignored in the active context search. Only then could this be -1.

		if (activeContextID != this->globalUiContextInstID)
		{
			const std::string &activeContextName = this->uiManager.getContextName(activeContextID);
			this->uiManager.endContext(activeContextName.c_str(), *this);
		}

		this->uiManager.beginContext(this->nextContextName.c_str(), *this);
		this->nextContextName.clear();
	}
}

void Game::handleApplicationExit()
{
	this->running = false;
}

void Game::handleWindowResized(int width, int height)
{
	this->resizeWindow(width, height);
}

void Game::updateDebugInfoText()
{
	const int profilerLevel = this->options.getMisc_ProfilerLevel();

	std::string debugText;
	if (profilerLevel >= 1)
	{
		// FPS.
		const double averageFps = this->fpsCounter.getAverageFPS();
		const double highestFps = this->fpsCounter.getHighestFPS();
		const double lowestFps = this->fpsCounter.getLowestFPS();
		const double averageFrameTimeMS = 1000.0 / averageFps;
		const double lowestFrameTimeMS = 1000.0 / highestFps;
		const double highestFrameTimeMS = 1000.0 / lowestFps;
		const std::string averageFpsText = String::fixedPrecision(averageFps, 0);
		const std::string averageFrameTimeText = String::fixedPrecision(averageFrameTimeMS, 1);
		const std::string lowestFrameTimeText = String::fixedPrecision(lowestFrameTimeMS, 1);
		const std::string highestFrameTimeText = String::fixedPrecision(highestFrameTimeMS, 1);
		debugText.append("FPS: " + averageFpsText + " (" + averageFrameTimeText + "ms " + lowestFrameTimeText + "ms " + highestFrameTimeText + "ms)");
	}

	const Int2 windowDims = this->window.getPixelDimensions();
	if (profilerLevel >= 2)
	{
		// Renderer details (window res, render res, threads, frame times, etc.).
		const std::string windowWidth = std::to_string(windowDims.x);
		const std::string windowHeight = std::to_string(windowDims.y);
		debugText.append("\nWindow: " + windowWidth + "x" + windowHeight);

		const RendererProfilerData &profilerData = this->renderer.getProfilerData();
		const Int2 renderDims(profilerData.width, profilerData.height);
		const bool profilerDataIsValid = (renderDims.x > 0) && (renderDims.y > 0);
		if (profilerDataIsValid)
		{
			const double resolutionScale = this->options.getGraphics_ResolutionScale();
			const std::string renderWidth = std::to_string(renderDims.x);
			const std::string renderHeight = std::to_string(renderDims.y);
			const std::string renderResScale = String::fixedPrecision(resolutionScale * 100.0, 0) + "%";
			const std::string renderThreadCount = std::to_string(profilerData.threadCount);
			const std::string renderTime = String::fixedPrecision(profilerData.renderTime * 1000.0, 2);
			const std::string renderDrawCallCount = std::to_string(profilerData.drawCallCount);
			const std::string renderCoverageTestRatio = String::fixedPrecision(static_cast<double>(profilerData.totalCoverageTests) / static_cast<double>(profilerData.pixelCount), 2);
			const std::string renderDepthTestRatio = String::fixedPrecision(static_cast<double>(profilerData.totalDepthTests) / static_cast<double>(profilerData.pixelCount), 2);
			const std::string renderColorOverdrawRatio = String::fixedPrecision(static_cast<double>(profilerData.totalColorWrites) / static_cast<double>(profilerData.pixelCount), 2);
			const std::string objectTextureMbCount = String::fixedPrecision(static_cast<double>(profilerData.objectTextureByteCount) / (1024.0 * 1024.0), 2);
			const std::string uiTextureMbCount = String::fixedPrecision(static_cast<double>(profilerData.uiTextureByteCount) / (1024.0 * 1024.0), 2);
			debugText.append("\nScene: " + renderWidth + "x" + renderHeight + " (" + renderResScale + ")" + '\n' +
				"Render: " + renderTime + "ms, " + renderThreadCount + " thread" + ((profilerData.threadCount > 1) ? "s" : "") + '\n' +
				"Object textures: " + std::to_string(profilerData.objectTextureCount) + " (" + objectTextureMbCount + "MB)" + '\n' +
				"UI textures: " + std::to_string(profilerData.uiTextureCount) + " (" + uiTextureMbCount + "MB)" + '\n' +
				"Materials: " + std::to_string(profilerData.materialCount) + '\n' +
				"Draw calls: " + renderDrawCallCount + '\n' +
				"Rendered Tris: " + std::to_string(profilerData.presentedTriangleCount) + '\n' +
				"Lights: " + std::to_string(profilerData.totalLightCount) + '\n' +
				"Coverage tests: " + renderCoverageTestRatio + "x" + '\n' +
				"Depth tests: " + renderDepthTestRatio + "x" + '\n' +
				"Overdraw: " + renderColorOverdrawRatio + "x");
		}
		else
		{
			debugText.append("\nNo profiler data available.");
		}
	}

	if (profilerLevel >= 3)
	{
		// Player position, direction, etc.
		const CoordDouble3 playerCoord = this->player.getEyeCoord();
		const Double3 &direction = this->player.forward;

		const std::string chunkStr = playerCoord.chunk.toString();
		const std::string chunkPosX = String::fixedPrecision(playerCoord.point.x, 2);
		const std::string chunkPosY = String::fixedPrecision(playerCoord.point.y, 2);
		const std::string chunkPosZ = String::fixedPrecision(playerCoord.point.z, 2);
		const std::string dirX = String::fixedPrecision(direction.x, 2);
		const std::string dirY = String::fixedPrecision(direction.y, 2);
		const std::string dirZ = String::fixedPrecision(direction.z, 2);

		const UiContextInstanceID activeContextID = this->uiManager.getTopMostActiveContext();
		const std::string &activeContextName = this->uiManager.getContextName(activeContextID);

		debugText.append("\nChunk: " + chunkStr + '\n' +
			"Chunk pos: " + chunkPosX + ", " + chunkPosY + ", " + chunkPosZ + '\n' +
			"Dir: " + dirX + ", " + dirY + ", " + dirZ + '\n' +
			activeContextName);

		if (this->shouldRenderScene)
		{
			// Set Jolt Physics camera position for LOD.
			/*const WorldDouble3 playerWorldPos = VoxelUtils::coordToWorldPoint(playerCoord);
			this->renderer.SetCameraPos(JPH::RVec3Arg(static_cast<float>(playerWorldPos.x), static_cast<float>(playerWorldPos.y), static_cast<float>(playerWorldPos.z)));

			JPH::BodyManager::DrawSettings drawSettings;
			this->physicsSystem.DrawBodies(drawSettings, &this->renderer);*/
		}
	}

	this->uiManager.setTextBoxText(this->debugTextBoxElementInstID, debugText.c_str());
}

void Game::loop()
{
	// Set up physics system values.
	JPH::TempAllocatorImpl physicsAllocator(Physics::TempAllocatorByteCount);
	this->physicsTempAllocator = &physicsAllocator;

	PhysicsBroadPhaseLayerInterface physicsBroadPhaseLayerInterface;
	PhysicsObjectVsBroadPhaseLayerFilter physicsObjectVsBroadPhaseLayerFilter;
	PhysicsObjectLayerPairFilter physicsObjectLayerPairFilter;
	constexpr int maxPhysicsBodyCount = Physics::MaxBodies;
	const int platformThreadCount = Platform::getThreadCount();
	const int physicsThreadCount = Physics::getThreadCount(platformThreadCount);
	DebugLogFormat("Initializing Jolt Physics with %d threads, %d max bodies.", physicsThreadCount, maxPhysicsBodyCount);
	this->physicsSystem.Init(maxPhysicsBodyCount, Physics::BodyMutexCount, Physics::MaxBodyPairs, Physics::MaxContactConstraints, physicsBroadPhaseLayerInterface, physicsObjectVsBroadPhaseLayerFilter, physicsObjectLayerPairFilter);

	PhysicsBodyActivationListener physicsBodyActivationListener;
	PhysicsContactListener physicsContactListener(*this);
	this->physicsSystem.SetBodyActivationListener(&physicsBodyActivationListener);
	this->physicsSystem.SetContactListener(&physicsContactListener);

	JPH::JobSystemThreadPool physicsJobThreadPool(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, physicsThreadCount); // @todo: implement own derived JobSystem class

	// Set startup UI to use for the first frame.
	this->nextContextName = IntroUiModel::prepareStartupContext(*this);
	this->handleContextChanges();

	// Assume main menu music at startup for now.
	const MusicLibrary &musicLibrary = MusicLibrary::getInstance();
	const MusicDefinition *mainMenuMusicDef = musicLibrary.getRandomMusicDefinition(MusicType::MainMenu, this->random);
	if (mainMenuMusicDef == nullptr)
	{
		DebugLogWarning("Missing main menu music.");
	}

	this->audioManager.setMusic(mainMenuMusicDef);

	FrameTimer frameTimer;
	frameTimer.init();

	// Primary game loop.
	while (this->running)
	{
		frameTimer.startFrame(this->options.getGraphics_TargetFPS());
		const double deltaTime = frameTimer.deltaTime;
		const double clampedDeltaTime = frameTimer.clampedDeltaTime;

		Profiler::startFrame();

		this->fpsCounter.updateFrameTime(deltaTime);

		// User input.
		try
		{
			auto onFinishedProcessingEventFunc = [this]()
			{
				this->handleContextChanges();
			};

			this->inputManager.update(*this, deltaTime, this->uiManager, onFinishedProcessingEventFunc);
			this->handleContextChanges(); // Another check in case of no input events this frame.
		}
		catch (const std::exception &e)
		{
			DebugCrashFormat("User input exception: %s", e.what());
		}

		// Tick UI update callbacks.
		try
		{
			const Int2 cursorPosition = this->inputManager.getMousePosition();
			this->uiManager.setTransformPosition(this->cursorImageElementInstID, cursorPosition);

			this->uiManager.updateContexts(clampedDeltaTime);
			this->uiManager.updateComponents(clampedDeltaTime);
		}
		catch (const std::exception &e)
		{
			DebugCrashFormat("UI tick exception: %s", e.what());
		}

		// Tick game state.
		try
		{
			if (this->shouldSimulateScene && this->gameState.isActiveMapValid())
			{
				const Span<const Rect> nativeCursorRegions = GameWorldUI::state.nativeCursorRegions;
				const Double2 playerTurnAngleDeltas = PlayerLogic::makeTurningAngularValues(*this, clampedDeltaTime, this->inputManager.getMouseDelta(), nativeCursorRegions);

				// Multiply by 100 so the values in options are more convenient.
				const Degrees deltaDegreesX = playerTurnAngleDeltas.x * (100.0 * this->options.getInput_HorizontalSensitivity());
				const Degrees deltaDegreesY = playerTurnAngleDeltas.y * (100.0 * this->options.getInput_VerticalSensitivity());
				const bool invertVerticalAxis = this->options.getInput_InvertVerticalAxis();
				const double verticalAxisSign = invertVerticalAxis ? -1.0 : 1.0;
				const Degrees pitchLimit = this->options.getInput_CameraPitchLimit();
				this->player.rotateX(deltaDegreesX);
				this->player.rotateY(deltaDegreesY * verticalAxisSign, pitchLimit);

				if (this->player.movementType == PlayerMovementType::Climbing)
				{
					// Have to keep pushing every frame to keep from falling.
					this->player.climbingState.isAccelerationValidForClimbing = false;
				}

				const PlayerInputAcceleration inputAcceleration = PlayerLogic::getInputAcceleration(*this, nativeCursorRegions);
				if (inputAcceleration.shouldResetVelocity)
				{
					this->player.setPhysicsVelocity(Double3::Zero);
				}

				if (inputAcceleration.isGhostMode)
				{
					const WorldDouble3 oldPlayerFeetPosition = this->player.getFeetPosition();
					const WorldDouble3 newPlayerFeetPosition = oldPlayerFeetPosition + (inputAcceleration.direction * (inputAcceleration.magnitude * clampedDeltaTime));
					this->player.setPhysicsPositionRelativeToFeet(newPlayerFeetPosition);
				}
				else if (inputAcceleration.isInstantJump)
				{
					this->player.setPhysicsVelocityY(inputAcceleration.magnitude);

					if (this->player.vehicleState.isInVehicle())
					{
						EntityChunkManager &entityChunkManager = this->sceneManager.entityChunkManager;
						entityChunkManager.setVehicleOccupied(this->player.vehicleState.occupiedEntityInstID, false);
						this->player.vehicleState.clear();
					}
				}
				else if (inputAcceleration.direction.isNormalized())
				{
					this->player.accelerate(inputAcceleration.direction, inputAcceleration.magnitude, clampedDeltaTime);
				}

				const PlayerEffectsState oldPlayerEffectsState = this->player.effectsState;
				const WorldDouble3 oldPlayerPosition = this->player.getEyePosition();
				const ChunkInt2 oldPlayerChunk = VoxelUtils::worldPointToChunk(oldPlayerPosition);
				const int chunkDistance = this->options.getMisc_ChunkDistance();
				ChunkManager &chunkManager = this->sceneManager.chunkManager;
				chunkManager.update(oldPlayerChunk, chunkDistance);

				this->gameState.tickGameClock(clampedDeltaTime, *this);
				this->gameState.tickChasmAnimation(clampedDeltaTime);
				this->gameState.tickSky(clampedDeltaTime, *this);
				this->gameState.tickWeather(clampedDeltaTime, *this);
				this->gameState.tickUiMessages(clampedDeltaTime);
				this->gameState.tickPlayerHealth(clampedDeltaTime, *this);
				this->gameState.tickPlayerStamina(clampedDeltaTime, *this);
				this->gameState.tickPlayerEffects(clampedDeltaTime, *this);
				this->gameState.tickPlayerAttack(clampedDeltaTime, *this);
				this->gameState.tickPlayerSpellCast(clampedDeltaTime, *this);
				this->gameState.tickPlayerLevel(*this);
				this->gameState.tickVoxels(clampedDeltaTime, *this);
				this->gameState.tickCollision(clampedDeltaTime, this->physicsSystem, *this);

				this->player.prePhysicsStep(clampedDeltaTime, *this);
				this->gameState.tickEntitiesPrePhysicsStep(clampedDeltaTime, *this);
				this->physicsSystem.Update(static_cast<float>(clampedDeltaTime), frameTimer.physicsSteps, &physicsAllocator, &physicsJobThreadPool);
				this->player.postPhysicsStep(clampedDeltaTime, *this);
				this->gameState.tickEntitiesPostPhysicsStep(*this);

				this->gameState.tickCombatResults(*this);
				this->gameState.tickEntityInstantiations(*this);

				if (this->gameState.hasPendingLevelTransitionCalculation())
				{
					MapLogic::handleInteriorLevelTransition(*this, this->gameState.getLevelTransitionCalculationPlayerCoord(), this->gameState.getLevelTransitionCalculationTransitionCoord());
					this->gameState.clearLevelTransitionCalculation();
				}

				const WorldDouble3 newPlayerPosition = this->player.getEyePosition();
				const ChunkInt2 newPlayerChunk = VoxelUtils::worldPointToChunk(newPlayerPosition);
				const Degrees newPlayerYaw = this->player.angleX;
				const Degrees newPlayerPitch = this->player.angleY;
				const double tallPixelRatio = RendererUtils::getTallPixelRatio(this->options.getGraphics_TallPixelCorrection());
				RenderCamera renderCamera;
				renderCamera.init(newPlayerPosition, newPlayerYaw, newPlayerPitch, this->options.getGraphics_VerticalFOV(), this->window.getSceneViewAspectRatio(), tallPixelRatio);

				bool isFloatingOriginChanged = newPlayerChunk != oldPlayerChunk;
				if (this->options.getMisc_GhostMode())
				{
					// @temp hack due to how ghost mode skips character post-simulation (causing PhysicsSystem::Update() to not affect player).
					isFloatingOriginChanged = true;
				}

				const PlayerEffectsState newPlayerEffectsState = this->player.effectsState;
				this->gameState.tickPlayerEffectChanges(newPlayerEffectsState, oldPlayerEffectsState);

				this->gameState.tickVisibility(renderCamera, *this);
				this->gameState.tickRendering(clampedDeltaTime, renderCamera, isFloatingOriginChanged, *this);

				// Update audio listener orientation.
				const AudioListenerState listenerState(newPlayerPosition, this->player.forward, this->player.up);
				this->audioManager.updateListener(listenerState);
			}

			this->audioManager.updateSources();
		}
		catch (const std::exception &e)
		{
			DebugCrashFormat("Tick exception: %s", e.what());
		}

		// Late tick. User input, ticking the active context, and simulating the game state all have the potential
		// to queue a scene change which needs to be fully processed before we render.
		try
		{
			if (this->gameState.hasPendingSceneChange())
			{
				this->gameState.applyPendingSceneChange(*this, this->physicsSystem, clampedDeltaTime);
			}
		}
		catch (const std::exception &e)
		{
			DebugCrashFormat("Late tick exception: %s", e.what());
		}

		// Render.
		try
		{
			RenderDrawCommandList renderDrawCommandList;
			UiDrawCommandList uiDrawCommandList;
			RenderCamera renderCamera;
			RenderFrameSettings frameSettings;

			if (this->shouldRenderScene)
			{
				const RenderSkyManager &renderSkyManager = this->sceneManager.renderSkyManager;
				renderSkyManager.populateCommandList(renderDrawCommandList);

				this->sceneManager.renderVoxelChunkManager.populateCommandList(renderDrawCommandList);
				this->sceneManager.renderEntityManager.populateCommandList(renderDrawCommandList);

				const WeatherInstance &activeWeatherInst = this->gameState.getWeatherInstance();
				const bool isFoggy = this->gameState.isFogActive();
				this->sceneManager.renderWeatherManager.populateCommandList(renderDrawCommandList, activeWeatherInst, isFoggy);

				const MapDefinition &activeMapDef = this->gameState.getActiveMapDef();
				const MapType activeMapType = activeMapDef.getMapType();
				const double ambientPercent = ArenaRenderUtils::getAmbientPercent(this->gameState.getDateTimeClock(), activeMapType, isFoggy);
				const UniformBufferID visibleLightsBufferID = this->sceneManager.renderLightManager.getVisibleLightsBufferID();
				const int visibleLightCount = this->sceneManager.renderLightManager.getVisibleLightCount();
				const double screenSpaceAnimPercent = this->gameState.getChasmAnimPercent();

				const WorldDouble3 playerPosition = this->player.getEyePosition();
				const Degrees fovY = this->options.getGraphics_VerticalFOV();
				const double viewAspectRatio = this->window.getSceneViewAspectRatio();
				const double tallPixelRatio = RendererUtils::getTallPixelRatio(this->options.getGraphics_TallPixelCorrection());
				renderCamera.init(playerPosition, this->player.angleX, this->player.angleY, fovY, viewAspectRatio, tallPixelRatio);

				const ObjectTextureID paletteTextureID = this->sceneManager.gameWorldPaletteTextureRef.get();

				const bool isInterior = this->gameState.getActiveMapType() == MapType::Interior;
				const double dayPercent = this->gameState.getDayPercent();
				const bool isBefore6AM = dayPercent < 0.25;
				const bool isAfter6PM = dayPercent > 0.75;

				ObjectTextureID lightTableTextureID = this->sceneManager.normalLightTableDaytimeTextureRef.get();
				if (isFoggy)
				{
					lightTableTextureID = this->sceneManager.fogLightTableTextureRef.get();
				}
				else if (isInterior || isBefore6AM || isAfter6PM)
				{
					lightTableTextureID = this->sceneManager.normalLightTableNightTextureRef.get();
				}

				const DitheringMode ditheringMode = static_cast<DitheringMode>(this->options.getGraphics_DitheringMode());
				ObjectTextureID ditherTextureID = this->sceneManager.noneDitherTextureRef.get();
				if (ditheringMode == DitheringMode::Classic)
				{
					ditherTextureID = this->sceneManager.classicDitherTextureRef.get();
				}
				else if (ditheringMode == DitheringMode::Modern)
				{
					ditherTextureID = this->sceneManager.modernDitherTextureRef.get();
				}

				const ObjectTextureID skyBgTextureID = renderSkyManager.getBgTextureID();

				frameSettings.init(Colors::Black, ambientPercent, visibleLightsBufferID, visibleLightCount, screenSpaceAnimPercent, paletteTextureID,
					lightTableTextureID, ditherTextureID, skyBgTextureID, this->options.getGraphics_RenderThreadsMode(), ditheringMode);
			}

			this->uiManager.updateTexturesPreLayout(this->textureManager, this->renderer);
			this->uiManager.updateLayoutFromContent(this->renderer);
			this->uiManager.updateTexturesPostLayout(this->textureManager, this->renderer);
			this->uiManager.updateDrawList(this->window);
			this->uiManager.populateCommandList(uiDrawCommandList);

			const int profilerLevel = this->options.getMisc_ProfilerLevel();
			const bool isDebugProfilerVisible = profilerLevel > Options::MIN_PROFILER_LEVEL;
			this->uiManager.setElementActive(this->debugTextBoxElementInstID, isDebugProfilerVisible);

			if (isDebugProfilerVisible)
			{
				this->updateDebugInfoText();

				if (profilerLevel >= 3)
				{
					this->debugQuadtreeState.populateCommandList(*this, uiDrawCommandList);
				}
			}

			this->renderer.submitFrame(renderDrawCommandList, uiDrawCommandList, renderCamera, frameSettings);
		}
		catch (const std::exception &e)
		{
			DebugCrashFormat("Render exception: %s", e.what());
		}

		// End-of-frame clean up.
		try
		{
			this->sceneManager.endFrame(this->physicsSystem, this->renderer);
		}
		catch (const std::exception &e)
		{
			DebugCrashFormat("Clean-up exception: %s", e.what());
		}
	}

	// At this point, the engine is now quitting peacefully.
	this->player.freePhysicsBody(this->physicsSystem);
	this->sceneManager.collisionChunkManager.clear(this->physicsSystem);

	this->options.saveChanges();
}
