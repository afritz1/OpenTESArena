#include <cstring>
#include <numeric>

#include "AutomapUiState.h"
#include "CharacterUiState.h"
#include "CommonUiMVC.h"
#include "GameWorldUiMVC.h"
#include "GameWorldUiState.h"
#include "LogbookUiState.h"
#include "PauseMenuUiState.h"
#include "WorldMapUiState.h"
#include "../Assets/ArenaSoundName.h"
#include "../Assets/ArenaTextureName.h"
#include "../Assets/BinaryAssetLibrary.h"
#include "../Assets/TextAssetLibrary.h"
#include "../Combat/CombatLogic.h"
#include "../Game/Game.h"
#include "../Input/InputActionMapName.h"
#include "../Input/InputActionName.h"
#include "../Interface/DialogueManager.h"
#include "../Math/RandomUtils.h"
#include "../Player/PlayerLogic.h"
#include "../Player/SpellAnimationLibrary.h"
#include "../Player/WeaponAnimationLibrary.h"
#include "../Stats/CharacterClassLibrary.h"
#include "../UI/FontLibrary.h"
#include "../UI/TextEntry.h"
#include "../UI/UiRenderSpace.h"
#include "../World/ArenaInteriorUtils.h"
#include "../World/CardinalDirection.h"
#include "../World/MapType.h"

#include "components/utilities/String.h"

namespace
{
	constexpr char ElementName_InterfaceImage[] = "GameWorldInterfaceImage";
	constexpr char ElementName_NoMagicImage[] = "GameWorldNoMagicImage";
	constexpr char ElementName_StatusGradientImage[] = "GameWorldStatusGradientImage";
	constexpr char ElementName_PlayerPortraitImage[] = "GameWorldPlayerPortraitImage";
	constexpr char ElementName_StatusBarsImage[] = "GameWorldPlayerStatusBarsImage";

	constexpr char ElementName_PlayerNameTextBox[] = "GameWorldPlayerNameTextBox";

	constexpr char ElementName_CompassSliderImage[] = "GameWorldCompassSlider";
	constexpr char ElementName_CompassFrameImage[] = "GameWorldCompassFrame";

	constexpr char ElementName_BoatImage[] = "GameWorldBoatImage";

	constexpr char ElementName_WeaponImage[] = "GameWorldWeaponImage";
	constexpr char ElementName_SpellCastImage[] = "GameWorldSpellCastImage";
	constexpr char ElementName_PlayerHurtImage[] = "GameWorldPlayerHurtImage";
	constexpr char ElementName_ModernModeReticleImage[] = "GameWorldModernModeReticleImage";

	constexpr char ElementName_TriggerTextBox[] = "GameWorldTriggerTextBox";
	constexpr char ElementName_ActionTextBox[] = "GameWorldActionTextBox";
	constexpr char ElementName_EffectTextBox[] = "GameWorldEffectTextBox";
	constexpr char ElementName_CampingHoursTextBox[] = "GameWorldCampingHoursTextBox";

	constexpr char ElementName_LootModalListBox[] = "GameWorldLootModalListBox";

	constexpr char ElementName_ConversationListModalListBox[] = "GameWorldConversationListModalListBox";
	constexpr char ElementName_PlayerGoldTextBox[] = "GameWorldConversationModalPlayerGoldTextBox";

	constexpr char ElementName_CampManualHoursModalInputTextBox[] = "GameWorldCampManualHoursModalInputTextBox";

	constexpr const char *ButtonElementNames[] =
	{
		"GameWorldCharacterSheetButton",
		"GameWorldWeaponToggleButton",
		"GameWorldMapButton",
		"GameWorldStealButton",
		"GameWorldStatusButton",
		"GameWorldMagicButton",
		"GameWorldLogbookButton",
		"GameWorldUseItemButton",
		"GameWorldCampButton",
		"GameWorldScrollUpButton",
		"GameWorldScrollDownButton",
	};

	std::string GetKeyImageElementName(int keyIndex)
	{
		return String::format("GameWorldKey%dImage", keyIndex);
	}

	bool IsPlayerWeaponVisible(const Player &player)
	{
		const WeaponAnimationLibrary &weaponAnimLibrary = WeaponAnimationLibrary::getInstance();
		const WeaponAnimationDefinitionID weaponAnimDefID = player.getEquippedWeaponAnimationDefID();
		const WeaponAnimationDefinition &weaponAnimDef = weaponAnimLibrary.getDefinition(weaponAnimDefID);
		const WeaponAnimationInstance &weaponAnimInst = player.weaponAnimInst;
		DebugAssertIndex(weaponAnimDef.states, weaponAnimInst.currentStateIndex);
		const WeaponAnimationDefinitionState &weaponAnimDefState = weaponAnimDef.states[weaponAnimInst.currentStateIndex];
		return !WeaponAnimationUtils::isSheathed(weaponAnimDefState);
	}

	Int2 GetStatusBarsModernModePosition(const Window &window)
	{
		const Int2 windowDims = window.getPixelDimensions();
		const Int2 statusBarModernModeWindowPosition(GameWorldUiView::StatusBarModernModeXOffset, windowDims.y - GameWorldUiView::StatusBarModernModeYOffset);
		return window.nativeToOriginal(statusBarModernModeWindowPosition);
	}

	std::string GetLootItemDisplayNameWithQty(const ItemDefinition &itemDef, int stackAmount)
	{
		std::string displayName = itemDef.getDisplayNameWithQty(stackAmount);
		if (itemDef.type == ItemType::Gold)
		{
			size_t goldCountIndex = displayName.find("%u");
			if (goldCountIndex != std::string::npos)
			{
				displayName.replace(goldCountIndex, 2, std::to_string(stackAmount));
			}
		}

		return displayName;
	}

	std::vector<DialogueDirectionsDetailEntry> GetDirectionsDetailEntries(ArenaMenuType menuType, const VoxelChunkManager &voxelChunkManager)
	{
		std::vector<DialogueDirectionsDetailEntry> detailEntries;

		const std::optional<ArenaInteriorType> interiorType = ArenaInteriorUtils::menuTypeToInteriorType(menuType);

		for (int chunkIndex = 0; chunkIndex < voxelChunkManager.getChunkCount(); chunkIndex++)
		{
			const VoxelChunk &voxelChunk = voxelChunkManager.getChunkAtIndex(chunkIndex);
			for (const std::pair<VoxelInt3, VoxelTransitionDefID> &pair : voxelChunk.transitionDefIndices)
			{
				const VoxelInt3 voxel = pair.first;
				const VoxelTransitionDefID transitionDefID = pair.second;
				const TransitionDefinition &transitionDef = voxelChunk.transitionDefs[transitionDefID];

				bool isMatch = false;
				if (transitionDef.type == TransitionType::CityGate)
				{
					isMatch = menuType == ArenaMenuType::CityGates;
				}
				else if (transitionDef.type == TransitionType::EnterInterior)
				{
					if (interiorType.has_value())
					{
						const InteriorEntranceTransitionDefinition &interiorEntranceTransitionDef = transitionDef.interiorEntrance;
						isMatch = interiorEntranceTransitionDef.interiorGenInfo.interiorType == *interiorType;
					}
				}

				if (isMatch)
				{
					std::string buildingName = "<missing building name>";
					VoxelBuildingNameID buildingNameID;
					if (voxelChunk.tryGetBuildingNameID(voxel.x, voxel.y, voxel.z, &buildingNameID))
					{
						buildingName = voxelChunk.buildingNames[buildingNameID];
					}

					const WorldInt3 worldVoxel = VoxelUtils::coordToWorldVoxel(CoordInt3(voxelChunk.position, voxel));
					DialogueDirectionsDetailEntry detailEntry(buildingName, worldVoxel);
					detailEntries.emplace_back(std::move(detailEntry));
				}
			}
		}

		std::sort(detailEntries.begin(), detailEntries.end(),
			[](const DialogueDirectionsDetailEntry &a, const DialogueDirectionsDetailEntry &b)
		{
			return a.buildingName.compare(b.buildingName) < 0;
		});

		return detailEntries;
	}

	Double2 GetDirectionsDetailEntryDirection(const DialogueDirectionsDetailEntry &detailEntry, WorldInt3 playerWorldVoxel)
	{
		const WorldDouble2 detailEntryPositionXZ = VoxelUtils::getVoxelCenter(detailEntry.entranceWorldVoxel.getXZ());
		const WorldDouble2 playerPositionXZ = VoxelUtils::getVoxelCenter(playerWorldVoxel.getXZ());
		return (detailEntryPositionXZ - playerPositionXZ).normalized();
	}

	double GetDirectionsDetailEntryDistanceSqr(const DialogueDirectionsDetailEntry &detailEntry, WorldInt3 playerWorldVoxel)
	{
		const WorldDouble2 detailEntryPositionXZ = VoxelUtils::getVoxelCenter(detailEntry.entranceWorldVoxel.getXZ());
		const WorldDouble2 playerPositionXZ = VoxelUtils::getVoxelCenter(playerWorldVoxel.getXZ());
		return (detailEntryPositionXZ - playerPositionXZ).lengthSquared();
	}

	CardinalDirectionName GetDirectionsDetailEntryCardinalDirection(Double2 direction)
	{
		DebugAssert(direction.isNormalized());
		return CardinalDirection::getDirectionName(direction);
	}

	// How far a citizen will attempt to give directions.
	constexpr double DIRECTIONS_DETAIL_ENTRY_MAX_DISTANCE = 128.0;
	constexpr double DIRECTIONS_DETAIL_ENTRY_MAX_DISTANCE_SQR = DIRECTIONS_DETAIL_ENTRY_MAX_DISTANCE * DIRECTIONS_DETAIL_ENTRY_MAX_DISTANCE;
	constexpr double DIRECTIONS_DETAIL_ENTRY_MARK_ON_MAP_DISTANCE = 16.0;
	constexpr double DIRECTIONS_DETAIL_ENTRY_MARK_ON_MAP_DISTANCE_SQR = DIRECTIONS_DETAIL_ENTRY_MARK_ON_MAP_DISTANCE * DIRECTIONS_DETAIL_ENTRY_MARK_ON_MAP_DISTANCE;

	int GetNearestDirectionsDetailEntryIndex(Span<const DialogueDirectionsDetailEntry> detailEntries, WorldInt3 playerWorldVoxel, const VoxelChunkManager &voxelChunkManager)
	{
		int closestIndex = -1;
		for (int i = 0; i < detailEntries.getCount(); i++)
		{
			if (closestIndex < 0)
			{
				closestIndex = i;
				continue;
			}

			const DialogueDirectionsDetailEntry &currentDetailEntry = detailEntries[i];
			const DialogueDirectionsDetailEntry &closestDetailEntry = detailEntries[closestIndex];
			const double currentDetailEntryDistanceSqr = GetDirectionsDetailEntryDistanceSqr(currentDetailEntry, playerWorldVoxel);
			const double closestDetailEntryDistanceSqr = GetDirectionsDetailEntryDistanceSqr(closestDetailEntry, playerWorldVoxel);
			if (currentDetailEntryDistanceSqr < closestDetailEntryDistanceSqr)
			{
				closestIndex = i;
			}
		}

		return closestIndex;
	}

	std::string GetSubstitutedTextForDirectionsEntry(const DialogueDirectionsDetailEntry *detailEntry, WorldInt3 playerWorldVoxel, DialogueManager &dialogueManager, bool *outIsEntryValidForAutomap)
	{
		*outIsEntryValidForAutomap = false;

		const TextAssetLibrary &textAssetLibrary = TextAssetLibrary::getInstance();
		const ArenaTemplateDat &templateDat = textAssetLibrary.templateDat;

		double detailEntryDistanceSqr = Constants::Infinity;
		if (detailEntry != nullptr)
		{
			detailEntryDistanceSqr = GetDirectionsDetailEntryDistanceSqr(*detailEntry, playerWorldVoxel);
		}

		int entryKey = -1;
		if (detailEntryDistanceSqr >= DIRECTIONS_DETAIL_ENTRY_MAX_DISTANCE_SQR)
		{
			// Too far away to know direction.
			entryKey = 259;
		}
		else if (detailEntryDistanceSqr <= DIRECTIONS_DETAIL_ENTRY_MARK_ON_MAP_DISTANCE_SQR)
		{
			// Close enough to mark on player's map.
			entryKey = 261;
			*outIsEntryValidForAutomap = true;
		}
		else
		{
			// Worth giving directions for.
			entryKey = 260;
		}

		const std::string entryValue = dialogueManager.getRandomTemplateDatEntryValue(entryKey);
		if (detailEntry != nullptr)
		{
			const Double2 direction = GetDirectionsDetailEntryDirection(*detailEntry, playerWorldVoxel);
			const CardinalDirectionName cardinalDirectionName = GetDirectionsDetailEntryCardinalDirection(direction);
			dialogueManager.dialogueDirection = cardinalDirectionName;
		}

		return dialogueManager.getSubstitutedText(entryValue.c_str());
	}

	struct ConversationMessageBoxInitInfo
	{
		std::string titleText;
		int buttonCount;
		std::string buttonTexts[UI_MESSAGE_BOX_DEFINITION_MAX_BUTTONS];
		UiMessageBoxDefinitionCallback buttonCallbacks[UI_MESSAGE_BOX_DEFINITION_MAX_BUTTONS];
		std::string inputActionMapName;

		ConversationMessageBoxInitInfo()
		{
			this->buttonCount = 0;
		}
	};

	ConversationMessageBoxInitInfo GetConversationMessageBoxInitInfo(ConversationMessageBoxType messageBoxType, const GameState &gameState, const Player &player)
	{
		const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
		const CharacterClassDefinition &charClassDef = CharacterClassLibrary::getInstance().getDefinition(player.charClassDefID);
		const bool canCastMagic = charClassDef.castsMagic;

		ConversationMessageBoxInitInfo initInfo;

		switch (messageBoxType)
		{
		case ConversationMessageBoxType::Citizen:
			initInfo.titleText = exeData.services.citizenModalTitle;
			initInfo.buttonCount = 4;
			initInfo.buttonCallbacks[0] = GameWorldConversationTopicsModalUI::onNpcWhoAreYouButtonSelected;
			initInfo.buttonCallbacks[1] = GameWorldConversationTopicsModalUI::onNpcWhereIsButtonSelected;
			initInfo.buttonCallbacks[2] = GameWorldConversationTopicsModalUI::onNpcRumorsButtonSelected;
			initInfo.buttonCallbacks[3] = GameWorldConversationTopicsModalUI::onCloseButtonSelected;
			initInfo.buttonTexts[0] = exeData.services.citizenModalWhoAreYou;
			initInfo.buttonTexts[1] = exeData.services.citizenModalWhereIs;
			initInfo.buttonTexts[2] = exeData.services.citizenModalRumors;
			initInfo.buttonTexts[3] = exeData.services.citizenModalExit;
			initInfo.inputActionMapName = InputActionMapName::NpcGeneral;
			break;
		case ConversationMessageBoxType::CitizenRumors:
			initInfo.titleText = exeData.services.citizenRumorsModalTitle;
			initInfo.buttonCount = 2;
			initInfo.buttonCallbacks[0] = GameWorldConversationTopicsModalUI::onNpcRumorsGeneralButtonSelected;
			initInfo.buttonCallbacks[1] = GameWorldConversationTopicsModalUI::onNpcRumorsWorkButtonSelected;
			initInfo.buttonTexts[0] = exeData.services.citizenRumorsModalGeneral;
			initInfo.buttonTexts[1] = exeData.services.citizenRumorsModalWork;
			initInfo.inputActionMapName = InputActionMapName::NpcRumors;
			break;
		case ConversationMessageBoxType::Equipment:
			initInfo.titleText = exeData.services.equipmentModalTitle;
			initInfo.buttonCount = 5;
			initInfo.buttonCallbacks[0] = GameWorldConversationTopicsModalUI::onEquipmentBuyButtonSelected;
			initInfo.buttonCallbacks[1] = GameWorldConversationTopicsModalUI::onEquipmentSellButtonSelected;
			initInfo.buttonCallbacks[2] = GameWorldConversationTopicsModalUI::onEquipmentRepairButtonSelected;
			initInfo.buttonCallbacks[3] = GameWorldConversationTopicsModalUI::onEquipmentStealButtonSelected;
			initInfo.buttonCallbacks[4] = GameWorldConversationTopicsModalUI::onCloseButtonSelected;
			initInfo.buttonTexts[0] = exeData.services.equipmentModalBuy;
			initInfo.buttonTexts[1] = exeData.services.equipmentModalSell;
			initInfo.buttonTexts[2] = exeData.services.equipmentModalRepair;
			initInfo.buttonTexts[3] = exeData.services.equipmentModalSteal;
			initInfo.buttonTexts[4] = exeData.services.equipmentModalExit;
			initInfo.inputActionMapName = InputActionMapName::EquipmentStore;
			break;
		case ConversationMessageBoxType::EquipmentBuyItem:
			initInfo.titleText = exeData.services.equipmentBuyModalTitle;
			initInfo.buttonCount = 2;
			initInfo.buttonCallbacks[0] = GameWorldConversationTopicsModalUI::onEquipmentBuyWeaponsButtonSelected;
			initInfo.buttonCallbacks[1] = GameWorldConversationTopicsModalUI::onEquipmentBuyArmorButtonSelected;
			initInfo.buttonTexts[0] = exeData.services.equipmentBuyModalWeapons;
			initInfo.buttonTexts[1] = exeData.services.equipmentBuyModalArmor;
			initInfo.inputActionMapName = InputActionMapName::EquipmentStoreBuy;
			break;
		case ConversationMessageBoxType::MagesGuild:
			initInfo.titleText = exeData.services.magesGuildModalTitle;

			if (canCastMagic)
			{
				initInfo.buttonCount = 5;
				initInfo.buttonCallbacks[0] = GameWorldConversationTopicsModalUI::onMagesGuildBuyButtonSelected;
				initInfo.buttonCallbacks[1] = GameWorldConversationTopicsModalUI::onMagesGuildDetectMagicButtonSelected;
				initInfo.buttonCallbacks[2] = GameWorldConversationTopicsModalUI::onMagesGuildSpellmakerButtonSelected;
				initInfo.buttonCallbacks[3] = GameWorldConversationTopicsModalUI::onMagesGuildStealButtonSelected;
				initInfo.buttonCallbacks[4] = GameWorldConversationTopicsModalUI::onCloseButtonSelected;
				initInfo.buttonTexts[0] = exeData.services.magesGuildModalBuy;
				initInfo.buttonTexts[1] = exeData.services.magesGuildModalDetectMagic;
				initInfo.buttonTexts[2] = exeData.services.magesGuildModalSpellmaker;
				initInfo.buttonTexts[3] = exeData.services.magesGuildModalSteal;
				initInfo.buttonTexts[4] = exeData.services.magesGuildModalExit;
			}
			else
			{
				initInfo.buttonCount = 4;
				initInfo.buttonCallbacks[0] = GameWorldConversationTopicsModalUI::onMagesGuildBuyButtonSelected;
				initInfo.buttonCallbacks[1] = GameWorldConversationTopicsModalUI::onMagesGuildDetectMagicButtonSelected;
				initInfo.buttonCallbacks[2] = GameWorldConversationTopicsModalUI::onMagesGuildStealButtonSelected;
				initInfo.buttonCallbacks[3] = GameWorldConversationTopicsModalUI::onCloseButtonSelected;
				initInfo.buttonTexts[0] = exeData.services.magesGuildModalBuy;
				initInfo.buttonTexts[1] = exeData.services.magesGuildModalDetectMagic;
				initInfo.buttonTexts[2] = exeData.services.magesGuildModalSteal;
				initInfo.buttonTexts[3] = exeData.services.magesGuildModalExit;
			}

			initInfo.inputActionMapName = InputActionMapName::MagesGuild;

			break;
		case ConversationMessageBoxType::MagesGuildBuyItem:
			initInfo.titleText = exeData.services.magesGuildPickItemModalTitle;

			if (canCastMagic)
			{
				initInfo.buttonCount = 3;
				initInfo.buttonCallbacks[0] = GameWorldConversationTopicsModalUI::onMagesGuildBuyPotionsButtonSelected;
				initInfo.buttonCallbacks[1] = GameWorldConversationTopicsModalUI::onMagesGuildBuyMagicItemsButtonSelected;
				initInfo.buttonCallbacks[2] = GameWorldConversationTopicsModalUI::onMagesGuildBuySpellsButtonSelected;
				initInfo.buttonTexts[0] = exeData.services.magesGuildPickItemModalPotions;
				initInfo.buttonTexts[1] = exeData.services.magesGuildPickItemModalMagicItems;
				initInfo.buttonTexts[2] = exeData.services.magesGuildPickItemModalSpells;
			}
			else
			{
				initInfo.buttonCount = 2;
				initInfo.buttonCallbacks[0] = GameWorldConversationTopicsModalUI::onMagesGuildBuyPotionsButtonSelected;
				initInfo.buttonCallbacks[1] = GameWorldConversationTopicsModalUI::onMagesGuildBuyMagicItemsButtonSelected;
				initInfo.buttonTexts[0] = exeData.services.magesGuildPickItemModalPotions;
				initInfo.buttonTexts[1] = exeData.services.magesGuildPickItemModalMagicItems;
			}

			initInfo.inputActionMapName = InputActionMapName::MagesGuildBuy;
			break;
		case ConversationMessageBoxType::MagesGuildSteal:
			initInfo.titleText = exeData.services.magesGuildPickItemModalTitle;
			initInfo.buttonCount = 2;
			initInfo.buttonCallbacks[0] = GameWorldConversationTopicsModalUI::onMagesGuildStealPotionsButtonSelected;
			initInfo.buttonCallbacks[1] = GameWorldConversationTopicsModalUI::onMagesGuildStealMagicItemsButtonSelected;
			initInfo.buttonTexts[0] = exeData.services.magesGuildPickItemModalPotions;
			initInfo.buttonTexts[1] = exeData.services.magesGuildPickItemModalMagicItems;
			initInfo.inputActionMapName = InputActionMapName::MagesGuildSteal;
			break;
		case ConversationMessageBoxType::Tavern:
		{
			initInfo.titleText = exeData.services.tavernModalTitle;

			if (gameState.canUseTavernRentedRoomForCamping())
			{
				initInfo.buttonCount = 3;
				initInfo.buttonCallbacks[0] = GameWorldConversationTopicsModalUI::onTavernBuyDrinksButtonSelected;
				initInfo.buttonCallbacks[1] = GameWorldConversationTopicsModalUI::onTavernRumorsButtonSelected;
				initInfo.buttonCallbacks[2] = GameWorldConversationTopicsModalUI::onCloseButtonSelected;
				initInfo.buttonTexts[0] = exeData.services.tavernModalBuyDrinks;
				initInfo.buttonTexts[1] = exeData.services.tavernModalRumors;
				initInfo.buttonTexts[2] = exeData.services.tavernModalExit;
			}
			else
			{
				initInfo.buttonCount = 5;
				initInfo.buttonCallbacks[0] = GameWorldConversationTopicsModalUI::onTavernBuyDrinksButtonSelected;
				initInfo.buttonCallbacks[1] = GameWorldConversationTopicsModalUI::onTavernGetARoomButtonSelected;
				initInfo.buttonCallbacks[2] = GameWorldConversationTopicsModalUI::onTavernSneakIntoARoomButtonSelected;
				initInfo.buttonCallbacks[3] = GameWorldConversationTopicsModalUI::onTavernRumorsButtonSelected;
				initInfo.buttonCallbacks[4] = GameWorldConversationTopicsModalUI::onCloseButtonSelected;
				initInfo.buttonTexts[0] = exeData.services.tavernModalBuyDrinks;
				initInfo.buttonTexts[1] = exeData.services.tavernModalGetARoom;
				initInfo.buttonTexts[2] = exeData.services.tavernModalSneakIntoARoom;
				initInfo.buttonTexts[3] = exeData.services.tavernModalRumors;
				initInfo.buttonTexts[4] = exeData.services.tavernModalExit;
			}

			initInfo.inputActionMapName = InputActionMapName::Tavern;

			break;
		}
		case ConversationMessageBoxType::TavernRumors:
			initInfo.titleText = exeData.services.citizenRumorsModalTitle;
			initInfo.buttonCount = 2;
			initInfo.buttonCallbacks[0] = GameWorldConversationTopicsModalUI::onTavernRumorsGeneralButtonSelected;
			initInfo.buttonCallbacks[1] = GameWorldConversationTopicsModalUI::onTavernRumorsWorkButtonSelected;
			initInfo.buttonTexts[0] = exeData.services.citizenRumorsModalGeneral;
			initInfo.buttonTexts[1] = exeData.services.citizenRumorsModalWork;
			initInfo.inputActionMapName = InputActionMapName::TavernRumors;
			break;
		case ConversationMessageBoxType::Temple:
			initInfo.titleText = exeData.services.templeModalTitle;
			initInfo.buttonCount = 4;
			initInfo.buttonCallbacks[0] = GameWorldConversationTopicsModalUI::onTempleBlessButtonSelected;
			initInfo.buttonCallbacks[1] = GameWorldConversationTopicsModalUI::onTempleCureButtonSelected;
			initInfo.buttonCallbacks[2] = GameWorldConversationTopicsModalUI::onTempleHealButtonSelected;
			initInfo.buttonCallbacks[3] = GameWorldConversationTopicsModalUI::onCloseButtonSelected;
			initInfo.buttonTexts[0] = exeData.services.templeModalBless;
			initInfo.buttonTexts[1] = exeData.services.templeModalCure;
			initInfo.buttonTexts[2] = exeData.services.templeModalHeal;
			initInfo.buttonTexts[3] = exeData.services.templeModalExit;
			initInfo.inputActionMapName = InputActionMapName::Temple;
			break;
		default:
			DebugNotImplemented();
			break;
		}

		return initInfo;
	}
}

ConversationVendorPersonality::ConversationVendorPersonality()
{
	this->clear();
}

void ConversationVendorPersonality::clear()
{
	this->value1 = -1;
	this->value2 = -1;
}

void GameWorldUiInitInfo::init(const std::string &textModalMessage)
{
	this->textModalMessage = textModalMessage;
}

GameWorldUiState::GameWorldUiState()
{
	this->game = nullptr;
	this->contextInstID = -1;
	this->textModalContextInstID = -1;
	this->lootModalContextInstID = -1;
	this->campModalContextInstID = -1;
	this->campManualHoursModalContextInstID = -1;
	this->statusBarsTextureID = -1;
	this->playerHurtTextureID = -1;
	this->modernModeReticleTextureID = -1;
	this->currentHealth = 0.0;
	this->maxHealth = 0.0;
	this->currentStamina = 0.0;
	this->maxStamina = 0.0;
	this->currentSpellPoints = 0.0;
	this->maxSpellPoints = 0.0;
	this->interactionType = GameWorldInteractionType::Default;
	this->triggerTextRemainingSeconds = 0.0;
	this->actionTextRemainingSeconds = 0.0;
	this->effectTextRemainingSeconds = 0.0;
	this->playerHurtRemainingSeconds = 0.0;
}

void GameWorldUiState::init(Game &game)
{
	const Player &player = game.player;
	TextureManager &textureManager = game.textureManager;
	Renderer &renderer = game.renderer;

	this->game = &game;

	this->statusBarsTextureID = GameWorldUiView::allocStatusBarsTexture(textureManager, renderer);

	const int keyTextureCount = GameWorldUiView::getKeyTextureCount(textureManager);
	this->keyTextureIDs.init(keyTextureCount);
	for (int i = 0; i < keyTextureCount; i++)
	{
		const UiTextureID keyTextureID = GameWorldUiView::allocKeyTexture(i, textureManager, renderer);
		this->keyTextureIDs.set(i, keyTextureID);
	}

	this->arrowCursorTextureIDs.init(GameWorldUiView::ArrowCursorRegionCount);
	for (int i = 0; i < GameWorldUiView::ArrowCursorRegionCount; i++)
	{
		const UiTextureID arrowTextureID = GameWorldUiView::allocArrowCursorTexture(i, textureManager, renderer);
		this->arrowCursorTextureIDs.set(i, arrowTextureID);
	}

	const Window &window = game.window;
	this->playerHurtTextureID = GameWorldUiView::allocPlayerHurtTexture(window.getSceneViewAspectRatio(), window.fullGameWindow, renderer);

	this->modernModeReticleTextureID = GameWorldUiView::allocModernModeReticleTexture(textureManager, renderer);

	const Int2 windowDims = window.getPixelDimensions();
	this->updateNativeCursorRegions(windowDims.x, windowDims.y);

	this->currentHealth = player.currentHealth;
	this->maxHealth = player.maxHealth;
	this->currentStamina = player.currentStamina;
	this->maxStamina = player.maxStamina;
	this->currentSpellPoints = player.currentSpellPoints;
	this->maxSpellPoints = player.maxSpellPoints;
	this->interactionType = GameWorldInteractionType::Default;
	this->textModalClosedCallback = []() { };
	this->lootModalClosedCallback = []() { };
	this->dialogueStartPlayerEffectsState.clear();
}

void GameWorldUiState::freeTextures(Renderer &renderer)
{
	if (this->statusBarsTextureID >= 0)
	{
		renderer.freeUiTexture(this->statusBarsTextureID);
		this->statusBarsTextureID = -1;
	}

	if (this->keyTextureIDs.isValid())
	{
		for (const UiTextureID textureID : this->keyTextureIDs)
		{
			renderer.freeUiTexture(textureID);
		}

		this->keyTextureIDs.clear();
	}

	if (this->arrowCursorTextureIDs.isValid())
	{
		for (const UiTextureID textureID : this->arrowCursorTextureIDs)
		{
			renderer.freeUiTexture(textureID);
		}

		this->arrowCursorTextureIDs.clear();
	}

	if (this->playerHurtTextureID >= 0)
	{
		renderer.freeUiTexture(this->playerHurtTextureID);
		this->playerHurtTextureID = -1;
	}

	if (this->modernModeReticleTextureID >= 0)
	{
		renderer.freeUiTexture(this->modernModeReticleTextureID);
		this->modernModeReticleTextureID = -1;
	}
}

void GameWorldUiState::updateNativeCursorRegions(int windowWidth, int windowHeight)
{
	// @todo: maybe the classic rects should be converted to vector space then scaled by the ratio of aspect ratios?
	const double xScale = static_cast<double>(windowWidth) / ArenaRenderUtils::SCREEN_WIDTH_REAL;
	const double yScale = static_cast<double>(windowHeight) / ArenaRenderUtils::SCREEN_HEIGHT_REAL;

	for (int i = 0; i < static_cast<int>(std::size(this->nativeCursorRegions)); i++)
	{
		this->nativeCursorRegions[i] = GameWorldUiView::scaleClassicCursorRectToNative(i, xScale, yScale);
	}
}

void GameWorldUI::create(Game &game)
{
	GameWorldUiState &state = GameWorldUI::state;
	state.init(game);

	const GameState &gameState = game.gameState;
	const Options &options = game.options;
	UiManager &uiManager = game.uiManager;
	InputManager &inputManager = game.inputManager;
	TextureManager &textureManager = game.textureManager;
	Renderer &renderer = game.renderer;

	const UiLibrary &uiLibrary = UiLibrary::getInstance();
	const UiContextDefinition &contextDef = uiLibrary.getDefinition(GameWorldUI::ContextName);
	state.contextInstID = uiManager.createContext(contextDef, inputManager, textureManager, renderer);

	const UiContextDefinition &textModalContextDef = uiLibrary.getDefinition(GameWorldTextModalUI::ContextName);
	state.textModalContextInstID = uiManager.createContext(textModalContextDef, inputManager, textureManager, renderer);
	uiManager.setContextEnabled(state.textModalContextInstID, false);

	const UiContextDefinition &lootModalContextDef = uiLibrary.getDefinition(GameWorldLootModalUI::ContextName);
	state.lootModalContextInstID = uiManager.createContext(lootModalContextDef, inputManager, textureManager, renderer);
	uiManager.setContextEnabled(state.lootModalContextInstID, false);

	const UiContextDefinition &campModalContextDef = uiLibrary.getDefinition(GameWorldCampModalUI::ContextName);
	state.campModalContextInstID = uiManager.createContext(campModalContextDef, inputManager, textureManager, renderer);
	uiManager.setContextEnabled(state.campModalContextInstID, false);

	const UiContextDefinition &campManualHoursModalContextDef = uiLibrary.getDefinition(GameWorldCampManualHoursModalUI::ContextName);
	state.campManualHoursModalContextInstID = uiManager.createContext(campManualHoursModalContextDef, inputManager, textureManager, renderer);
	uiManager.addTextInputListener(GameWorldCampManualHoursModalUI::onTextInput, GameWorldCampManualHoursModalUI::ContextName, inputManager);
	uiManager.setContextEnabled(state.campManualHoursModalContextInstID, false);

	const UiContextDefinition &conversationTopicsModalContextDef = uiLibrary.getDefinition(GameWorldConversationTopicsModalUI::ContextName);
	state.conversationTopicsModalContextInstID = uiManager.createContext(conversationTopicsModalContextDef, inputManager, textureManager, renderer);
	uiManager.setContextEnabled(state.conversationTopicsModalContextInstID, false);

	const UiContextDefinition &conversationListModalContextDef = uiLibrary.getDefinition(GameWorldConversationListModalUI::ContextName);
	state.conversationListModalContextInstID = uiManager.createContext(conversationListModalContextDef, inputManager, textureManager, renderer);
	uiManager.setContextEnabled(state.conversationListModalContextInstID, false);

	const UiContextDefinition &shopkeeperBackgroundModalContextDef = uiLibrary.getDefinition(GameWorldShopkeeperBackgroundModalUI::ContextName);
	state.shopkeeperBgModalContextInstID = uiManager.createContext(shopkeeperBackgroundModalContextDef, inputManager, textureManager, renderer);
	uiManager.setContextEnabled(state.shopkeeperBgModalContextInstID, false);

	const bool isModernInterface = options.getGraphics_ModernInterface();
	const TextureAsset paletteTextureAsset = GameWorldUiView::getPaletteTextureAsset();

	const UiElementInstanceID weaponAnimImageElementInstID = uiManager.getElementByName(ElementName_WeaponImage);
	const UiTransformSizeType weaponAnimImageSizeType = isModernInterface ? UiTransformSizeType::Manual : UiTransformSizeType::Content;
	const UiRenderSpace weaponAnimImageRenderSpace = isModernInterface ? UiRenderSpace::Native : UiRenderSpace::Classic;
	uiManager.setTransformSizeType(weaponAnimImageElementInstID, weaponAnimImageSizeType);
	uiManager.setElementRenderSpace(weaponAnimImageElementInstID, weaponAnimImageRenderSpace);

	const UiElementInstanceID spellCastAnimImageElementInstID = uiManager.getElementByName(ElementName_SpellCastImage);
	const UiTransformSizeType spellAnimImageSizeType = weaponAnimImageSizeType;
	const UiRenderSpace spellAnimImageRenderSpace = weaponAnimImageRenderSpace;
	uiManager.setTransformSizeType(spellCastAnimImageElementInstID, spellAnimImageSizeType);
	uiManager.setElementRenderSpace(spellCastAnimImageElementInstID, spellAnimImageRenderSpace);

	for (int i = 0; i < state.keyTextureIDs.getCount(); i++)
	{
		UiElementInitInfo keyImageElementInitInfo;
		keyImageElementInitInfo.name = GetKeyImageElementName(i);
		keyImageElementInitInfo.position = GameWorldUiView::getKeyPosition(i);
		keyImageElementInitInfo.drawOrder = 2;

		const UiTextureID keyImageTextureID = state.keyTextureIDs[i];
		uiManager.createImage(keyImageElementInitInfo, keyImageTextureID, state.contextInstID, renderer);
	}

	GameWorldUI::updateDoorKeys();

	UiElementInitInfo statusBarsImageElementInitInfo;
	statusBarsImageElementInitInfo.name = ElementName_StatusBarsImage;
	statusBarsImageElementInitInfo.position = GameWorldUiView::HealthBarRect.getBottomLeft();

	if (isModernInterface)
	{
		statusBarsImageElementInitInfo.position = GetStatusBarsModernModePosition(game.window);
	}

	statusBarsImageElementInitInfo.pivotType = GameWorldUiView::StatusBarPivotType;
	statusBarsImageElementInitInfo.drawOrder = 5;
	uiManager.createImage(statusBarsImageElementInitInfo, state.statusBarsTextureID, state.contextInstID, renderer);

	UiElementInitInfo modernModeReticleImageElementInitInfo;
	modernModeReticleImageElementInitInfo.name = ElementName_ModernModeReticleImage;
	modernModeReticleImageElementInitInfo.position = GameWorldUiView::getInterfaceCenter(game);
	modernModeReticleImageElementInitInfo.pivotType = UiPivotType::Middle;
	modernModeReticleImageElementInitInfo.drawOrder = 2;
	const UiElementInstanceID modernModeReticleImageElementInstID = uiManager.createImage(modernModeReticleImageElementInitInfo, state.modernModeReticleTextureID, state.contextInstID, renderer);

	UiElementInitInfo playerHurtImageElementInitInfo;
	playerHurtImageElementInitInfo.name = ElementName_PlayerHurtImage;
	playerHurtImageElementInitInfo.sizeType = UiTransformSizeType::Manual;
	playerHurtImageElementInitInfo.size = game.window.getSceneViewDimensions();
	playerHurtImageElementInitInfo.renderSpace = UiRenderSpace::Native;
	playerHurtImageElementInitInfo.drawOrder = 3;
	const UiElementInstanceID playerHurtImageElementInstID = uiManager.createImage(playerHurtImageElementInitInfo, state.playerHurtTextureID, state.contextInstID, renderer);
	uiManager.setElementActive(playerHurtImageElementInstID, false);

	const Player &player = game.player;
	const TextureAsset playerPortraitTextureAsset = GameWorldUiView::getPlayerPortraitTextureAsset(player.male, player.raceDefID, player.portraitID);
	const UiTextureID playerPortraitTextureID = uiManager.getOrAddTexture(playerPortraitTextureAsset, paletteTextureAsset, textureManager, renderer);
	const UiElementInstanceID playerPortraitImageElementInstID = uiManager.getElementByName(ElementName_PlayerPortraitImage);
	uiManager.setImageTexture(playerPortraitImageElementInstID, playerPortraitTextureID);

	const UiElementInstanceID playerNameTextBoxElementInstID = uiManager.getElementByName(ElementName_PlayerNameTextBox);
	const std::string playerNameText = GameWorldUiModel::getPlayerNameText(game);
	uiManager.setTextBoxText(playerNameTextBoxElementInstID, playerNameText.c_str());

	const UiElementInstanceID triggerTextBoxElementInstID = uiManager.getElementByName(ElementName_TriggerTextBox);
	const Int2 triggerTextBoxPosition = GameWorldUiView::getTriggerTextPosition(game, ArenaRenderUtils::SCENE_UI_HEIGHT);
	uiManager.setTransformPosition(triggerTextBoxElementInstID, triggerTextBoxPosition);

	const UiElementInstanceID actionTextBoxElementInstID = uiManager.getElementByName(ElementName_ActionTextBox);
	const Int2 actionTextBoxPosition = GameWorldUiView::getActionTextPosition();
	uiManager.setTransformPosition(actionTextBoxElementInstID, actionTextBoxPosition);

	const UiElementInstanceID effectTextBoxElementInstID = uiManager.getElementByName(ElementName_EffectTextBox);
	const Int2 effectTextBoxPosition = GameWorldUiView::getEffectTextPosition(game, ArenaRenderUtils::SCENE_UI_HEIGHT);
	uiManager.setTransformPosition(effectTextBoxElementInstID, effectTextBoxPosition);

	const CharacterClassDefinition &charClassDef = CharacterClassLibrary::getInstance().getDefinition(player.charClassDefID);
	const bool isNoMagicIconVisible = !isModernInterface && !charClassDef.castsMagic;
	const UiElementInstanceID noMagicImageElementInstID = uiManager.getElementByName(ElementName_NoMagicImage);
	uiManager.setElementActive(noMagicImageElementInstID, isNoMagicIconVisible);

	if (isModernInterface)
	{
		const UiElementInstanceID interfaceImageElementInstID = uiManager.getElementByName(ElementName_InterfaceImage);
		uiManager.setElementActive(interfaceImageElementInstID, false);

		const UiElementInstanceID statusGradientImageElementInstID = uiManager.getElementByName(ElementName_StatusGradientImage);
		uiManager.setElementActive(statusGradientImageElementInstID, false);

		uiManager.setElementActive(playerPortraitImageElementInstID, false);
		uiManager.setElementActive(playerNameTextBoxElementInstID, false);

		for (const char *buttonElementName : ButtonElementNames)
		{
			const UiElementInstanceID buttonElementInstID = uiManager.getElementByName(buttonElementName);
			uiManager.setElementActive(buttonElementInstID, false);
		}

		uiManager.setElementActive(game.cursorImageElementInstID, false);

		GameWorldUiModel::setFreeLookActive(game, true);
	}
	else
	{
		uiManager.setElementActive(modernModeReticleImageElementInstID, false);
	}

	GameWorldUiView::updateStatusBarsTexture(state.statusBarsTextureID, game.player, renderer);

	const bool isCompassVisible = options.getMisc_ShowCompass() && !gameState.isCamping();
	GameWorldUI::setCompassVisible(isCompassVisible);

	const UiElementInstanceID boatImageElementInstID = uiManager.getElementByName(ElementName_BoatImage);
	uiManager.setElementActive(boatImageElementInstID, player.vehicleState.isInVehicle());

	uiManager.addMouseButtonChangedListener(GameWorldUI::onMouseButtonChanged, GameWorldUI::ContextName, inputManager);
	uiManager.addMouseButtonHeldListener(GameWorldUI::onMouseButtonHeld, GameWorldUI::ContextName, inputManager);
	uiManager.addWindowResizedListener(GameWorldUI::onWindowResized, GameWorldUI::ContextName, inputManager);

	game.shouldSimulateScene = true;
	game.shouldRenderScene = true;

	inputManager.setInputActionMapActive(InputActionMapName::GameWorld, true);

	if (!state.initInfo.textModalMessage.empty())
	{
		GameWorldTextModalUI::show(state.initInfo.textModalMessage.c_str(), GameWorldUiView::StatusModalFontName, GameWorldUiView::StatusModalTextAlignment);
	}
}

void GameWorldUI::destroy()
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	InputManager &inputManager = game.inputManager;
	UiManager &uiManager = game.uiManager;
	DialogueManager &dialogueManager = game.dialogueManager;
	Renderer &renderer = game.renderer;

	if (state.contextInstID >= 0)
	{
		uiManager.freeContext(state.contextInstID, inputManager, renderer);
		state.contextInstID = -1;
	}

	if (state.textModalContextInstID >= 0)
	{
		uiManager.freeContext(state.textModalContextInstID, inputManager, renderer);
		state.textModalContextInstID = -1;
	}

	if (state.lootModalContextInstID >= 0)
	{
		uiManager.freeContext(state.lootModalContextInstID, inputManager, renderer);
		state.lootModalContextInstID = -1;
	}

	if (state.campModalContextInstID >= 0)
	{
		uiManager.freeContext(state.campModalContextInstID, inputManager, renderer);
		state.campModalContextInstID = -1;
	}

	if (state.campManualHoursModalContextInstID >= 0)
	{
		uiManager.freeContext(state.campManualHoursModalContextInstID, inputManager, renderer);
		state.campManualHoursModalContextInstID = -1;
	}

	if (state.conversationTopicsModalContextInstID >= 0)
	{
		uiManager.freeContext(state.conversationTopicsModalContextInstID, inputManager, renderer);
		state.conversationTopicsModalContextInstID = -1;
	}

	if (state.conversationListModalContextInstID >= 0)
	{
		uiManager.freeContext(state.conversationListModalContextInstID, inputManager, renderer);
		state.conversationListModalContextInstID = -1;
	}

	if (state.shopkeeperBgModalContextInstID >= 0)
	{
		uiManager.freeContext(state.shopkeeperBgModalContextInstID, inputManager, renderer);
		state.shopkeeperBgModalContextInstID = -1;
	}

	state.freeTextures(renderer);
	state.initInfo.textModalMessage.clear();
	state.currentHealth = 0.0;
	state.maxHealth = 0.0;
	state.currentStamina = 0.0;
	state.maxStamina = 0.0;
	state.currentSpellPoints = 0.0;
	state.maxSpellPoints = 0.0;
	state.playerHurtRemainingSeconds = 0.0;
	state.textModalClosedCallback = []() { };
	state.lootModalClosedCallback = []() { };
	state.dialogueWhereIsDetailEntries.clear();

	dialogueManager.endDialogue();

	inputManager.setInputActionMapActive(InputActionMapName::GameWorld, false);

	const Options &options = game.options;
	if (options.getGraphics_ModernInterface())
	{
		uiManager.setElementActive(game.cursorImageElementInstID, true);
		GameWorldUiModel::setFreeLookActive(game, false);
	}

	game.shouldSimulateScene = false;
	game.shouldRenderScene = false;
}

void GameWorldUI::update(double dt)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	GameState &gameState = game.gameState;
	const Options &options = game.options;
	UiManager &uiManager = game.uiManager;
	TextureManager &textureManager = game.textureManager;
	const Window &window = game.window;
	Renderer &renderer = game.renderer;

	const bool isModernInterface = options.getGraphics_ModernInterface();
	const TextureAsset paletteTextureAsset = GameWorldUiView::getPaletteTextureAsset();

	// Compass
	const Player &player = game.player;
	const Double2 playerDirection = player.getGroundDirectionXZ();
	const Int2 compassSliderPosition = GameWorldUiView::getCompassSliderPosition(game, playerDirection);
	const UiElementInstanceID compassSliderImageElementInstID = uiManager.getElementByName(ElementName_CompassSliderImage);
	const UiElementInstanceID compassFrameImageElementInstID = uiManager.getElementByName(ElementName_CompassFrameImage);
	uiManager.setTransformPosition(compassSliderImageElementInstID, compassSliderPosition);

	const bool isCompassVisible = options.getMisc_ShowCompass() && !gameState.isCamping();
	GameWorldUI::setCompassVisible(isCompassVisible);

	constexpr int classicViewHeight = ArenaRenderUtils::SCENE_VIEW_HEIGHT;
	const Int2 windowDims = window.getPixelDimensions();
	const Double2 windowDimsReal(static_cast<double>(windowDims.x), static_cast<double>(windowDims.y));

	// Weapon
	const UiElementInstanceID weaponImageElementInstID = uiManager.getElementByName(ElementName_WeaponImage);
	const bool isWeaponVisible = IsPlayerWeaponVisible(player);
	uiManager.setElementActive(weaponImageElementInstID, isWeaponVisible);
	if (isWeaponVisible)
	{
		const WeaponAnimationLibrary &weaponAnimLibrary = WeaponAnimationLibrary::getInstance();
		const WeaponAnimationDefinitionID weaponAnimDefID = player.getEquippedWeaponAnimationDefID();
		const WeaponAnimationDefinition &weaponAnimDef = weaponAnimLibrary.getDefinition(weaponAnimDefID);
		const WeaponAnimationInstance &weaponAnimInst = player.weaponAnimInst;
		const int weaponAnimFrameIndex = WeaponAnimationUtils::getFrameIndex(weaponAnimInst, weaponAnimDef);
		DebugAssertIndex(weaponAnimDef.frames, weaponAnimFrameIndex);
		const WeaponAnimationDefinitionFrame &weaponAnimFrame = weaponAnimDef.frames[weaponAnimFrameIndex];
		const UiTextureID weaponAnimTextureID = uiManager.getOrAddTexture(weaponAnimFrame.textureAsset, paletteTextureAsset, textureManager, renderer);
		const std::optional<Int2> weaponTextureDims = renderer.tryGetUiTextureDims(weaponAnimTextureID);
		DebugAssert(weaponTextureDims.has_value());

		Int2 weaponPosition;
		Int2 weaponSize;
		if (isModernInterface)
		{
			const Double2 weaponOffsetPercents(
				static_cast<double>(weaponAnimFrame.xOffset) / ArenaRenderUtils::SCREEN_WIDTH_REAL,
				static_cast<double>(weaponAnimFrame.yOffset) / static_cast<double>(classicViewHeight));
			const Double2 weaponTextureScreenSizePercents(
				static_cast<double>(weaponTextureDims->x) / ArenaRenderUtils::SCREEN_WIDTH_REAL,
				static_cast<double>(weaponTextureDims->y) / static_cast<double>(classicViewHeight));

			weaponPosition = Int2(
				MathUtils::roundToInt(weaponOffsetPercents.x * windowDimsReal.x),
				MathUtils::roundToInt(weaponOffsetPercents.y * windowDimsReal.y));
			weaponSize = Int2(
				MathUtils::roundToInt(weaponTextureScreenSizePercents.x * windowDimsReal.x),
				MathUtils::roundToInt(weaponTextureScreenSizePercents.y * windowDimsReal.y));
		}
		else
		{
			weaponPosition = Int2(weaponAnimFrame.xOffset, weaponAnimFrame.yOffset);
			weaponSize = *weaponTextureDims;
		}

		uiManager.setTransformPosition(weaponImageElementInstID, weaponPosition);
		uiManager.setTransformSize(weaponImageElementInstID, weaponSize);
		uiManager.setImageTexture(weaponImageElementInstID, weaponAnimTextureID);
	}

	// Spell cast
	const UiElementInstanceID spellCastImageElementInstID = uiManager.getElementByName(ElementName_SpellCastImage);
	const bool isSpellCastVisible = player.spellAnimInst.isValid();
	uiManager.setElementActive(spellCastImageElementInstID, isSpellCastVisible);
	if (isSpellCastVisible)
	{
		const SpellAnimationDefinition &spellAnimDef = SpellAnimationLibrary::getInstance().getDefinition(player.spellAnimInst.defID);
		const SpellAnimationInstance &spellAnimInst = player.spellAnimInst;
		const int spellAnimFrameIndex = MathUtils::getInterpolatedIndex(spellAnimDef.textureAssets.getCount(), spellAnimInst.getProgressPercent());
		DebugAssertIndex(spellAnimDef.textureAssets, spellAnimFrameIndex);
		const TextureAsset &spellAnimFrameTextureAsset = spellAnimDef.textureAssets[spellAnimFrameIndex];
		const UiTextureID spellAnimTextureID = uiManager.getOrAddSpellAnimationTexture(spellAnimFrameTextureAsset, paletteTextureAsset, textureManager, renderer);
		const std::optional<Int2> spellTextureDims = renderer.tryGetUiTextureDims(spellAnimTextureID);
		DebugAssert(spellTextureDims.has_value());

		Int2 spellCastPosition;
		Int2 spellCastSize;
		if (isModernInterface)
		{
			const Double2 spellOffsetPercents(0.5, 1.0); // Bottom of screen.
			const Double2 spellTextureScreenSizePercents(
				static_cast<double>(spellTextureDims->x) / ArenaRenderUtils::SCREEN_WIDTH_REAL,
				static_cast<double>(spellTextureDims->y) / static_cast<double>(classicViewHeight));

			spellCastPosition = Int2(
				MathUtils::roundToInt(spellOffsetPercents.x * windowDimsReal.x),
				MathUtils::roundToInt(spellOffsetPercents.y * windowDimsReal.y));
			spellCastSize = Int2(
				MathUtils::roundToInt(spellTextureScreenSizePercents.x * windowDimsReal.x),
				MathUtils::roundToInt(spellTextureScreenSizePercents.y * windowDimsReal.y));
		}
		else
		{
			spellCastPosition = Int2(ArenaRenderUtils::SCREEN_CENTER.x, ArenaRenderUtils::SCENE_VIEW_HEIGHT);
			spellCastSize = Int2(spellAnimDef.width, spellAnimDef.height);
		}

		uiManager.setTransformPosition(spellCastImageElementInstID, spellCastPosition);
		uiManager.setTransformSize(spellCastImageElementInstID, spellCastSize);
		uiManager.setImageTexture(spellCastImageElementInstID, spellAnimTextureID);
	}

	// Boat
	const UiElementInstanceID boatImageElementInstID = uiManager.getElementByName(ElementName_BoatImage);
	uiManager.setElementActive(boatImageElementInstID, player.vehicleState.isInVehicle());

	if (isModernInterface)
	{
		constexpr int boatClassicTextureHeight = 78;
		constexpr int boatModernTextureExtraHeight = ArenaRenderUtils::SCENE_UI_HEIGHT / 4; // Original art doesn't look good stretched out.
		constexpr int boatModernTextureHeight = boatClassicTextureHeight + boatModernTextureExtraHeight;
		uiManager.setTransformPosition(boatImageElementInstID, Int2(ArenaRenderUtils::SCREEN_CENTER.x, ArenaRenderUtils::SCREEN_HEIGHT));
		uiManager.setTransformSize(boatImageElementInstID, Int2(ArenaRenderUtils::SCREEN_WIDTH, boatModernTextureHeight));
	}

	// Status bars
	if (isModernInterface)
	{
		const UiElementInstanceID statusBarsImageElementInstID = uiManager.getElementByName(ElementName_StatusBarsImage);
		const Int2 statusBarsModernModePosition = GetStatusBarsModernModePosition(game.window);
		uiManager.setTransformPosition(statusBarsImageElementInstID, statusBarsModernModePosition);
	}

	const int previousHealthBarHeight = GameWorldUiView::getStatusBarCurrentPixelHeight(state.currentHealth, state.maxHealth);
	const int previousStaminaBarHeight = GameWorldUiView::getStatusBarCurrentPixelHeight(state.currentStamina, state.maxStamina);
	const int previousSpellPointsBarHeight = GameWorldUiView::getStatusBarCurrentPixelHeight(state.currentSpellPoints, state.maxSpellPoints);
	const int currentHealthBarHeight = GameWorldUiView::getStatusBarCurrentPixelHeight(player.currentHealth, player.maxHealth);
	const int currentStaminaBarHeight = GameWorldUiView::getStatusBarCurrentPixelHeight(player.currentStamina, player.maxStamina);
	const int currentSpellPointsBarHeight = GameWorldUiView::getStatusBarCurrentPixelHeight(player.currentSpellPoints, player.maxSpellPoints);

	const bool isStatusBarsTextureDirty = (previousHealthBarHeight != currentHealthBarHeight) ||
		(previousStaminaBarHeight != currentStaminaBarHeight) ||
		(previousSpellPointsBarHeight != currentSpellPointsBarHeight);

	if (isStatusBarsTextureDirty)
	{
		state.currentHealth = player.currentHealth;
		state.maxHealth = player.maxHealth;
		state.currentStamina = player.currentStamina;
		state.maxStamina = player.maxStamina;
		state.currentSpellPoints = player.currentSpellPoints;
		state.maxSpellPoints = player.maxSpellPoints;
		GameWorldUiView::updateStatusBarsTexture(state.statusBarsTextureID, player, renderer);
	}

	// Trigger/action/effect text
	const bool isTriggerTextVisible = GameWorldUI::isTriggerTextVisible();
	const UiElementInstanceID triggerTextBoxElementInstID = uiManager.getElementByName(ElementName_TriggerTextBox);
	uiManager.setElementActive(triggerTextBoxElementInstID, isTriggerTextVisible);

	const bool isActionTextVisible = GameWorldUI::isActionTextVisible();
	const UiElementInstanceID actionTextBoxElementInstID = uiManager.getElementByName(ElementName_ActionTextBox);
	uiManager.setElementActive(actionTextBoxElementInstID, isActionTextVisible);

	const bool isEffectTextVisible = GameWorldUI::isEffectTextVisible();
	const UiElementInstanceID effectTextBoxElementInstID = uiManager.getElementByName(ElementName_EffectTextBox);
	uiManager.setElementActive(effectTextBoxElementInstID, isEffectTextVisible);

	const bool isCampingHoursTextVisible = GameWorldUI::isCampingHoursTextVisible();
	const UiElementInstanceID campingHoursTextBoxElementInstID = uiManager.getElementByName(ElementName_CampingHoursTextBox);
	uiManager.setElementActive(campingHoursTextBoxElementInstID, isCampingHoursTextVisible);

	if (!isModernInterface)
	{
		const PlayerStatusGradientType statusGradientType = GameWorldUiModel::getCurrentPlayerStatusGradientType(player);
		const TextureAsset statusGradientTextureAsset = GameWorldUiView::getStatusGradientTextureAsset(statusGradientType);
		const UiTextureID statusGradientTextureID = uiManager.getOrAddTexture(statusGradientTextureAsset, paletteTextureAsset, textureManager, renderer);
		const UiElementInstanceID statusGradientElementInstID = uiManager.getElementByName(ElementName_StatusGradientImage);
		uiManager.setImageTexture(statusGradientElementInstID, statusGradientTextureID);

		const InputManager &inputManager = game.inputManager;
		const Int2 cursorPosition = inputManager.getMousePosition();

		int arrowCursorRegionIndex = -1;
		for (int i = 0; i < GameWorldUiView::ArrowCursorRegionCount; i++)
		{
			const Rect &nativeCursorRegion = state.nativeCursorRegions[i];
			if (nativeCursorRegion.contains(cursorPosition))
			{
				arrowCursorRegionIndex = i;
				break;
			}
		}

		if (arrowCursorRegionIndex >= 0)
		{
			const UiTextureID cursorTextureID = state.arrowCursorTextureIDs[arrowCursorRegionIndex];

			Span<const UiPivotType> arrowCursorPivotTypes = GameWorldUiView::ArrowCursorPivotTypes;
			const UiPivotType cursorPivotType = arrowCursorPivotTypes[arrowCursorRegionIndex];
			game.setCursorOverride(UiCursorOverrideState(cursorTextureID, cursorPivotType));
		}
		else
		{
			game.setCursorOverride(std::nullopt);
		}
	}

	// Player hurt.
	const bool isPlayerHurtVisible = state.playerHurtRemainingSeconds > 0.0;
	const UiElementInstanceID playerHurtImageElementInstID = uiManager.getElementByName(ElementName_PlayerHurtImage);
	uiManager.setElementActive(playerHurtImageElementInstID, isPlayerHurtVisible);

	if (isPlayerHurtVisible)
	{
		state.playerHurtRemainingSeconds = std::max(state.playerHurtRemainingSeconds - dt, 0.0);
	}
}

void GameWorldUI::onScreenToWorldInteraction(Int2 windowPoint, bool isPrimaryInteraction)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	GameState &gameState = game.gameState;
	if (gameState.isCamping())
	{
		return;
	}

	const InputManager &inputManager = game.inputManager;
	const bool debugFadeVoxel = isPrimaryInteraction && inputManager.keyIsDown(SDL_SCANCODE_G);
	PlayerLogic::handleScreenToWorldInteraction(game, windowPoint, isPrimaryInteraction, debugFadeVoxel);
}

void GameWorldUI::updateDoorKeys()
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	const Player &player = game.player;
	UiManager &uiManager = game.uiManager;
	const Renderer &renderer = game.renderer;

	const Span<const int> keyInventory = player.keyInventory;
	for (int i = 0; i < state.keyTextureIDs.getCount(); i++)
	{
		const std::string keyImageElementName = GetKeyImageElementName(i);
		const UiElementInstanceID keyImageElementInstID = uiManager.getElementByName(keyImageElementName.c_str());

		const int keyID = keyInventory[i];
		const bool isKeyVisible = game.shouldSimulateScene && (keyID != ArenaItemUtils::InvalidDoorKeyID);
		uiManager.setElementActive(keyImageElementInstID, isKeyVisible);

		if (isKeyVisible)
		{
			const UiTextureID keyTextureID = state.keyTextureIDs[keyID];
			const std::optional<Int2> keyDimensions = renderer.tryGetUiTextureDims(keyTextureID);
			DebugAssert(keyDimensions.has_value());

			uiManager.setTransformSize(keyImageElementInstID, *keyDimensions);
			uiManager.setImageTexture(keyImageElementInstID, keyTextureID);
		}
	}
}

void GameWorldUI::setCompassVisible(bool visible)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	const UiElementInstanceID compassSliderImageElementInstID = uiManager.getElementByName(ElementName_CompassSliderImage);
	const UiElementInstanceID compassFrameImageElementInstID = uiManager.getElementByName(ElementName_CompassFrameImage);
	uiManager.setElementActive(compassSliderImageElementInstID, visible);
	uiManager.setElementActive(compassFrameImageElementInstID, visible);
}

void GameWorldUI::setInteractionType(GameWorldInteractionType type)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();

	state.interactionType = type;

	switch (type)
	{
	case GameWorldInteractionType::Default:
	{
		GameWorldUI::setActionText("");
		state.actionTextRemainingSeconds = 0.0;
		break;
	}
	case GameWorldInteractionType::Thieving:
	{
		GameWorldUI::setActionText(exeData.thieving.thievingInteractionType.c_str());
		state.actionTextRemainingSeconds = Constants::Infinity;
		break;
	}
	default:
		DebugNotImplementedMsg(std::to_string(static_cast<int>(type)));
		break;
	}
}

void GameWorldUI::onPauseChanged(bool paused)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	const GameState &gameState = game.gameState;
	const Player &player = game.player;
	UiManager &uiManager = game.uiManager;
	const Options &options = game.options;
	const bool isModernInterface = options.getGraphics_ModernInterface();

	game.shouldSimulateScene = !paused;

	const bool isWeaponVisible = !paused && IsPlayerWeaponVisible(player);
	const UiElementInstanceID weaponImageElementInstID = uiManager.getElementByName(ElementName_WeaponImage);
	uiManager.setElementActive(weaponImageElementInstID, isWeaponVisible);

	const bool isSpellCastVisible = !paused && player.spellAnimInst.isValid();
	const UiElementInstanceID spellCastImageElementInstID = uiManager.getElementByName(ElementName_SpellCastImage);
	uiManager.setElementActive(spellCastImageElementInstID, isSpellCastVisible);

	const bool isCompassVisible = !paused && options.getMisc_ShowCompass() && !gameState.isCamping();
	GameWorldUI::setCompassVisible(isCompassVisible);

	GameWorldUI::updateDoorKeys();

	const bool isModernModeReticleVisible = !paused && isModernInterface;
	const UiElementInstanceID modernModeReticleImageElementInstID = uiManager.getElementByName(ElementName_ModernModeReticleImage);
	uiManager.setElementActive(modernModeReticleImageElementInstID, isModernModeReticleVisible);

	if (paused)
	{
		const UiElementInstanceID triggerTextBoxElementInstID = uiManager.getElementByName(ElementName_TriggerTextBox);
		uiManager.setElementActive(triggerTextBoxElementInstID, false);

		const UiElementInstanceID actionTextBoxElementInstID = uiManager.getElementByName(ElementName_ActionTextBox);
		uiManager.setElementActive(actionTextBoxElementInstID, false);

		const UiElementInstanceID effectTextBoxElementInstID = uiManager.getElementByName(ElementName_EffectTextBox);
		uiManager.setElementActive(effectTextBoxElementInstID, false);

		game.setCursorOverride(std::nullopt);
	}

	if (isModernInterface)
	{
		uiManager.setElementActive(game.cursorImageElementInstID, paused);
		GameWorldUiModel::setFreeLookActive(game, !paused);
	}
}

void GameWorldUI::showPlayerHurt()
{
	GameWorldUiState &state = GameWorldUI::state;
	state.playerHurtRemainingSeconds = 1.0 / ArenaRenderUtils::FRAMES_PER_SECOND;
}

int GameWorldUI::getCurrentServiceQuality(ArenaRandom &arenaRandom)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	GameState &gameState = game.gameState;

	const LocationDefinition &locationDef = gameState.getLocationDefinition();
	const LocationCityDefinition &cityDef = locationDef.city;
	const ArenaCityType cityType = cityDef.type;

	const MapDefinitionInterior &mapDefinitionInterior = gameState.getActiveMapDef().getSubDefinition().interior;
	const std::optional<uint16_t> &doorVoxelOffset = mapDefinitionInterior.doorVoxelOffset;

	uint16_t doorVoxelOffsetForServiceQuality = 0;
	if (doorVoxelOffset.has_value())
	{
		doorVoxelOffsetForServiceQuality = *doorVoxelOffset;
	}
	else
	{
		DebugLog("No door voxel offset; using default of 0 to get service quality.");
	}

	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
	return ArenaInteriorUtils::getServiceQuality(doorVoxelOffsetForServiceQuality, cityType, exeData, arenaRandom);
}

ConversationVendorPersonality GameWorldUI::getCurrentVendorPersonality(int serviceQuality)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	const GameState &gameState = game.gameState;
	const MapDefinition &mapDef = gameState.getActiveMapDef();

	ConversationVendorPersonality personality;
	if (gameState.getActiveMapType() == MapType::Interior)
	{
		const MapDefinitionInterior &mapDefinitionInterior = mapDef.getSubDefinition().interior;
		const ArenaInteriorType interiorType = mapDefinitionInterior.interiorType;

		Random &random = game.random;

		if (interiorType == ArenaInteriorType::Tavern)
		{
			personality.value1 = 40 + random.next(21);
			personality.value2 = 1 + random.next(100);
		}
		else if (interiorType == ArenaInteriorType::MagesGuild)
		{
			personality.value1 = 40 + random.next(41);
			personality.value2 = 50 + random.next(51);
		}
		else
		{
			personality.value1 = 30 + random.next(41);
			personality.value2 = 1 + random.next(100);
		}

		personality.value1 += serviceQuality;
		personality.value2 += serviceQuality;
	}

	return personality;
}

bool GameWorldUI::isTriggerTextVisible()
{
	const GameWorldUiState &state = GameWorldUI::state;
	return state.triggerTextRemainingSeconds > 0.0;
}

bool GameWorldUI::isActionTextVisible()
{
	const GameWorldUiState &state = GameWorldUI::state;
	return state.actionTextRemainingSeconds > 0.0;
}

bool GameWorldUI::isEffectTextVisible()
{
	const GameWorldUiState &state = GameWorldUI::state;
	return state.effectTextRemainingSeconds > 0.0;
}

bool GameWorldUI::isCampingHoursTextVisible()
{
	const GameWorldUiState &state = GameWorldUI::state;
	const Game &game = *state.game;
	return game.gameState.isCamping();
}

void GameWorldUI::setTriggerText(const char *str)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName(ElementName_TriggerTextBox);
	uiManager.setTextBoxText(textBoxElementInstID, str);
	uiManager.shrinkTextBoxToFit(textBoxElementInstID, game.renderer);

	GameWorldUI::setTriggerTextDuration(str);
}

void GameWorldUI::setActionText(const char *str)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName(ElementName_ActionTextBox);
	uiManager.setTextBoxText(textBoxElementInstID, str);
	uiManager.shrinkTextBoxToFit(textBoxElementInstID, game.renderer);

	GameWorldUI::setActionTextDuration(str);
}

void GameWorldUI::setEffectText(const char *str)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName(ElementName_EffectTextBox);
	uiManager.setTextBoxText(textBoxElementInstID, str);
	uiManager.shrinkTextBoxToFit(textBoxElementInstID, game.renderer);

	GameWorldUI::setEffectTextDuration(str);
}

void GameWorldUI::setCampingHoursText(const char *str)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName(ElementName_CampingHoursTextBox);
	uiManager.setTextBoxText(textBoxElementInstID, str);
}

void GameWorldUI::setTriggerTextDuration(const std::string_view text)
{
	GameWorldUiState &state = GameWorldUI::state;
	state.triggerTextRemainingSeconds = GameWorldUiView::getTriggerTextSeconds(text);
}

void GameWorldUI::setActionTextDuration(const std::string_view text)
{
	GameWorldUiState &state = GameWorldUI::state;
	state.actionTextRemainingSeconds = GameWorldUiView::getActionTextSeconds(text);
}

void GameWorldUI::setEffectTextDuration(const std::string_view text)
{
	GameWorldUiState &state = GameWorldUI::state;
	state.effectTextRemainingSeconds = GameWorldUiView::getEffectTextSeconds(text);
}

void GameWorldUI::resetTriggerTextDuration()
{
	GameWorldUiState &state = GameWorldUI::state;
	state.triggerTextRemainingSeconds = 0.0;
}

void GameWorldUI::resetActionTextDuration()
{
	GameWorldUiState &state = GameWorldUI::state;
	state.actionTextRemainingSeconds = 0.0;
}

void GameWorldUI::resetEffectTextDuration()
{
	GameWorldUiState &state = GameWorldUI::state;
	state.effectTextRemainingSeconds = 0.0;
}

void GameWorldUI::onMouseButtonChanged(Game &game, MouseButtonType type, Int2 position, bool pressed)
{
	const GameWorldUiState &state = GameWorldUI::state;
	const Rect &centerCursorRegion = state.nativeCursorRegions[GameWorldUiView::CursorMiddleIndex];

	if (pressed)
	{
		GameState &gameState = game.gameState;
		if (gameState.isCamping())
		{
			gameState.clearCampingState();
		}

		const bool isLeftClick = type == MouseButtonType::Left;
		const bool isRightClick = type == MouseButtonType::Right;

		const Options &options = game.options;
		if (options.getGraphics_ModernInterface())
		{
			if (isRightClick)
			{
				Player &player = game.player;
				const WeaponAnimationInstance &weaponAnimInst = player.weaponAnimInst;
				const WeaponAnimationLibrary &weaponAnimLibrary = WeaponAnimationLibrary::getInstance();
				const WeaponAnimationDefinitionID weaponAnimDefID = player.getEquippedWeaponAnimationDefID();
				const WeaponAnimationDefinition &weaponAnimDef = weaponAnimLibrary.getDefinition(weaponAnimDefID);
				DebugAssertIndex(weaponAnimDef.states, weaponAnimInst.currentStateIndex);
				const WeaponAnimationDefinitionState &weaponAnimDefState = weaponAnimDef.states[weaponAnimInst.currentStateIndex];

				const ItemLibrary &itemLibrary = ItemLibrary::getInstance();
				ItemDefinitionID weaponItemDefID = player.getEquippedWeaponItemDefID();
				bool isRangedWeapon = false;
				if (weaponItemDefID >= 0)
				{
					const ItemDefinition &weaponItemDef = itemLibrary.getDefinition(weaponItemDefID);
					isRangedWeapon = weaponItemDef.weapon.isRanged;
				}

				if (WeaponAnimationUtils::isIdle(weaponAnimDefState) && !isRangedWeapon)
				{
					CardinalDirectionName randomMeleeSwingDirection = PlayerLogic::getRandomMeleeSwingDirection(game.random);
					player.queuedMeleeSwingDirection = static_cast<int>(randomMeleeSwingDirection);
				}
			}
		}
		else
		{
			if (centerCursorRegion.contains(position))
			{
				if (isLeftClick)
				{
					GameWorldUI::onScreenToWorldInteraction(position, true);
				}
				else if (isRightClick)
				{
					GameWorldUI::onScreenToWorldInteraction(position, false);
				}
			}
		}
	}
}

void GameWorldUI::onMouseButtonHeld(Game &game, MouseButtonType type, Int2 position, double dt)
{
	const GameWorldUiState &state = GameWorldUI::state;
	const Options &options = game.options;
	const Rect &centerCursorRegion = state.nativeCursorRegions[GameWorldUiView::CursorMiddleIndex];
	if (!options.getGraphics_ModernInterface() && !centerCursorRegion.contains(position))
	{
		if (type == MouseButtonType::Left)
		{
			// @todo: move out of PlayerLogicController::handlePlayerTurning() and handlePlayerAttack()
		}
	}
}

void GameWorldUI::onWindowResized(int width, int height)
{
	GameWorldUiState &state = GameWorldUI::state;
	state.updateNativeCursorRegions(width, height);

	Game &game = *state.game;
	Renderer &renderer = game.renderer;

	if (state.playerHurtTextureID >= 0)
	{
		renderer.freeUiTexture(state.playerHurtTextureID);
		state.playerHurtTextureID = -1;
	}

	UiManager &uiManager = game.uiManager;
	const Window &window = game.window;
	state.playerHurtTextureID = GameWorldUiView::allocPlayerHurtTexture(window.getSceneViewAspectRatio(), window.fullGameWindow, renderer);

	const UiElementInstanceID playerHurtImageElementInstID = uiManager.getElementByName(ElementName_PlayerHurtImage);
	uiManager.setTransformSize(playerHurtImageElementInstID, window.getSceneViewDimensions());
	uiManager.setImageTexture(playerHurtImageElementInstID, state.playerHurtTextureID);
}

void GameWorldUI::onCharacterSheetButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	GameState &gameState = game.gameState;
	if (gameState.isCamping())
	{
		return;
	}

	game.setNextContext(CharacterUI::ContextName);
}

void GameWorldUI::onWeaponToggleButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	GameState &gameState = game.gameState;
	if (gameState.isCamping())
	{
		return;
	}

	if (!game.canPlayerMoveAndTurn())
	{
		return;
	}

	Player &player = game.player;
	WeaponAnimationInstance &weaponAnimInst = player.weaponAnimInst;
	const WeaponAnimationLibrary &weaponAnimLibrary = WeaponAnimationLibrary::getInstance();
	const WeaponAnimationDefinitionID weaponAnimDefID = player.getEquippedWeaponAnimationDefID();
	const WeaponAnimationDefinition &weaponAnimDef = weaponAnimLibrary.getDefinition(weaponAnimDefID);
	const WeaponAnimationDefinitionState &weaponAnimDefState = weaponAnimDef.states[weaponAnimInst.currentStateIndex];

	int newStateIndex = -1;
	int nextStateIndex = -1;
	if (WeaponAnimationUtils::isSheathed(weaponAnimDefState))
	{
		weaponAnimDef.tryGetStateIndex(WeaponAnimationUtils::STATE_UNSHEATHING.c_str(), &newStateIndex);
		weaponAnimDef.tryGetStateIndex(WeaponAnimationUtils::STATE_IDLE.c_str(), &nextStateIndex);
	}
	else if (WeaponAnimationUtils::isIdle(weaponAnimDefState))
	{
		weaponAnimDef.tryGetStateIndex(WeaponAnimationUtils::STATE_SHEATHING.c_str(), &newStateIndex);
		weaponAnimDef.tryGetStateIndex(WeaponAnimationUtils::STATE_SHEATHED.c_str(), &nextStateIndex);
	}

	if (newStateIndex >= 0)
	{
		weaponAnimInst.setStateIndex(newStateIndex);
		weaponAnimInst.setNextStateIndex(nextStateIndex);
	}
}

void GameWorldUI::onMapButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	GameState &gameState = game.gameState;
	if (gameState.isCamping())
	{
		return;
	}

	if (mouseButtonType == MouseButtonType::Left)
	{
		game.setNextContext(AutomapUI::ContextName);
	}
	else if (mouseButtonType == MouseButtonType::Right)
	{
		const MapType mapType = gameState.getActiveMapType();
		const EntityChunkManager &entityChunkManager = game.sceneManager.entityChunkManager;
		const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();

		const Player &player = game.player;
		const WorldDouble3 playerTravelPosition = player.getEyePosition();
		const bool isPlayerSafeToTravel = !entityChunkManager.anyEnemiesNearby(playerTravelPosition);
		const bool isPlayerInBoat = false; // @todo vehicle support
		const bool isPlayerAllowedToTravel = mapType != MapType::Interior;

		std::string text;
		if (!isPlayerSafeToTravel)
		{
			text = exeData.travel.notSafeToTravel;
		}
		else if (isPlayerInBoat)
		{
			text = exeData.travel.notAllowedToTravelInBoat;
		}
		else if (!isPlayerAllowedToTravel)
		{
			text = exeData.travel.notAllowedToTravel;
		}

		if (!text.empty())
		{
			GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, GameWorldUiView::StatusModalTextAlignment);
		}
		else
		{
			game.setNextContext(WorldMapUI::ContextName);
		}
	}
	else
	{
		DebugNotImplementedMsg(std::to_string(static_cast<int>(mouseButtonType)));
	}
}

void GameWorldUI::onStealButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	GameState &gameState = game.gameState;
	if (gameState.isCamping())
	{
		return;
	}

	GameWorldUI::setInteractionType(GameWorldInteractionType::Thieving);
}

void GameWorldUI::onStatusButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	GameState &gameState = game.gameState;
	if (gameState.isCamping())
	{
		return;
	}

	const std::string text = GameWorldUiModel::getStatusButtonText(game);
	GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, GameWorldUiView::StatusModalTextAlignment);
}

void GameWorldUI::onMagicButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	GameState &gameState = game.gameState;
	if (gameState.isCamping())
	{
		return;
	}

	Player &player = game.player;
	const CharacterClassDefinition &charClassDef = CharacterClassLibrary::getInstance().getDefinition(player.charClassDefID);
	if (!charClassDef.castsMagic)
	{
		return;
	}

	if (player.castingSpellIndex >= 0)
	{
		// Already preparing to cast.
		return;
	}

	const int spellPointCost = 10; // @todo original spell costs
	const bool canPlayerAffordSpellCast = static_cast<int>(player.currentSpellPoints) >= spellPointCost;
	if (!canPlayerAffordSpellCast)
	{
		return;
	}

	player.currentSpellPoints -= spellPointCost;

	Random &random = game.random;
	constexpr int spellProjectileTypeCount = CombatLogic::SPELL_PROJECTILE_TYPE_COUNT;
	const int spellIndex = random.next(spellProjectileTypeCount);
	player.castingSpellIndex = spellIndex;

	// @todo put these into SpellDefinitions eventually
	constexpr SpellAnimationType spellAnimTypes[spellProjectileTypeCount] =
	{
		SpellAnimationType::Acid,
		SpellAnimationType::Acid,
		SpellAnimationType::Shock,
		SpellAnimationType::Shock,
		SpellAnimationType::Fire,
		SpellAnimationType::Fire,
		SpellAnimationType::Smoke,
		SpellAnimationType::Smoke,
		SpellAnimationType::Ice,
		SpellAnimationType::Ice,
		SpellAnimationType::Magic,
		SpellAnimationType::Magic
	};

	DebugAssertIndex(spellAnimTypes, spellIndex);
	const SpellAnimationType spellAnimType = spellAnimTypes[spellIndex];
	player.setSpellAnimation(spellAnimType);
}

void GameWorldUI::onLogbookButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	GameState &gameState = game.gameState;
	if (gameState.isCamping())
	{
		return;
	}

	game.setNextContext(LogbookUI::ContextName);
}

void GameWorldUI::onUseItemButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	GameState &gameState = game.gameState;
	if (gameState.isCamping())
	{
		return;
	}

	DebugLog("Use item.");
}

void GameWorldUI::onCampButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	GameState &gameState = game.gameState;
	if (gameState.isCamping())
	{
		gameState.clearCampingState();
		return;
	}

	const MapType mapType = gameState.getActiveMapType();
	const MapSubDefinition &mapSubDef = gameState.getActiveMapDef().getSubDefinition();
	const EntityChunkManager &entityChunkManager = game.sceneManager.entityChunkManager;
	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();

	const Player &player = game.player;
	const WorldDouble3 playerRestPosition = player.getEyePosition();
	const bool isPlayerSafeForResting = !entityChunkManager.anyEnemiesNearby(playerRestPosition);
	const bool isPlayerAllowedToRest = (mapType != MapType::City) && player.groundState.onGround && !player.groundState.isSwimming;
	const bool isPlayerAttemptingRestInTavern = (mapType == MapType::Interior) && (mapSubDef.interior.interiorType == ArenaInteriorType::Tavern);

	std::string text;
	if (!isPlayerSafeForResting)
	{
		text = exeData.camping.enemiesNearbyBeforeResting;
	}
	else if (!isPlayerAllowedToRest)
	{
		text = exeData.camping.campingNotAllowed;
	}
	else if (isPlayerAttemptingRestInTavern)
	{
		if (!gameState.canUseTavernRentedRoomForCamping())
		{
			text = exeData.camping.tavernBedNotRented;
		}
	}

	if (!text.empty())
	{
		GameWorldTextModalUI::show(text.c_str(), ArenaFontName::A, GameWorldUiView::StatusModalTextAlignment);
	}
	else
	{
		GameWorldCampModalUI::show();
	}
}

void GameWorldUI::onScrollUpButtonSelected(MouseButtonType mouseButtonType)
{
	// Nothing yet.
}

void GameWorldUI::onScrollDownButtonSelected(MouseButtonType mouseButtonType)
{
	// Nothing yet.
}

void GameWorldUI::onActivateInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		Game &game = values.game;
		const Options &options = game.options;
		if (options.getGraphics_ModernInterface())
		{
			const Int2 screenPoint = GameWorldUiView::getNativeWindowCenter(game.window);
			GameWorldUI::onScreenToWorldInteraction(screenPoint, true);
		}
	}
}

void GameWorldUI::onInspectInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		Game &game = values.game;
		const Options &options = game.options;
		if (options.getGraphics_ModernInterface())
		{
			const Int2 screenPoint = GameWorldUiView::getNativeWindowCenter(game.window);
			GameWorldUI::onScreenToWorldInteraction(screenPoint, false);
		}
	}
}

void GameWorldUI::onCharacterSheetInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldUI::onCharacterSheetButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldUI::onToggleWeaponInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldUI::onWeaponToggleButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldUI::onAutomapInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldUI::onMapButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldUI::onWorldMapInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldUI::onMapButtonSelected(MouseButtonType::Right);
	}
}

void GameWorldUI::onStealInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldUI::onStealButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldUI::onStatusInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldUI::onStatusButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldUI::onCastMagicInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldUI::onMagicButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldUI::onLogbookInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldUI::onLogbookButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldUI::onUseItemInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldUI::onUseItemButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldUI::onCampInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldUI::onCampButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldUI::onToggleCompassInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		Game &game = values.game;
		Options &options = game.options;
		const bool isCompassVisible = !options.getMisc_ShowCompass();
		options.setMisc_ShowCompass(isCompassVisible);
	}
}

void GameWorldUI::onPlayerPositionInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		Game &game = values.game;
		const GameState &gameState = game.gameState;
		if (gameState.isCamping())
		{
			return;
		}

		const std::string text = GameWorldUiModel::getPlayerPositionText(game);
		GameWorldUI::setActionText(text.c_str());
	}
}

void GameWorldUI::onPauseMenuInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		Game &game = values.game;
		GameState &gameState = game.gameState;
		if (gameState.isCamping())
		{
			gameState.clearCampingState();
			return;
		}

		game.setNextContext(PauseMenuUI::ContextName);
	}
}

void GameWorldTextModalUI::show(const char *str, const std::string &fontName, TextAlignment alignment, const GameWorldModalClosedCallback &callback)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	Renderer &renderer = game.renderer;

	state.textModalClosedCallback = callback;

	Int2 center = GameWorldUiView::getStatusModalTextCenterPoint(game);
	const bool isInDialogue = game.dialogueManager.entityInstID >= 0;
	if (isInDialogue)
	{
		center = ArenaRenderUtils::SCREEN_CENTER;
	}

	const UiElementInstanceID imageElementInstID = uiManager.getElementByName("GameWorldTextModalImage");
	uiManager.setTransformPosition(imageElementInstID, center);

	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName("GameWorldTextModalTextBox");
	uiManager.setTransformPosition(textBoxElementInstID, center);
	uiManager.setTextBoxText(textBoxElementInstID, str);
	uiManager.setTextBoxFont(textBoxElementInstID, fontName.c_str());
	uiManager.setTextBoxAlignment(textBoxElementInstID, alignment);
	uiManager.shrinkTextBoxToFit(textBoxElementInstID, renderer);

	uiManager.setContextEnabled(state.textModalContextInstID, true);

	GameWorldUI::onPauseChanged(true);
}

void GameWorldTextModalUI::show(const char *str, const std::string &fontName, TextAlignment alignment)
{
	auto callback = []()
	{
		GameWorldUiState &state = GameWorldUI::state;
		Game &game = *state.game;
		GameWorldUiController::onModalSelected(game);
	};

	GameWorldTextModalUI::show(str, fontName, alignment, callback);
}

void GameWorldTextModalUI::onBackButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	state.textModalClosedCallback();
	state.textModalClosedCallback = []() { };
}

void GameWorldTextModalUI::onBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldTextModalUI::onBackButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldLootModalUI::show(ItemInventory &itemInventory, const GameWorldModalClosedCallback &callback)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	InputManager &inputManager = game.inputManager;
	UiManager &uiManager = game.uiManager;

	state.lootModalClosedCallback = callback;

	const UiElementInstanceID listBoxElementInstID = uiManager.getElementByName(ElementName_LootModalListBox);
	uiManager.clearListBox(listBoxElementInstID);

	uiManager.clearMouseScrollChangedListeners(GameWorldLootModalUI::ContextName, inputManager);
	uiManager.addMouseScrollChangedListener(GameWorldLootModalUI::onMouseWheelScrollChanged, GameWorldLootModalUI::ContextName, inputManager);

	for (int i = 0; i < itemInventory.getTotalSlotCount(); i++)
	{
		const ItemInstance &itemInst = itemInventory.getSlot(i);
		if (!itemInst.isValid())
		{
			continue;
		}

		const ItemLibrary &itemLibrary = ItemLibrary::getInstance();
		const ItemDefinition &itemDef = itemLibrary.getDefinition(itemInst.defID);
		std::string itemDisplayName = GetLootItemDisplayNameWithQty(itemDef, itemInst.stackAmount);
		const int lootInventorySlotIndex = i;

		auto listBoxItemCallback = [&game, &itemInventory, &uiManager, &itemLibrary, listBoxElementInstID, lootInventorySlotIndex](MouseButtonType)
		{
			ItemInstance &selectedItemInst = itemInventory.getSlot(lootInventorySlotIndex);
			const ItemDefinitionID selectedItemDefID = selectedItemInst.defID;
			DebugAssert(selectedItemDefID >= 0);
			const ItemDefinition &selectedItemDef = itemLibrary.getDefinition(selectedItemDefID);

			Player &player = game.player;
			if (selectedItemDef.type == ItemType::Gold)
			{
				player.gold += selectedItemInst.stackAmount;
			}
			else
			{
				ItemInventory &playerInventory = player.inventory;
				playerInventory.insert(selectedItemDefID, selectedItemInst.stackAmount);
			}

			selectedItemInst.defID = -1;

			if (itemInventory.getOccupiedSlotCount() == 0)
			{
				GameWorldLootModalUI::onBackButtonSelected(MouseButtonType::Right);
			}

			// The list box item index is the # of remaining filled slots in the loot inventory up to this slot index.
			const int listBoxItemIndex = itemInventory.getValidSlotCountBeforeIndex(lootInventorySlotIndex);
			uiManager.eraseListBoxItem(listBoxElementInstID, listBoxItemIndex);
		};

		UiListBoxItem listBoxItem;
		listBoxItem.init(itemDisplayName, std::nullopt, listBoxItemCallback);
		uiManager.insertBackListBoxItem(listBoxElementInstID, std::move(listBoxItem));
	}

	// @todo sword cursor

	uiManager.setContextEnabled(state.lootModalContextInstID, true);

	GameWorldUI::onPauseChanged(true);
}

void GameWorldLootModalUI::onListBoxUpButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	const UiElementInstanceID listBoxElementInstID = uiManager.getElementByName(ElementName_LootModalListBox);
	uiManager.scrollListBoxUp(listBoxElementInstID);
}

void GameWorldLootModalUI::onListBoxDownButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	const UiElementInstanceID listBoxElementInstID = uiManager.getElementByName(ElementName_LootModalListBox);
	uiManager.scrollListBoxDown(listBoxElementInstID);
}

void GameWorldLootModalUI::onBackButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	state.lootModalClosedCallback();
	state.lootModalClosedCallback = []() { };
	GameWorldUI::onPauseChanged(false);
}

void GameWorldLootModalUI::onBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldLootModalUI::onBackButtonSelected(MouseButtonType::Right);
	}
}

void GameWorldLootModalUI::onMouseWheelScrollChanged(Game &game, MouseWheelScrollType type, Int2 position)
{
	UiManager &uiManager = game.uiManager;
	const UiElementInstanceID listBoxElementInstID = uiManager.getElementByName(ElementName_LootModalListBox);

	if (type == MouseWheelScrollType::Down)
	{
		uiManager.scrollListBoxDown(listBoxElementInstID);
	}
	else if (type == MouseWheelScrollType::Up)
	{
		uiManager.scrollListBoxUp(listBoxElementInstID);
	}
}

void GameWorldCampModalUI::show()
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	InputManager &inputManager = game.inputManager;
	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();

	const UiElementInstanceID campModalMessageBoxElementInstID = uiManager.getElementByName("GameWorldCampModalMessageBox");
	uiManager.setMessageBoxTitleText(campModalMessageBoxElementInstID, GameWorldUiModel::getCampModalTitleText(exeData).c_str());
	uiManager.setMessageBoxButtonText(campModalMessageBoxElementInstID, 0, GameWorldUiModel::getCampModalManualHoursText(exeData).c_str());
	uiManager.setMessageBoxButtonText(campModalMessageBoxElementInstID, 1, GameWorldUiModel::getCampModalUntilHealedText(exeData).c_str());

	uiManager.setContextEnabled(state.campModalContextInstID, true);
	inputManager.setInputActionMapActive(InputActionMapName::Camping, true);
	GameWorldUI::onPauseChanged(true);
}

void GameWorldCampModalUI::onManualHoursButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	game.uiManager.disableTopMostContext();
	game.inputManager.setInputActionMapActive(InputActionMapName::Camping, false);
	GameWorldCampManualHoursModalUI::show();
}

void GameWorldCampModalUI::onUntilHealedButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	game.uiManager.disableTopMostContext();
	game.inputManager.setInputActionMapActive(InputActionMapName::Camping, false);

	const Player &player = game.player;
	if (!player.canRestUntilHealed())
	{
		const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
		GameWorldTextModalUI::show(exeData.camping.alreadyFullyRested.c_str(), ArenaFontName::A, GameWorldUiView::StatusModalTextAlignment);
		return;
	}

	GameState &gameState = game.gameState;
	gameState.setCampingUntilHealed();

	GameWorldUI::onPauseChanged(false);
}

void GameWorldCampModalUI::onBackButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	game.uiManager.disableTopMostContext();
	game.inputManager.setInputActionMapActive(InputActionMapName::Camping, false);
	GameWorldUI::onPauseChanged(false);
}

void GameWorldCampModalUI::onManualHoursInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldCampModalUI::onManualHoursButtonSelected(MouseButtonType::Right);
	}
}

void GameWorldCampModalUI::onUntilHealedInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldCampModalUI::onUntilHealedButtonSelected(MouseButtonType::Right);
	}
}

void GameWorldCampModalUI::onBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldCampModalUI::onBackButtonSelected(MouseButtonType::Right);
	}
}

void GameWorldCampManualHoursModalUI::show()
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	InputManager &inputManager = game.inputManager;
	Renderer &renderer = game.renderer;
	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();

	state.campManualHoursInputText.clear();

	const UiElementInstanceID imageElementInstID = uiManager.getElementByName("GameWorldCampManualHoursModalImage");
	const Int2 imagePosition = GameWorldUiView::getInterfaceCenter(game);
	uiManager.setTransformPosition(imageElementInstID, imagePosition);

	const UiElementInstanceID textBoxElementInstID = uiManager.getElementByName("GameWorldCampManualHoursModalTextBox");
	const Int2 textBoxPosition = imagePosition;
	uiManager.setTransformPosition(textBoxElementInstID, textBoxPosition);
	uiManager.setTextBoxText(textBoxElementInstID, GameWorldUiModel::getCampManualHoursModalText(exeData).c_str());
	uiManager.shrinkTextBoxToFit(textBoxElementInstID, renderer);

	const UiElementInstanceID inputTextBoxElementInstID = uiManager.getElementByName(ElementName_CampManualHoursModalInputTextBox);
	uiManager.setTransformPosition(inputTextBoxElementInstID, textBoxPosition + Int2(95, 0));
	uiManager.setTextBoxText(inputTextBoxElementInstID, "");

	uiManager.setContextEnabled(state.campManualHoursModalContextInstID, true);

	inputManager.setTextInputMode(true);
}

void GameWorldCampManualHoursModalUI::onBackButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	game.uiManager.disableTopMostContext();
	game.inputManager.setTextInputMode(false);
	GameWorldUI::onPauseChanged(false);
}

void GameWorldCampManualHoursModalUI::onAcceptInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldCampManualHoursModalUI::onBackButtonSelected(MouseButtonType::Right);

		GameWorldUiState &state = GameWorldUI::state;
		Game &game = *state.game;
		const std::string &inputText = state.campManualHoursInputText;
		if (inputText.empty())
		{
			return;
		}

		int hoursCount = 0;
		try
		{
			size_t index = 0;
			hoursCount = std::stoi(inputText, &index);
			if (index != inputText.size())
			{
				return;
			}
		}
		catch (std::exception)
		{
			return;
		}

		if (hoursCount > 0)
		{
			GameState &gameState = game.gameState;
			gameState.setCampingManualHours(hoursCount);
		}
	}
}

void GameWorldCampManualHoursModalUI::onBackInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldCampManualHoursModalUI::onBackButtonSelected(MouseButtonType::Right);
	}
}

void GameWorldCampManualHoursModalUI::onBackspaceInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldUiState &state = GameWorldUI::state;
		Game &game = *state.game;
		UiManager &uiManager = game.uiManager;

		std::string &inputText = state.campManualHoursInputText;
		if (TextEntry::backspace(inputText))
		{
			const UiElementInstanceID inputTextBoxElementInstID = uiManager.getElementByName(ElementName_CampManualHoursModalInputTextBox);
			uiManager.setTextBoxText(inputTextBoxElementInstID, inputText.c_str());
		}
	}
}

void GameWorldCampManualHoursModalUI::onTextInput(const std::string_view text)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;

	std::string &inputText = state.campManualHoursInputText;
	auto isCharAllowed = [](char c)
	{
		return (c >= '0') && (c <= '9'); // Numbers only
	};

	constexpr int maxCampHourDigits = 3;
	if (TextEntry::append(inputText, text, isCharAllowed, maxCampHourDigits))
	{
		const UiElementInstanceID inputTextBoxElementInstID = uiManager.getElementByName(ElementName_CampManualHoursModalInputTextBox);
		uiManager.setTextBoxText(inputTextBoxElementInstID, inputText.c_str());
	}
}

void GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType messageBoxType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	InputManager &inputManager = game.inputManager;
	UiManager &uiManager = game.uiManager;
	TextureManager &textureManager = game.textureManager;
	Renderer &renderer = game.renderer;

	// The message box element is preserved between shows but hotkeys must be unregistered.
	uiManager.clearInputActionListeners(GameWorldConversationTopicsModalUI::ContextName, inputManager);
	uiManager.setContextEnabled(state.conversationListModalContextInstID, false);

	const GameState &gameState = game.gameState;
	const Player &player = game.player;

	const bool isPaused = !game.shouldSimulateScene;
	if (!isPaused)
	{
		state.dialogueStartPlayerEffectsState = player.effectsState;
	}

	const ConversationMessageBoxInitInfo conversationMessageBoxInitInfo = GetConversationMessageBoxInitInfo(messageBoxType, gameState, player);

	const UiElementInstanceID messageBoxElementInstID = uiManager.getElementByName("GameWorldConversationTopicsModalMessageBox");
	uiManager.setMessageBoxTitleText(messageBoxElementInstID, conversationMessageBoxInitInfo.titleText.c_str());

	uiManager.clearMessageBoxButtons(messageBoxElementInstID);
	uiManager.setMessageBoxButtonCount(messageBoxElementInstID, conversationMessageBoxInitInfo.buttonCount);
	for (int i = 0; i < conversationMessageBoxInitInfo.buttonCount; i++)
	{
		uiManager.setMessageBoxButtonText(messageBoxElementInstID, i, conversationMessageBoxInitInfo.buttonTexts[i].c_str());
		uiManager.setMessageBoxButtonCallback(messageBoxElementInstID, i, conversationMessageBoxInitInfo.buttonCallbacks[i]);
	}

	uiManager.addInputActionListener(InputActionName::Back, GameWorldConversationTopicsModalUI::onCloseInputAction, GameWorldConversationTopicsModalUI::ContextName, inputManager);

	GameWorldConversationTopicsModalUI::setShopkeeperPlayerGoldVisible(false);

	const char *inputActionMapName = conversationMessageBoxInitInfo.inputActionMapName.c_str();
	GameWorldConversationTopicsModalUI::setMessageBoxInputActionMapActive(inputActionMapName);

	if (!String::isNullOrEmpty(inputActionMapName))
	{
		GameWorldConversationTopicsModalUI::addMessageBoxInputActionListeners(inputActionMapName);
	}

	uiManager.setContextEnabled(state.conversationTopicsModalContextInstID, true);

	if (!isPaused)
	{
		GameWorldUI::onPauseChanged(true);
	}
}

void GameWorldConversationTopicsModalUI::setShopkeeperPlayerGoldVisible(bool visible)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	Renderer &renderer = game.renderer;

	UiElementInstanceID textBoxElementInstID = uiManager.getElementByName(ElementName_PlayerGoldTextBox);
	if (textBoxElementInstID < 0)
	{
		UiElementInitInfo textBoxElementInitInfo;
		textBoxElementInitInfo.name = ElementName_PlayerGoldTextBox;
		textBoxElementInitInfo.position = Int2(ArenaRenderUtils::SCREEN_CENTER.x, 160);
		textBoxElementInitInfo.pivotType = UiPivotType::Middle;
		textBoxElementInitInfo.drawOrder = 1;

		UiTextBoxInitInfo textBoxInitInfo;
		textBoxInitInfo.worstCaseText = TextRenderUtils::makeWorstCaseText(15);
		textBoxInitInfo.fontName = ArenaFontName::A;
		textBoxInitInfo.defaultColor = Color(28, 89, 125);
		textBoxInitInfo.alignment = TextAlignment::MiddleCenter;
		textBoxElementInstID = uiManager.createTextBox(textBoxElementInitInfo, textBoxInitInfo, state.shopkeeperBgModalContextInstID, renderer);
	}

	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
	const Player &player = game.player;
	const std::string text = String::format("%s%d", exeData.services.playerGoldRemaining.c_str(), player.gold);
	uiManager.setTextBoxText(textBoxElementInstID, text.c_str());
	uiManager.setElementActive(textBoxElementInstID, visible);
}

void GameWorldConversationTopicsModalUI::setMessageBoxInputActionMapActive(const char *mapName)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	InputManager &inputManager = game.inputManager;

	constexpr const char *npcMapNames[] =
	{
		InputActionMapName::EquipmentStore,
		InputActionMapName::EquipmentStoreBuy,
		InputActionMapName::MagesGuild,
		InputActionMapName::MagesGuildBuy,
		InputActionMapName::MagesGuildSteal,
		InputActionMapName::NpcGeneral,
		InputActionMapName::NpcRumors,
		InputActionMapName::Tavern,
		InputActionMapName::TavernRumors,
		InputActionMapName::Temple
	};

	for (const char *npcMapName : npcMapNames)
	{
		const bool shouldSetActive = !String::isNullOrEmpty(mapName) && StringView::equals(npcMapName, mapName);
		inputManager.setInputActionMapActive(npcMapName, shouldSetActive);
	}
}

void GameWorldConversationTopicsModalUI::addMessageBoxInputActionListeners(const char *mapName)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	InputManager &inputManager = game.inputManager;
	UiManager &uiManager = game.uiManager;

	const char *contextName = GameWorldConversationTopicsModalUI::ContextName;

	const GameState &gameState = game.gameState;
	const Player &player = game.player;
	const CharacterClassDefinition &charClassDef = CharacterClassLibrary::getInstance().getDefinition(player.charClassDefID);

	if (StringView::equals(mapName, InputActionMapName::EquipmentStore))
	{
		uiManager.addInputActionListener(InputActionName::EquipmentStoreBuy, GameWorldConversationTopicsModalUI::onEquipmentStoreBuyInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::EquipmentStoreSell, GameWorldConversationTopicsModalUI::onEquipmentStoreSellInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::EquipmentStoreRepair, GameWorldConversationTopicsModalUI::onEquipmentStoreRepairInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::EquipmentStoreSteal, GameWorldConversationTopicsModalUI::onEquipmentStoreStealInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::EquipmentStoreExit, GameWorldConversationTopicsModalUI::onEquipmentStoreExitInputAction, contextName, inputManager);
	}
	else if (StringView::equals(mapName, InputActionMapName::EquipmentStoreBuy))
	{
		uiManager.addInputActionListener(InputActionName::EquipmentStoreBuyWeapon, GameWorldConversationTopicsModalUI::onEquipmentStoreBuyWeaponInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::EquipmentStoreBuyArmor, GameWorldConversationTopicsModalUI::onEquipmentStoreBuyArmorInputAction, contextName, inputManager);
	}
	else if (StringView::equals(mapName, InputActionMapName::MagesGuild))
	{
		uiManager.addInputActionListener(InputActionName::MagesGuildBuy, GameWorldConversationTopicsModalUI::onMagesGuildBuyInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::MagesGuildDetectMagic, GameWorldConversationTopicsModalUI::onMagesGuildDetectMagicInputAction, contextName, inputManager);

		if (charClassDef.castsMagic)
		{
			uiManager.addInputActionListener(InputActionName::MagesGuildSpellmaker, GameWorldConversationTopicsModalUI::onMagesGuildSpellmakerInputAction, contextName, inputManager);
		}

		uiManager.addInputActionListener(InputActionName::MagesGuildSteal, GameWorldConversationTopicsModalUI::onMagesGuildStealInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::MagesGuildExit, GameWorldConversationTopicsModalUI::onMagesGuildExitInputAction, contextName, inputManager);
	}
	else if (StringView::equals(mapName, InputActionMapName::MagesGuildBuy))
	{
		uiManager.addInputActionListener(InputActionName::MagesGuildBuyPotions, GameWorldConversationTopicsModalUI::onMagesGuildBuyPotionsInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::MagesGuildBuyMagicItems, GameWorldConversationTopicsModalUI::onMagesGuildBuyMagicItemsInputAction, contextName, inputManager);

		if (charClassDef.castsMagic)
		{
			uiManager.addInputActionListener(InputActionName::MagesGuildBuySpells, GameWorldConversationTopicsModalUI::onMagesGuildBuySpellsInputAction, contextName, inputManager);
		}
	}
	else if (StringView::equals(mapName, InputActionMapName::MagesGuildSteal))
	{
		uiManager.addInputActionListener(InputActionName::MagesGuildStealPotions, GameWorldConversationTopicsModalUI::onMagesGuildStealPotionsInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::MagesGuildStealMagicItems, GameWorldConversationTopicsModalUI::onMagesGuildStealMagicItemsInputAction, contextName, inputManager);
	}
	else if (StringView::equals(mapName, InputActionMapName::NpcGeneral))
	{
		uiManager.addInputActionListener(InputActionName::NpcWhoAreYou, GameWorldConversationTopicsModalUI::onNpcWhoAreYouInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::NpcWhereIs, GameWorldConversationTopicsModalUI::onNpcWhereIsInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::NpcRumors, GameWorldConversationTopicsModalUI::onNpcRumorsInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::NpcExit, GameWorldConversationTopicsModalUI::onNpcExitInputAction, contextName, inputManager);
	}
	else if (StringView::equals(mapName, InputActionMapName::NpcRumors))
	{
		uiManager.addInputActionListener(InputActionName::NpcRumorsGeneral, GameWorldConversationTopicsModalUI::onNpcRumorsGeneralInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::NpcRumorsWork, GameWorldConversationTopicsModalUI::onNpcRumorsWorkInputAction, contextName, inputManager);
	}
	else if (StringView::equals(mapName, InputActionMapName::Tavern))
	{
		uiManager.addInputActionListener(InputActionName::TavernBuyDrinks, GameWorldConversationTopicsModalUI::onTavernBuyDrinksInputAction, contextName, inputManager);

		if (!gameState.canUseTavernRentedRoomForCamping())
		{
			uiManager.addInputActionListener(InputActionName::TavernGetRoom, GameWorldConversationTopicsModalUI::onTavernGetRoomInputAction, contextName, inputManager);
			uiManager.addInputActionListener(InputActionName::TavernSneakIntoRoom, GameWorldConversationTopicsModalUI::onTavernSneakIntoRoomInputAction, contextName, inputManager);
		}

		uiManager.addInputActionListener(InputActionName::TavernRumors, GameWorldConversationTopicsModalUI::onTavernRumorsInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::TavernExit, GameWorldConversationTopicsModalUI::onTavernExitInputAction, contextName, inputManager);
	}
	else if (StringView::equals(mapName, InputActionMapName::TavernRumors))
	{
		uiManager.addInputActionListener(InputActionName::TavernRumorsGeneral, GameWorldConversationTopicsModalUI::onTavernRumorsGeneralInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::TavernRumorsWork, GameWorldConversationTopicsModalUI::onTavernRumorsWorkInputAction, contextName, inputManager);
	}
	else if (StringView::equals(mapName, InputActionMapName::Temple))
	{
		uiManager.addInputActionListener(InputActionName::TempleBless, GameWorldConversationTopicsModalUI::onTempleBlessInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::TempleCure, GameWorldConversationTopicsModalUI::onTempleCureInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::TempleHeal, GameWorldConversationTopicsModalUI::onTempleHealInputAction, contextName, inputManager);
		uiManager.addInputActionListener(InputActionName::TempleExit, GameWorldConversationTopicsModalUI::onTempleExitInputAction, contextName, inputManager);
	}
}

GameWorldModalClosedCallback GameWorldConversationTopicsModalUI::makeReturnToMessageBoxCallback(ConversationMessageBoxType messageBoxType)
{
	return [messageBoxType]()
	{
		GameWorldUiState &state = GameWorldUI::state;
		Game &game = *state.game;
		UiManager &uiManager = game.uiManager;
		uiManager.disableTopMostContext();
		GameWorldConversationTopicsModalUI::show(messageBoxType);
	};
}

UiButtonCallback GameWorldConversationTopicsModalUI::makeDirectionsEntryCallback(const DialogueDirectionsEntry &entry)
{
	return [entry](MouseButtonType)
	{
		GameWorldUiState &state = GameWorldUI::state;
		Game &game = *state.game;
		UiManager &uiManager = game.uiManager;
		uiManager.disableTopMostContext();

		GameState &gameState = game.gameState;
		const double ceilingScale = gameState.getActiveCeilingScale();
		const Player &player = game.player;
		const WorldInt3 playerWorldVoxel = VoxelUtils::pointToVoxel(player.getEyePosition(), ceilingScale);
		const MapType mapType = gameState.getActiveMapType();
		DialogueManager &dialogueManager = game.dialogueManager;
		const VoxelChunkManager &voxelChunkManager = game.sceneManager.voxelChunkManager;
		const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();

		const GameWorldModalClosedCallback modalClosedCallback = GameWorldConversationTopicsModalUI::makeReturnToMessageBoxCallback(ConversationMessageBoxType::Citizen);

		if (entry.showsDetailList)
		{
			if (mapType == MapType::Wilderness)
			{
				GameWorldTextModalUI::show(exeData.services.citizenRumorsModalWorkAskInTown.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, modalClosedCallback);
			}
			else
			{
				state.dialogueWhereIsDetailEntries = GetDirectionsDetailEntries(entry.menuType, voxelChunkManager);
				GameWorldConversationListModalUI::show(ConversationListBoxType::CitizenWhereIs);
			}
		}
		else
		{
			std::string text;
			if ((mapType == MapType::Wilderness) && entry.isCityOnly())
			{
				text = exeData.dialogue.directionIsCityOnly;
			}
			else
			{
				const std::vector<DialogueDirectionsDetailEntry> detailEntries = GetDirectionsDetailEntries(entry.menuType, voxelChunkManager);
				const DialogueDirectionsDetailEntry *nearestDetailEntry = nullptr;
				const int nearestDetailEntryIndex = GetNearestDirectionsDetailEntryIndex(detailEntries, playerWorldVoxel, voxelChunkManager);
				if (nearestDetailEntryIndex >= 0)
				{
					nearestDetailEntry = &detailEntries[nearestDetailEntryIndex];
				}

				bool isEntryValidForAutomap;
				text = GetSubstitutedTextForDirectionsEntry(nearestDetailEntry, playerWorldVoxel, dialogueManager, &isEntryValidForAutomap);

				if (isEntryValidForAutomap)
				{
					DebugAssert(nearestDetailEntry != nullptr);
					gameState.addAutomapDirectionsDetailEntry(nearestDetailEntry->buildingName, nearestDetailEntry->entranceWorldVoxel);
				}
			}

			GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, modalClosedCallback);
		}
	};
}

UiButtonCallback GameWorldConversationTopicsModalUI::makeDirectionsDetailEntryCallback(const DialogueDirectionsDetailEntry &detailEntry)
{
	return [detailEntry](MouseButtonType)
	{
		GameWorldUiState &state = GameWorldUI::state;
		Game &game = *state.game;
		UiManager &uiManager = game.uiManager;
		uiManager.disableTopMostContext();

		GameState &gameState = game.gameState;
		const double ceilingScale = gameState.getActiveCeilingScale();
		const Player &player = game.player;
		const WorldInt3 playerWorldVoxel = VoxelUtils::pointToVoxel(player.getEyePosition(), ceilingScale);
		DialogueManager &dialogueManager = game.dialogueManager;
		const VoxelChunkManager &voxelChunkManager = game.sceneManager.voxelChunkManager;

		const Span<const DialogueDirectionsDetailEntry> detailEntries(&detailEntry, 1);
		const DialogueDirectionsDetailEntry *nearestDetailEntry = nullptr;
		const int nearestDetailEntryIndex = GetNearestDirectionsDetailEntryIndex(detailEntries, playerWorldVoxel, voxelChunkManager);
		if (nearestDetailEntryIndex >= 0)
		{
			nearestDetailEntry = &detailEntry;
		}

		bool isEntryValidForAutomap;
		const std::string text = GetSubstitutedTextForDirectionsEntry(nearestDetailEntry, playerWorldVoxel, dialogueManager, &isEntryValidForAutomap);
		const GameWorldModalClosedCallback modalClosedCallback = GameWorldConversationTopicsModalUI::makeReturnToMessageBoxCallback(ConversationMessageBoxType::Citizen);
		GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, modalClosedCallback);

		if (isEntryValidForAutomap)
		{
			DebugAssert(nearestDetailEntry != nullptr);
			gameState.addAutomapDirectionsDetailEntry(nearestDetailEntry->buildingName, nearestDetailEntry->entranceWorldVoxel);
		}
	};
}

UiButtonCallback GameWorldConversationTopicsModalUI::makeShopkeeperItemPurchaseCallback(ItemDefinitionID itemDefID, int itemGoldPrice, ConversationMessageBoxType returnMessageBoxType)
{
	return [itemDefID, itemGoldPrice, returnMessageBoxType](MouseButtonType)
	{
		GameWorldUiState &state = GameWorldUI::state;
		Game &game = *state.game;
		UiManager &uiManager = game.uiManager;
		uiManager.disableTopMostContext();

		const GameWorldModalClosedCallback modalClosedCallback = GameWorldConversationTopicsModalUI::makeReturnToMessageBoxCallback(returnMessageBoxType);

		const ItemLibrary &itemLibrary = ItemLibrary::getInstance();
		const ItemDefinition &selectedItemDef = itemLibrary.getDefinition(itemDefID);
		const std::string selectedItemDisplayName = selectedItemDef.getDisplayNameWithoutQty();

		Player &player = game.player;
		ItemInventory &playerInventory = player.inventory;
		const bool canPlayerAffordPurchase = player.gold >= itemGoldPrice;
		if (canPlayerAffordPurchase)
		{
			playerInventory.insert(itemDefID);
			player.gold -= itemGoldPrice;

			const std::string text = String::format("Bought %s for %d gold.", selectedItemDisplayName.c_str(), itemGoldPrice);
			GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, GameWorldUiView::StatusModalTextAlignment, modalClosedCallback);
		}
		else
		{
			const std::string text = String::format("%s is too expensive.", selectedItemDisplayName.c_str());
			GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, GameWorldUiView::StatusModalTextAlignment, modalClosedCallback);
		}
	};
}

UiButtonCallback GameWorldConversationTopicsModalUI::makeShopkeeperItemSellCallback(int playerInventorySlotIndex)
{
	return [playerInventorySlotIndex](MouseButtonType)
	{
		GameWorldUiState &state = GameWorldUI::state;
		Game &game = *state.game;
		UiManager &uiManager = game.uiManager;
		uiManager.disableTopMostContext();

		const GameWorldModalClosedCallback modalClosedCallback = GameWorldConversationTopicsModalUI::makeReturnToMessageBoxCallback(ConversationMessageBoxType::Equipment);

		Player &player = game.player;
		ItemInventory &playerInventory = player.inventory;
		ItemInstance &selectedItemInst = playerInventory.getSlot(playerInventorySlotIndex);
		const bool isSelectedItemEquipped = selectedItemInst.isEquipped;

		const ItemLibrary &itemLibrary = ItemLibrary::getInstance();
		const ItemDefinition &selectedItemDef = itemLibrary.getDefinition(selectedItemInst.defID);
		const std::string selectedItemDisplayName = selectedItemDef.getDisplayNameWithoutQty();
		const int selectedItemGoldValue = selectedItemDef.getGoldValue();
		const int selectedItemGoldValueForSelling = (3 * selectedItemGoldValue) / 4; // 75%

		player.gold += selectedItemGoldValueForSelling;
		selectedItemInst.clear();
		playerInventory.compact();

		if (isSelectedItemEquipped)
		{
			if (selectedItemDef.type == ItemType::Weapon)
			{
				// Reset weapon animation.
				player.setWeaponAnimationFromItem(player.getEquippedWeaponItemDefID());
			}
		}

		const std::string text = String::format("Sold %s for %d gold.", selectedItemDisplayName.c_str(), selectedItemGoldValueForSelling);
		GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, GameWorldUiView::StatusModalTextAlignment, modalClosedCallback);
	};
}

UiButtonCallback GameWorldConversationTopicsModalUI::makeShopkeeperItemRepairCallback(int playerInventorySlotIndex)
{
	return [playerInventorySlotIndex](MouseButtonType)
	{
		GameWorldUiState &state = GameWorldUI::state;
		Game &game = *state.game;
		UiManager &uiManager = game.uiManager;
		uiManager.disableTopMostContext();

		const std::string text = "Repairing not implemented.";
		const GameWorldModalClosedCallback modalClosedCallback = GameWorldConversationTopicsModalUI::makeReturnToMessageBoxCallback(ConversationMessageBoxType::Equipment);
		GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, GameWorldUiView::StatusModalTextAlignment, modalClosedCallback);
	};
}

UiButtonCallback GameWorldConversationTopicsModalUI::makeMagesGuildSpellPurchaseCallback(const std::string &spellName)
{
	return [spellName](MouseButtonType)
	{
		GameWorldUiState &state = GameWorldUI::state;
		Game &game = *state.game;
		UiManager &uiManager = game.uiManager;
		uiManager.disableTopMostContext();

		const std::string text = "Spells not implemented.";
		const GameWorldModalClosedCallback modalClosedCallback = GameWorldConversationTopicsModalUI::makeReturnToMessageBoxCallback(ConversationMessageBoxType::MagesGuild);
		GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, GameWorldUiView::StatusModalTextAlignment, modalClosedCallback);
	};
}

UiButtonCallback GameWorldConversationTopicsModalUI::makeTavernDrinkPurchaseCallback(const std::string &drinkName, int drinkGoldPrice)
{
	return [drinkName, drinkGoldPrice](MouseButtonType)
	{
		GameWorldUiState &state = GameWorldUI::state;
		Game &game = *state.game;
		UiManager &uiManager = game.uiManager;
		uiManager.disableTopMostContext();

		const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
		const GameWorldModalClosedCallback returnToTavernMessageBoxCallback = GameWorldConversationTopicsModalUI::makeReturnToMessageBoxCallback(ConversationMessageBoxType::Tavern);

		Player &player = game.player;

		std::string text;
		GameWorldModalClosedCallback modalClosedCallback;
		if (player.gold >= drinkGoldPrice)
		{
			player.gold -= drinkGoldPrice;

			std::string consumeDrinkText = String::replace(exeData.services.tavernConsumeDrink, "%s", drinkName);
			text = String::distributeNewlines(consumeDrinkText, 60);

			modalClosedCallback = [&game, returnToTavernMessageBoxCallback]()
			{
				Player &player = game.player;
				player.effectsState.applyDrink();

				returnToTavernMessageBoxCallback();
			};
		}
		else
		{
			text = String::format("%s is too expensive.", drinkName.c_str());
			modalClosedCallback = returnToTavernMessageBoxCallback;
		}

		GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, modalClosedCallback);
	};
}

UiButtonCallback GameWorldConversationTopicsModalUI::makeTavernRoomPurchaseCallback(int roomType, int goldPrice)
{
	return [roomType, goldPrice](MouseButtonType)
	{
		GameWorldUiState &state = GameWorldUI::state;
		Game &game = *state.game;
		GameState &gameState = game.gameState;
		UiManager &uiManager = game.uiManager;
		uiManager.disableTopMostContext();

		const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
		const std::string &roomTypeName = exeData.services.tavernRoomTypes[roomType];

		const GameWorldModalClosedCallback modalClosedCallback = GameWorldConversationTopicsModalUI::makeReturnToMessageBoxCallback(ConversationMessageBoxType::Tavern);

		Player &player = game.player;

		std::string text;
		if (player.gold >= goldPrice)
		{
			player.gold -= goldPrice;

			const int rentedRoomHours = 24;
			gameState.setTavernRentedRoom(roomType, rentedRoomHours);

			text = String::format(exeData.services.tavernRoomRented.c_str(), roomTypeName.c_str());
		}
		else
		{
			text = String::format("%s is too expensive.", roomTypeName.c_str());
		}

		GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, GameWorldUiView::StatusModalTextAlignment, modalClosedCallback);
	};
}

UiButtonCallback GameWorldConversationTopicsModalUI::makeTempleCurePurchaseCallback()
{
	return [](MouseButtonType)
	{
		GameWorldUiState &state = GameWorldUI::state;
		Game &game = *state.game;
		UiManager &uiManager = game.uiManager;
		uiManager.disableTopMostContext();

		Player &player = game.player;
		player.effectsState.cureDisease();

		const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
		const std::string text = String::format(exeData.services.templeReceiveCuring.c_str(), player.firstName.c_str());
		const GameWorldModalClosedCallback modalClosedCallback = GameWorldConversationTopicsModalUI::makeReturnToMessageBoxCallback(ConversationMessageBoxType::Temple);
		GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, GameWorldUiView::StatusModalTextAlignment, modalClosedCallback);
	};
}

void GameWorldConversationTopicsModalUI::onPlayerStealItemSuccess(const ItemLibraryPredicate &stealableItemsPredicate, ConversationMessageBoxType mainMessageBoxType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;

	const ItemLibrary &itemLibrary = ItemLibrary::getInstance();
	const std::vector<ItemDefinitionID> stealableItemDefIDs = itemLibrary.getDefinitionIDsIf(stealableItemsPredicate);

	Random &random = game.random;
	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();

	const int stolenItemDefIdIndex = random.next(static_cast<int>(stealableItemDefIDs.size()));
	const ItemDefinitionID stolenItemDefID = stealableItemDefIDs[stolenItemDefIdIndex];
	const ItemDefinition &stolenItemDef = itemLibrary.getDefinition(stolenItemDefID);
	const std::string itemName = stolenItemDef.getDisplayNameWithoutQty();
	const std::string text = String::replace(exeData.services.equipmentStealSuccess, "%s", itemName.c_str());

	Player &player = game.player;
	player.inventory.insert(stolenItemDefID);

	GameWorldModalClosedCallback callback = [mainMessageBoxType, &uiManager]()
	{
		uiManager.disableTopMostContext();
		GameWorldConversationTopicsModalUI::show(mainMessageBoxType);
	};

	GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, GameWorldUiView::StatusModalTextAlignment, callback);
}

void GameWorldConversationTopicsModalUI::onPlayerStealItemFailure()
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;

	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
	const std::string &text = exeData.services.tavernSneakIntoRoomUnsuccessful;
	GameWorldModalClosedCallback callback = [&game, &uiManager]()
	{
		uiManager.disableTopMostContext();
		GameWorldConversationTopicsModalUI::onCloseButtonSelected(MouseButtonType::Left);

		GameState &gameState = game.gameState;
		gameState.queueCityGuardEncounter(game, false);
	};

	GameWorldTextModalUI::show(text.c_str(), ArenaFontName::A, GameWorldUiView::StatusModalTextAlignment, callback);
}

void GameWorldConversationTopicsModalUI::onCloseButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	DialogueManager &dialogueManager = game.dialogueManager;
	state.dialogueWhereIsDetailEntries.clear();

	// Have to check here since the real-time effects check doesn't handle coming out of UI.
	const Player &player = game.player;
	const bool isBecomingDrunk = player.effectsState.isDrunk() && !state.dialogueStartPlayerEffectsState.isDrunk();
	if (isBecomingDrunk)
	{
		const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
		const Span<const std::string> effectNames = exeData.status.effectNames;
		const std::string drunkText = GameWorldUiModel::getEffectTextBoxMessage(effectNames[5], exeData);
		GameWorldUI::setEffectText(drunkText.c_str());
	}

	state.dialogueStartPlayerEffectsState.clear();

	uiManager.setContextEnabled(state.conversationTopicsModalContextInstID, false);
	uiManager.setContextEnabled(state.conversationListModalContextInstID, false);
	uiManager.setContextEnabled(state.shopkeeperBgModalContextInstID, false);
	dialogueManager.endDialogue();
	GameWorldConversationTopicsModalUI::setMessageBoxInputActionMapActive(nullptr);
	GameWorldUI::onPauseChanged(false);
}

void GameWorldConversationTopicsModalUI::onNpcWhoAreYouButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	DialogueManager &dialogueManager = game.dialogueManager;
	uiManager.disableTopMostContext();

	const EntityInstance &entityInst = dialogueManager.getEntityInstance();
	EntityChunkManager &entityChunkManager = game.sceneManager.entityChunkManager;
	EntityDialogueState &dialogueState = entityChunkManager.dialogueStates.get(entityInst.dialogueStateID);
	const bool prevHasBeenIntroduced = dialogueState.hasBeenIntroduced;
	if (!prevHasBeenIntroduced)
	{
		dialogueState.hasBeenIntroduced = true;
	}

	const int hasBeenIntroducedEntryOffset = prevHasBeenIntroduced ? 15 : 0;
	const ArenaNpcPersonalityType personalityType = dialogueManager.getEntityPersonalityType();
	const int entryIndex = 100 + hasBeenIntroducedEntryOffset + static_cast<int>(personalityType);
	const std::string &entryValue = dialogueManager.getRandomTemplateDatEntryValue(entryIndex);
	const std::string text = dialogueManager.getSubstitutedText(entryValue.c_str());

	GameWorldModalClosedCallback callback = [&uiManager]()
	{
		uiManager.disableTopMostContext();
		GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::Citizen);
	};

	GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, callback);
}

void GameWorldConversationTopicsModalUI::onNpcWhereIsButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const GameState &gameState = game.gameState;
	const MapType mapType = gameState.getActiveMapType();
	if (mapType == MapType::Interior)
	{
		if (gameState.isActiveMapNested())
		{
			const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
			const MapType exteriorMapType = gameState.getExteriorMapType();

			std::string text;
			if (exteriorMapType == MapType::City)
			{
				text = exeData.services.citizenRumorsModalWorkAskOutside;
			}
			else
			{
				text = exeData.services.citizenRumorsModalWorkAskInTown;
			}

			GameWorldModalClosedCallback callback = [&uiManager]()
			{
				uiManager.disableTopMostContext();
				GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::Citizen);
			};

			GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, callback);
		}
		else
		{
			// Only in test interiors.
			DebugLogWarning("No exterior map type available for Where is...");
			GameWorldConversationTopicsModalUI::onCloseButtonSelected(MouseButtonType::Right);
		}
	}
	else
	{
		GameWorldConversationListModalUI::show(ConversationListBoxType::CitizenWhereIs);
	}
}

void GameWorldConversationTopicsModalUI::onNpcRumorsButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::CitizenRumors);
}

void GameWorldConversationTopicsModalUI::onNpcRumorsGeneralButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	DialogueManager &dialogueManager = game.dialogueManager;
	constexpr int uninterestingRumorEntryKey = 159;
	constexpr int randomRumorEntryKey = 185;

	Random &random = game.random;
	int entryKey = uninterestingRumorEntryKey;
	if (random.nextBool())
	{
		entryKey = randomRumorEntryKey;
	}

	const std::string &entryValue = dialogueManager.getRandomTemplateDatEntryValue(entryKey);
	const std::string text = dialogueManager.getSubstitutedText(entryValue.c_str());

	GameWorldModalClosedCallback callback = [&uiManager]()
	{
		uiManager.disableTopMostContext();
		GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::Citizen);
	};

	GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, callback);
}

void GameWorldConversationTopicsModalUI::onNpcRumorsWorkButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const GameState &gameState = game.gameState;
	DialogueManager &dialogueManager = game.dialogueManager;

	std::string dialogueStr;
	if (gameState.getActiveMapType() == MapType::Wilderness || (gameState.isActiveMapNested() && gameState.getExteriorMapType() == MapType::Wilderness))
	{
		const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
		dialogueStr = exeData.services.citizenRumorsModalWorkAskInTown;
	}
	else
	{
		constexpr int noWorkEntryKey = 160;

		// @todo actual work rumors, requires quest support
		const int entryKey = noWorkEntryKey;

		const std::string &entryValue = dialogueManager.getRandomTemplateDatEntryValue(entryKey);
		dialogueStr = entryValue + " (quests not implemented)";
	}

	const std::string text = dialogueManager.getSubstitutedText(dialogueStr.c_str());

	GameWorldModalClosedCallback callback = [&uiManager]()
	{
		uiManager.disableTopMostContext();
		GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::Citizen);
	};

	GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, callback);
}

void GameWorldConversationTopicsModalUI::onEquipmentBuyButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::EquipmentBuyItem);
}

void GameWorldConversationTopicsModalUI::onEquipmentSellButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	GameWorldConversationListModalUI::show(ConversationListBoxType::EquipmentSell);
}

void GameWorldConversationTopicsModalUI::onEquipmentRepairButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	GameWorldConversationListModalUI::show(ConversationListBoxType::EquipmentRepair);
}

void GameWorldConversationTopicsModalUI::onEquipmentStealButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	ArenaRandom &arenaRandom = game.arenaRandom;
	const int serviceQuality = GameWorldUI::getCurrentServiceQuality(arenaRandom);

	const Player &player = game.player;
	const CharacterClassDefinition &charClassDef = CharacterClassLibrary::getInstance().getDefinition(player.charClassDefID);
	const bool isStealSuccessful = ArenaPlayerUtils::attemptThieving(serviceQuality, charClassDef.thievingDivisor, player.level, player.primaryAttributes, arenaRandom);
	if (isStealSuccessful)
	{
		ItemLibraryPredicate stealableItemsPredicate = [](const ItemDefinition &itemDef)
		{
			if (itemDef.type == ItemType::Armor)
			{
				return true;
			}
			else if (itemDef.type == ItemType::Weapon)
			{
				return true;
			}
			else if (itemDef.type == ItemType::Shield)
			{
				return true;
			}
			else
			{
				return false;
			}
		};

		GameWorldConversationTopicsModalUI::onPlayerStealItemSuccess(stealableItemsPredicate, ConversationMessageBoxType::Equipment);
	}
	else
	{
		GameWorldConversationTopicsModalUI::onPlayerStealItemFailure();
	}
}

void GameWorldConversationTopicsModalUI::onEquipmentBuyWeaponsButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	GameWorldConversationListModalUI::show(ConversationListBoxType::EquipmentWeapons);
}

void GameWorldConversationTopicsModalUI::onEquipmentBuyArmorButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	GameWorldConversationListModalUI::show(ConversationListBoxType::EquipmentArmor);
}

void GameWorldConversationTopicsModalUI::onMagesGuildBuyButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::MagesGuildBuyItem);
}

void GameWorldConversationTopicsModalUI::onMagesGuildDetectMagicButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const std::string text = "Detect Magic not implemented.";

	GameWorldModalClosedCallback callback = [&uiManager]()
	{
		uiManager.disableTopMostContext();
		GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::MagesGuild);
	};

	GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, callback);
}

void GameWorldConversationTopicsModalUI::onMagesGuildSpellmakerButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const std::string text = "Spellmaker not implemented.";

	GameWorldModalClosedCallback callback = [&uiManager]()
	{
		uiManager.disableTopMostContext();
		GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::MagesGuild);
	};

	GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, callback);
}

void GameWorldConversationTopicsModalUI::onMagesGuildStealButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::MagesGuildSteal);
}

void GameWorldConversationTopicsModalUI::onMagesGuildBuyPotionsButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	GameWorldConversationListModalUI::show(ConversationListBoxType::MagesGuildPotions);
}

void GameWorldConversationTopicsModalUI::onMagesGuildBuyMagicItemsButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	GameWorldConversationListModalUI::show(ConversationListBoxType::MagesGuildMagicItems);
}

void GameWorldConversationTopicsModalUI::onMagesGuildBuySpellsButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	GameWorldConversationListModalUI::show(ConversationListBoxType::MagesGuildSpells);
}

void GameWorldConversationTopicsModalUI::onMagesGuildStealPotionsButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	ArenaRandom &arenaRandom = game.arenaRandom;
	const int serviceQuality = GameWorldUI::getCurrentServiceQuality(arenaRandom);

	const Player &player = game.player;
	const CharacterClassDefinition &charClassDef = CharacterClassLibrary::getInstance().getDefinition(player.charClassDefID);
	const bool isStealSuccessful = ArenaPlayerUtils::attemptThieving(serviceQuality, charClassDef.thievingDivisor, player.level, player.primaryAttributes, arenaRandom);
	if (isStealSuccessful)
	{
		ItemLibraryPredicate stealableItemsPredicate = [](const ItemDefinition &itemDef)
		{
			return itemDef.type == ItemType::Consumable;
		};

		GameWorldConversationTopicsModalUI::onPlayerStealItemSuccess(stealableItemsPredicate, ConversationMessageBoxType::MagesGuild);
	}
	else
	{
		GameWorldConversationTopicsModalUI::onPlayerStealItemFailure();
	}
}

void GameWorldConversationTopicsModalUI::onMagesGuildStealMagicItemsButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	ArenaRandom &arenaRandom = game.arenaRandom;
	const int serviceQuality = GameWorldUI::getCurrentServiceQuality(arenaRandom);

	const Player &player = game.player;
	const CharacterClassDefinition &charClassDef = CharacterClassLibrary::getInstance().getDefinition(player.charClassDefID);
	const bool isStealSuccessful = ArenaPlayerUtils::attemptThieving(serviceQuality, charClassDef.thievingDivisor, player.level, player.primaryAttributes, arenaRandom);
	if (isStealSuccessful)
	{
		ItemLibraryPredicate stealableItemsPredicate = [](const ItemDefinition &itemDef)
		{
			return (itemDef.type == ItemType::Accessory) || (itemDef.type == ItemType::Trinket);
		};

		GameWorldConversationTopicsModalUI::onPlayerStealItemSuccess(stealableItemsPredicate, ConversationMessageBoxType::MagesGuild);
	}
	else
	{
		GameWorldConversationTopicsModalUI::onPlayerStealItemFailure();
	}
}

void GameWorldConversationTopicsModalUI::onTavernBuyDrinksButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	GameWorldConversationListModalUI::show(ConversationListBoxType::TavernDrinks);
}

void GameWorldConversationTopicsModalUI::onTavernGetARoomButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	GameWorldConversationListModalUI::show(ConversationListBoxType::TavernRooms);
}

void GameWorldConversationTopicsModalUI::onTavernSneakIntoARoomButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	GameState &gameState = game.gameState;
	Random &random = game.random;
	ArenaRandom &arenaRandom = game.arenaRandom;
	const int serviceQuality = GameWorldUI::getCurrentServiceQuality(arenaRandom);

	const Player &player = game.player;
	const CharacterClassDefinition &charClassDef = CharacterClassLibrary::getInstance().getDefinition(player.charClassDefID);
	const bool isSneakingSuccessful = ArenaPlayerUtils::attemptThieving(serviceQuality, charClassDef.thievingDivisor, player.level, player.primaryAttributes, arenaRandom);

	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();

	std::string text;
	std::string fontName;
	GameWorldModalClosedCallback callback;
	if (isSneakingSuccessful)
	{
		Span<const std::string> roomTypeNames = exeData.services.tavernRoomTypes;
		const int roomType = random.next(roomTypeNames.getCount());
		const int rentedRoomHours = 24;
		gameState.setTavernRentedRoom(roomType, rentedRoomHours);

		const std::string &roomName = roomTypeNames[roomType];
		text = String::format(exeData.services.tavernSneakIntoRoomSuccessful.c_str(), roomName.c_str());
		text = String::distributeNewlines(text, 60);

		fontName = GameWorldUiView::StatusModalFontName;
		callback = [&uiManager]()
		{
			uiManager.disableTopMostContext();
			GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::Tavern);
		};
	}
	else
	{
		text = exeData.services.tavernSneakIntoRoomUnsuccessful;
		fontName = ArenaFontName::A;
		callback = [&game, &uiManager, &gameState]()
		{
			uiManager.disableTopMostContext();
			GameWorldConversationTopicsModalUI::onCloseButtonSelected(MouseButtonType::Left);
			gameState.queueCityGuardEncounter(game, false);
		};
	}

	GameWorldTextModalUI::show(text.c_str(), fontName, TextAlignment::TopLeft, callback);
}

void GameWorldConversationTopicsModalUI::onTavernRumorsButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();
	GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::TavernRumors);
}

void GameWorldConversationTopicsModalUI::onTavernRumorsGeneralButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	DialogueManager &dialogueManager = game.dialogueManager;
	constexpr int uninterestingRumorEntryKey = 159;
	constexpr int randomRumorEntryKey = 185;

	Random &random = game.random;
	int entryKey = uninterestingRumorEntryKey;
	if (random.nextBool())
	{
		entryKey = randomRumorEntryKey;
	}

	const std::string &entryValue = dialogueManager.getRandomTemplateDatEntryValue(entryKey);
	const std::string text = dialogueManager.getSubstitutedText(entryValue.c_str());

	GameWorldModalClosedCallback callback = [&uiManager]()
	{
		uiManager.disableTopMostContext();
		GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::Tavern);
	};

	GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, callback);
}

void GameWorldConversationTopicsModalUI::onTavernRumorsWorkButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	DialogueManager &dialogueManager = game.dialogueManager;
	constexpr int bartenderNoWorkEntryKey = 196;

	// @todo actual work rumors, requires quest support
	const int entryKey = bartenderNoWorkEntryKey;

	const std::string &entryValue = dialogueManager.getRandomTemplateDatEntryValue(entryKey);
	const std::string entryValueAndTBD = entryValue + " (quests not implemented)";
	const std::string text = dialogueManager.getSubstitutedText(entryValueAndTBD.c_str());

	GameWorldModalClosedCallback callback = [&uiManager]()
	{
		uiManager.disableTopMostContext();
		GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::Tavern);
	};

	GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, callback);
}

void GameWorldConversationTopicsModalUI::onTempleBlessButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
	const std::string text = exeData.services.templeReceiveBlessing;

	GameWorldModalClosedCallback callback = [&uiManager]()
	{
		uiManager.disableTopMostContext();
		GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::Temple);
	};

	GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, callback);
}

void GameWorldConversationTopicsModalUI::onTempleCureButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const Player &player = game.player;
	if (player.effectsState.isDiseased())
	{
		GameWorldConversationListModalUI::show(ConversationListBoxType::TempleCuring);
	}
	else
	{
		const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
		const std::string text = String::format(exeData.services.templePlayerIsNotDiseased.c_str(), player.firstName.c_str());

		GameWorldModalClosedCallback callback = [&uiManager]()
		{
			uiManager.disableTopMostContext();
			GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::Temple);
		};

		GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, callback);
	}
}

void GameWorldConversationTopicsModalUI::onTempleHealButtonSelected(MouseButtonType mouseButtonType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	uiManager.disableTopMostContext();

	const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();

	Player &player = game.player;
	if (player.currentHealth == player.maxHealth)
	{
		const std::string text = String::format(exeData.services.templePlayerIsFullHealth.c_str(), player.firstName.c_str());

		GameWorldModalClosedCallback callback = [&uiManager]()
		{
			uiManager.disableTopMostContext();
			GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::Temple);
		};

		GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, callback);
	}
	else
	{
		player.currentHealth = player.maxHealth;

		const std::string text = String::format(exeData.services.templeReceiveHealing.c_str(), player.firstName.c_str());

		GameWorldModalClosedCallback callback = [&uiManager]()
		{
			uiManager.disableTopMostContext();
			GameWorldConversationTopicsModalUI::show(ConversationMessageBoxType::Temple);
		};

		GameWorldTextModalUI::show(text.c_str(), GameWorldUiView::StatusModalFontName, TextAlignment::TopLeft, callback);
	}
}

void GameWorldConversationTopicsModalUI::onEquipmentStoreBuyInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onEquipmentBuyButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onEquipmentStoreSellInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onEquipmentSellButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onEquipmentStoreRepairInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onEquipmentRepairButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onEquipmentStoreStealInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onEquipmentStealButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onEquipmentStoreExitInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onCloseButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onEquipmentStoreBuyWeaponInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onEquipmentBuyWeaponsButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onEquipmentStoreBuyArmorInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onEquipmentBuyArmorButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onMagesGuildBuyInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onMagesGuildBuyButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onMagesGuildDetectMagicInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onMagesGuildDetectMagicButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onMagesGuildSpellmakerInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onMagesGuildSpellmakerButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onMagesGuildStealInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onMagesGuildStealButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onMagesGuildExitInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onCloseButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onMagesGuildBuyPotionsInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onMagesGuildBuyPotionsButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onMagesGuildBuyMagicItemsInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onMagesGuildBuyMagicItemsButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onMagesGuildBuySpellsInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onMagesGuildBuySpellsButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onMagesGuildStealPotionsInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onMagesGuildStealPotionsButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onMagesGuildStealMagicItemsInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onMagesGuildStealMagicItemsButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onCloseInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onCloseButtonSelected(MouseButtonType::Right);
	}
}

void GameWorldConversationTopicsModalUI::onNpcWhoAreYouInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onNpcWhoAreYouButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onNpcWhereIsInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onNpcWhereIsButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onNpcRumorsInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onNpcRumorsButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onNpcExitInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onCloseButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onNpcRumorsGeneralInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onNpcRumorsGeneralButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onNpcRumorsWorkInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onNpcRumorsWorkButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onTavernBuyDrinksInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onTavernBuyDrinksButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onTavernGetRoomInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onTavernGetARoomButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onTavernSneakIntoRoomInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onTavernSneakIntoARoomButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onTavernRumorsInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onTavernRumorsButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onTavernExitInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onCloseButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onTavernRumorsGeneralInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onTavernRumorsGeneralButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onTavernRumorsWorkInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onTavernRumorsWorkButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onTempleBlessInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onTempleBlessButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onTempleCureInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onTempleCureButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onTempleHealInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onTempleHealButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationTopicsModalUI::onTempleExitInputAction(const InputActionCallbackValues &values)
{
	if (values.performed)
	{
		GameWorldConversationTopicsModalUI::onCloseButtonSelected(MouseButtonType::Left);
	}
}

void GameWorldConversationListModalUI::show(ConversationListBoxType listBoxType)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	InputManager &inputManager = game.inputManager;
	UiManager &uiManager = game.uiManager;
	DialogueManager &dialogueManager = game.dialogueManager;
	TextureManager &textureManager = game.textureManager;
	Renderer &renderer = game.renderer;

	uiManager.clearContextElements(state.conversationListModalContextInstID, inputManager, renderer);
	uiManager.setContextEnabled(state.conversationTopicsModalContextInstID, false);

	const GameState &gameState = game.gameState;
	const MapType mapType = gameState.getActiveMapType();
	const Player &player = game.player;
	const BinaryAssetLibrary &binaryAssetLibrary = BinaryAssetLibrary::getInstance();
	const ArenaTypes::Spellsg &standardSpells = binaryAssetLibrary.getStandardSpells();
	const ExeData &exeData = binaryAssetLibrary.getExeData();
	const ItemLibrary &itemLibrary = ItemLibrary::getInstance();
	const VoxelChunkManager &voxelChunkManager = game.sceneManager.voxelChunkManager;

	constexpr int sceneViewCenterY = ArenaRenderUtils::SCENE_VIEW_HEIGHT / 2;
	constexpr int barterViewCenterY = 122 / 2;

	int listBoxImageY = barterViewCenterY;
	UiPivotType listBoxImagePivotType = UiPivotType::Middle;
	std::string listBoxTextureName;
	Int2 listBoxPositionOffset;
	std::string listBoxFontName;
	int listBoxTextureWidth = 0;
	int listBoxTextureHeight = 0;
	std::vector<int> listBoxColumnPixelXOffsets = { 0 };
	Int2 listBoxButtonUpPositionOffset;
	Int2 listBoxButtonDownPositionOffset;
	std::vector<std::vector<std::string>> listBoxItemTextColumns;
	std::vector<UiListBoxItemCallback> listBoxItemCallbacks;
	bool shouldShowPlayerGold = true;

	switch (listBoxType)
	{
	case ConversationListBoxType::CitizenWhereIs:
	{
		listBoxImageY = 0;
		listBoxImagePivotType = UiPivotType::Top;
		listBoxTextureName = ArenaTextureName::PopUp11;
		listBoxPositionOffset = Int2(28, 20);
		listBoxFontName = ArenaFontName::Arena;
		listBoxTextureWidth = 185;
		listBoxTextureHeight = 81;
		listBoxButtonUpPositionOffset = Int2(9, 7);
		listBoxButtonDownPositionOffset = Int2(9, 102);
		shouldShowPlayerGold = false;

		const double ceilingScale = gameState.getActiveCeilingScale();
		const WorldInt3 playerWorldVoxel = VoxelUtils::pointToVoxel(player.getEyePosition(), ceilingScale);

		if (state.dialogueWhereIsDetailEntries.empty())
		{
			std::vector<DialogueDirectionsEntry> directionsEntries;
			if (mapType == MapType::City)
			{
				directionsEntries = dialogueManager.cityDirectionsEntries;
			}
			else if (mapType == MapType::Wilderness)
			{
				directionsEntries = dialogueManager.wildernessDirectionsEntries;
			}

			for (int i = 0; i < static_cast<int>(directionsEntries.size()); i++)
			{
				const DialogueDirectionsEntry &directionsEntry = directionsEntries[i];
				listBoxItemTextColumns.emplace_back(std::vector<std::string> { directionsEntry.displayString });
				listBoxItemCallbacks.emplace_back(GameWorldConversationTopicsModalUI::makeDirectionsEntryCallback(directionsEntry));
			}
		}
		else
		{
			for (const DialogueDirectionsDetailEntry &detailEntry : state.dialogueWhereIsDetailEntries)
			{
				listBoxItemTextColumns.emplace_back(std::vector<std::string> { detailEntry.buildingName });
				listBoxItemCallbacks.emplace_back(GameWorldConversationTopicsModalUI::makeDirectionsDetailEntryCallback(detailEntry));
			}

			state.dialogueWhereIsDetailEntries.clear();
		}

		break;
	}
	case ConversationListBoxType::EquipmentWeapons:
	{
		listBoxTextureName = ArenaTextureName::PopUp3;
		listBoxPositionOffset = Int2(30, 28);
		listBoxFontName = ArenaFontName::Teeny;
		listBoxTextureWidth = 275;
		listBoxTextureHeight = 72;
		listBoxColumnPixelXOffsets = { 0, 170, 197, 218, 253 };
		listBoxButtonUpPositionOffset = Int2(9, 9);
		listBoxButtonDownPositionOffset = Int2(9, 104);

		const std::vector<ItemDefinitionID> sourceItemDefIDs = itemLibrary.getDefinitionIDsIf(
			[](const ItemDefinition &itemDef)
		{
			return itemDef.type == ItemType::Weapon;
		});

		for (const ItemDefinitionID sourceItemDefID : sourceItemDefIDs)
		{
			const ItemDefinition &sourceItemDef = itemLibrary.getDefinition(sourceItemDefID);
			const WeaponItemDefinition &sourceWeaponDef = sourceItemDef.weapon;
			const std::string weaponDisplayName = sourceItemDef.getDisplayNameWithoutQty();
			const int weaponHandedness = sourceWeaponDef.handCount;
			const double weaponWeightKgs = sourceItemDef.getWeight();
			const int weaponPrice = sourceItemDef.getGoldValue();

			const std::string weaponHandednessString = String::format("%-8d", weaponHandedness);
			const std::string weaponWeightString = String::format("%-.1f", weaponWeightKgs);
			const std::string weaponPriceString = String::format("%10d", weaponPrice);
			const std::string weaponPriceUnitString = "gp";
			std::vector<std::string> weaponTextColumns = { weaponDisplayName, weaponHandednessString, weaponWeightString, weaponPriceString, weaponPriceUnitString };
			listBoxItemTextColumns.emplace_back(std::move(weaponTextColumns));

			listBoxItemCallbacks.emplace_back(GameWorldConversationTopicsModalUI::makeShopkeeperItemPurchaseCallback(sourceItemDefID, weaponPrice, ConversationMessageBoxType::Equipment));
		}

		break;
	}
	case ConversationListBoxType::EquipmentArmor:
	{
		listBoxTextureName = ArenaTextureName::PopUp4;
		listBoxPositionOffset = Int2(30, 28);
		listBoxFontName = ArenaFontName::Teeny;
		listBoxTextureWidth = 275;
		listBoxTextureHeight = 72;
		listBoxColumnPixelXOffsets = { 0, 154, 203, 218, 253 };
		listBoxButtonUpPositionOffset = Int2(9, 9);
		listBoxButtonDownPositionOffset = Int2(9, 104);

		const std::vector<ItemDefinitionID> sourceItemDefIDs = itemLibrary.getDefinitionIDsIf(
			[](const ItemDefinition &itemDef)
		{
			return (itemDef.type == ItemType::Armor) || (itemDef.type == ItemType::Shield);
		});

		for (const ItemDefinitionID sourceItemDefID : sourceItemDefIDs)
		{
			const ItemDefinition &sourceItemDef = itemLibrary.getDefinition(sourceItemDefID);
			const ArmorItemDefinition &sourceArmorDef = sourceItemDef.armor;
			const std::string armorDisplayName = sourceItemDef.getDisplayNameWithoutQty();
			const double armorWeightKgs = sourceItemDef.getWeight();
			const int armorPrice = sourceItemDef.getGoldValue();

			DebugAssertIndex(exeData.equipment.bodyPartNames, sourceArmorDef.typeID);
			const std::string armorProtectedBodyPartString = exeData.equipment.bodyPartNames[sourceArmorDef.typeID];
			const std::string armorWeightString = String::format("%-.1f", armorWeightKgs);
			const std::string armorPriceString = String::format("%10d", armorPrice);
			const std::string armorPriceUnitString = "gp";
			std::vector<std::string> armorTextColumns = { armorDisplayName, armorProtectedBodyPartString, armorWeightString, armorPriceString, armorPriceUnitString };
			listBoxItemTextColumns.emplace_back(std::move(armorTextColumns));

			listBoxItemCallbacks.emplace_back(GameWorldConversationTopicsModalUI::makeShopkeeperItemPurchaseCallback(sourceItemDefID, armorPrice, ConversationMessageBoxType::Equipment));
		}

		break;
	}
	case ConversationListBoxType::EquipmentSell:
	{
		listBoxTextureName = ArenaTextureName::ContainerInventory;
		listBoxPositionOffset = Int2(29, 24);
		listBoxFontName = ArenaFontName::Teeny;
		listBoxTextureWidth = 155;
		listBoxTextureHeight = 56;
		listBoxButtonUpPositionOffset = Int2(9, 9);
		listBoxButtonDownPositionOffset = Int2(9, 82);

		std::vector<int> playerInventorySlotIndices;
		for (int i = 0; i < player.inventory.getTotalSlotCount(); i++)
		{
			const ItemInstance &itemInst = player.inventory.getSlot(i);
			if (itemInst.isValid())
			{
				playerInventorySlotIndices.emplace_back(i);
			}
		}

		for (const int inventorySlotIndex : playerInventorySlotIndices)
		{
			const ItemInstance &sourceItemInst = player.inventory.getSlot(inventorySlotIndex);
			const ItemDefinition &sourceItemDef = itemLibrary.getDefinition(sourceItemInst.defID);
			listBoxItemTextColumns.emplace_back(std::vector<std::string> { sourceItemDef.getDisplayNameWithoutQty() });
			listBoxItemCallbacks.emplace_back(GameWorldConversationTopicsModalUI::makeShopkeeperItemSellCallback(inventorySlotIndex));
		}

		break;
	}
	case ConversationListBoxType::EquipmentRepair:
	{
		listBoxTextureName = ArenaTextureName::ContainerInventory;
		listBoxPositionOffset = Int2(29, 24);
		listBoxFontName = ArenaFontName::Teeny;
		listBoxTextureWidth = 155;
		listBoxTextureHeight = 56;
		listBoxButtonUpPositionOffset = Int2(9, 9);
		listBoxButtonDownPositionOffset = Int2(9, 82);

		std::vector<int> playerInventorySlotIndices;
		for (int i = 0; i < player.inventory.getTotalSlotCount(); i++)
		{
			const ItemInstance &itemInst = player.inventory.getSlot(i);
			if (itemInst.isValid())
			{
				const ItemDefinition &itemDef = itemLibrary.getDefinition(itemInst.defID);
				const bool isValidItemForRepair = ItemTypeFlags(itemDef.type).any(ItemType::Weapon | ItemType::Armor | ItemType::Shield);
				if (isValidItemForRepair)
				{
					playerInventorySlotIndices.emplace_back(i);
				}
			}
		}

		for (const int inventorySlotIndex : playerInventorySlotIndices)
		{
			const ItemInstance &sourceItemInst = player.inventory.getSlot(inventorySlotIndex);
			const ItemDefinition &sourceItemDef = itemLibrary.getDefinition(sourceItemInst.defID);
			listBoxItemTextColumns.emplace_back(std::vector<std::string> { sourceItemDef.getDisplayNameWithoutQty() });
			listBoxItemCallbacks.emplace_back(GameWorldConversationTopicsModalUI::makeShopkeeperItemRepairCallback(inventorySlotIndex));
		}

		break;
	}
	case ConversationListBoxType::MagesGuildPotions:
	{
		listBoxTextureName = ArenaTextureName::ContainerInventory;
		listBoxPositionOffset = Int2(29, 24);
		listBoxFontName = ArenaFontName::Teeny;
		listBoxTextureWidth = 150;
		listBoxTextureHeight = 56;
		listBoxColumnPixelXOffsets = { 0, 123 };
		listBoxButtonUpPositionOffset = Int2(9, 9);
		listBoxButtonDownPositionOffset = Int2(9, 82);

		const std::vector<ItemDefinitionID> sourceItemDefIDs = itemLibrary.getDefinitionIDsIf(
			[](const ItemDefinition &itemDef)
		{
			return itemDef.type == ItemType::Consumable;
		});

		for (const ItemDefinitionID sourceItemDefID : sourceItemDefIDs)
		{
			const ItemDefinition &sourceItemDef = itemLibrary.getDefinition(sourceItemDefID);
			const std::string consumableDisplayName = String::format("%.28s", sourceItemDef.getDisplayNameWithoutQty().c_str());
			const int consumableGoldPrice = sourceItemDef.getGoldValue();
			const std::string consumableGoldPriceString = String::format("%d gp", consumableGoldPrice);
			listBoxItemTextColumns.emplace_back(std::vector<std::string> { consumableDisplayName, consumableGoldPriceString });
			listBoxItemCallbacks.emplace_back(GameWorldConversationTopicsModalUI::makeShopkeeperItemPurchaseCallback(sourceItemDefID, consumableGoldPrice, ConversationMessageBoxType::MagesGuild));
		}

		break;
	}
	case ConversationListBoxType::MagesGuildMagicItems:
	{
		listBoxTextureName = ArenaTextureName::PopUp7;
		listBoxPositionOffset = Int2(30, 28);
		listBoxFontName = ArenaFontName::Teeny;
		listBoxTextureWidth = 270;
		listBoxTextureHeight = 72;
		listBoxColumnPixelXOffsets = { 0, 180 };
		listBoxButtonUpPositionOffset = Int2(9, 9);
		listBoxButtonDownPositionOffset = Int2(9, 104);

		const std::vector<ItemDefinitionID> sourceItemDefIDs = itemLibrary.getDefinitionIDsIf(
			[](const ItemDefinition &itemDef)
		{
			return (itemDef.type == ItemType::Accessory) || (itemDef.type == ItemType::Trinket);
		});

		for (const ItemDefinitionID sourceItemDefID : sourceItemDefIDs)
		{
			const ItemDefinition &sourceItemDef = itemLibrary.getDefinition(sourceItemDefID);
			const std::string sourceItemDisplayName = String::format("%.30s", sourceItemDef.getDisplayNameWithoutQty().c_str());
			const int sourceItemGoldPrice = sourceItemDef.getGoldValue();

			const std::string sourceItemGoldPriceString = String::format("%d gp", sourceItemGoldPrice);
			listBoxItemTextColumns.emplace_back(std::vector<std::string> { sourceItemDisplayName, sourceItemGoldPriceString });
			listBoxItemCallbacks.emplace_back(GameWorldConversationTopicsModalUI::makeShopkeeperItemPurchaseCallback(sourceItemDefID, sourceItemGoldPrice, ConversationMessageBoxType::MagesGuild));
		}

		break;
	}
	case ConversationListBoxType::MagesGuildSpells:
	{
		listBoxTextureName = ArenaTextureName::ContainerInventory;
		listBoxPositionOffset = Int2(29, 24);
		listBoxFontName = ArenaFontName::Teeny;
		listBoxTextureWidth = 150;
		listBoxTextureHeight = 56;
		listBoxButtonUpPositionOffset = Int2(9, 9);
		listBoxButtonDownPositionOffset = Int2(9, 82);

		std::vector<std::string> spellNames;
		for (const ArenaTypes::SpellData &spellData : standardSpells)
		{
			std::string spellName(spellData.name.data());
			if (!spellName.empty())
			{
				spellNames.emplace_back(std::move(spellName));
			}
		}

		for (int i = 0; i < static_cast<int>(spellNames.size()); i++)
		{
			const std::string &spellName = spellNames[i];
			listBoxItemTextColumns.emplace_back(std::vector<std::string> { spellName });
			listBoxItemCallbacks.emplace_back(GameWorldConversationTopicsModalUI::makeMagesGuildSpellPurchaseCallback(spellName));
		}

		break;
	}
	case ConversationListBoxType::TavernDrinks:
	{
		listBoxTextureName = ArenaTextureName::PopUp5;
		listBoxPositionOffset = Int2(29, 24);
		listBoxFontName = ArenaFontName::Arena;
		listBoxTextureWidth = 155;
		listBoxTextureHeight = 54;
		listBoxColumnPixelXOffsets = { 0, 120 };
		listBoxButtonUpPositionOffset = Int2(9, 9);
		listBoxButtonDownPositionOffset = Int2(9, 82);

		Span<const std::string> drinkNames = exeData.services.tavernDrinks;
		Span<const uint8_t> drinkGoldPrices = exeData.services.tavernDrinkGoldPrices;

		const LocationDefinition &locationDef = gameState.getLocationDefinition();
		const LocationCityDefinition &locationCityDef = locationDef.city;
		ArenaRandom tempRandom(locationCityDef.citySeed); // @todo use interior seed from the entrance XY

		constexpr int maxAvailableDrinkCount = 10;
		std::vector<int> availableDrinkIndices(drinkNames.getCount());
		std::iota(availableDrinkIndices.begin(), availableDrinkIndices.end(), 0);
		RandomUtils::shuffle<int>(availableDrinkIndices, tempRandom);
		availableDrinkIndices.resize(maxAvailableDrinkCount);

		for (int i = 0; i < static_cast<int>(availableDrinkIndices.size()); i++)
		{
			const int drinkIndex = availableDrinkIndices[i];
			const std::string &drinkName = drinkNames[drinkIndex];
			const int drinkGoldPrice = drinkGoldPrices[drinkIndex];
			const std::string drinkNameTruncated = String::format("%.22s", drinkName.c_str());
			const std::string drinkGoldPriceString = String::format("%d gp", drinkGoldPrice);
			listBoxItemTextColumns.emplace_back(std::vector<std::string> { drinkNameTruncated, drinkGoldPriceString });
			listBoxItemCallbacks.emplace_back(GameWorldConversationTopicsModalUI::makeTavernDrinkPurchaseCallback(drinkName, drinkGoldPrice));
		}

		break;
	}
	case ConversationListBoxType::TavernRooms:
	{
		listBoxTextureName = ArenaTextureName::ContainerInventory;
		listBoxPositionOffset = Int2(29, 36);
		listBoxFontName = ArenaFontName::A;
		listBoxTextureWidth = 170;
		listBoxTextureHeight = 44;
		listBoxColumnPixelXOffsets = { 0, 112 };
		listBoxButtonUpPositionOffset = Int2(9, 9);
		listBoxButtonDownPositionOffset = Int2(9, 82);

		Span<const std::string> roomTypeNames = exeData.services.tavernRoomTypes;
		constexpr int roomGoldPricesPerDay[] = { 10, 20, 35, 50, 75 }; // @todo get from ExeData

		for (int i = 0; i < roomTypeNames.getCount(); i++)
		{
			const int roomType = i;
			const std::string roomTypeName = String::format("%.13s", roomTypeNames[i].c_str());
			const int baseRoomGoldPrice = roomGoldPricesPerDay[i];
			const int roomRentDayCount = 1;
			const int calculatedRoomGoldPrice = baseRoomGoldPrice * roomRentDayCount;
			const std::string roomGoldPriceString = String::format("%d gp", calculatedRoomGoldPrice);
			listBoxItemTextColumns.emplace_back(std::vector<std::string> { roomTypeName, roomGoldPriceString });
			listBoxItemCallbacks.emplace_back(GameWorldConversationTopicsModalUI::makeTavernRoomPurchaseCallback(roomType, calculatedRoomGoldPrice));
		}

		break;
	}
	case ConversationListBoxType::TempleCuring:
	{
		listBoxTextureName = ArenaTextureName::ContainerInventory;
		listBoxPositionOffset = Int2(29, 24);
		listBoxFontName = ArenaFontName::Arena;
		listBoxTextureWidth = 155;
		listBoxTextureHeight = 65;
		listBoxButtonUpPositionOffset = Int2(9, 9);
		listBoxButtonDownPositionOffset = Int2(9, 82);

		if (player.effectsState.isDiseased())
		{
			listBoxItemTextColumns.emplace_back(std::vector<std::string> { exeData.status.effectNames[0] });
			listBoxItemCallbacks.emplace_back(GameWorldConversationTopicsModalUI::makeTempleCurePurchaseCallback());
		}

		break;
	}
	default:
		DebugNotImplemented();
		break;
	}

	const TextureAsset listBoxTextureAsset(listBoxTextureName);
	const TextureAsset listBoxPaletteAsset = GameWorldUiView::getPaletteTextureAsset();
	const UiTextureID listBoxTextureID = uiManager.getOrAddTexture(listBoxTextureAsset, listBoxPaletteAsset, textureManager, renderer);

	UiElementInitInfo listBoxImageElementInitInfo;
	listBoxImageElementInitInfo.name = "GameWorldConversationModalListBoxImage";
	listBoxImageElementInitInfo.position = Int2(ArenaRenderUtils::SCREEN_CENTER.x, listBoxImageY);
	listBoxImageElementInitInfo.pivotType = listBoxImagePivotType;
	const UiElementInstanceID listBoxImageElementInstID = uiManager.createImage(listBoxImageElementInitInfo, listBoxTextureID, state.conversationListModalContextInstID, renderer);
	const Rect listBoxImageGlobalRect = uiManager.getTransformGlobalRect(listBoxImageElementInstID);

	UiElementInitInfo listBoxElementInitInfo;
	listBoxElementInitInfo.name = ElementName_ConversationListModalListBox;
	listBoxElementInitInfo.position = listBoxImageGlobalRect.getTopLeft() + listBoxPositionOffset;
	listBoxElementInitInfo.pivotType = UiPivotType::TopLeft;
	listBoxElementInitInfo.drawOrder = 1;

	UiListBoxInitInfo listBoxInitInfo;
	listBoxInitInfo.textureWidth = listBoxTextureWidth;
	listBoxInitInfo.textureHeight = listBoxTextureHeight;
	listBoxInitInfo.columnPixelXOffsets = listBoxColumnPixelXOffsets;
	listBoxInitInfo.itemPixelSpacing = 0;
	listBoxInitInfo.fontName = listBoxFontName;
	listBoxInitInfo.defaultTextColor = Color(190, 113, 0);
	listBoxInitInfo.highlightedTextColor = Color(251, 239, 77);
	const UiElementInstanceID listBoxElementInstID = uiManager.createListBox(listBoxElementInitInfo, listBoxInitInfo, state.conversationListModalContextInstID, renderer);

	for (int i = 0; i < static_cast<int>(listBoxItemTextColumns.size()); i++)
	{
		UiListBoxItem listBoxItem;
		listBoxItem.textColumns = listBoxItemTextColumns[i];
		listBoxItem.callback = listBoxItemCallbacks[i];
		uiManager.insertBackListBoxItem(listBoxElementInstID, std::move(listBoxItem));
	}

	UiButtonCallback listBoxUpButtonCallback = [&uiManager, listBoxElementInstID](MouseButtonType)
	{
		uiManager.scrollListBoxUp(listBoxElementInstID);
	};

	UiButtonCallback listBoxDownButtonCallback = [&uiManager, listBoxElementInstID](MouseButtonType)
	{
		uiManager.scrollListBoxDown(listBoxElementInstID);
	};

	UiElementInitInfo listBoxUpButtonElementInitInfo;
	listBoxUpButtonElementInitInfo.name = "GameWorldConversationModalListBoxUpButton";
	listBoxUpButtonElementInitInfo.position = listBoxImageGlobalRect.getTopLeft() + listBoxButtonUpPositionOffset;
	listBoxUpButtonElementInitInfo.sizeType = UiTransformSizeType::Manual;
	listBoxUpButtonElementInitInfo.size = Int2(9, 9);

	UiButtonInitInfo listBoxUpButtonInitInfo;
	listBoxUpButtonInitInfo.callback = listBoxUpButtonCallback;
	uiManager.createButton(listBoxUpButtonElementInitInfo, listBoxUpButtonInitInfo, state.conversationListModalContextInstID);

	UiElementInitInfo listBoxDownButtonElementInitInfo;
	listBoxDownButtonElementInitInfo.name = "GameWorldConversationModalListBoxDownButton";
	listBoxDownButtonElementInitInfo.position = listBoxImageGlobalRect.getTopLeft() + listBoxButtonDownPositionOffset;
	listBoxDownButtonElementInitInfo.sizeType = UiTransformSizeType::Manual;
	listBoxDownButtonElementInitInfo.size = listBoxUpButtonElementInitInfo.size;

	UiButtonInitInfo listBoxDownButtonInitInfo;
	listBoxDownButtonInitInfo.callback = listBoxDownButtonCallback;
	uiManager.createButton(listBoxDownButtonElementInitInfo, listBoxDownButtonInitInfo, state.conversationListModalContextInstID);

	UiElementInitInfo backButtonElementInitInfo;
	backButtonElementInitInfo.name = "GameWorldConversationModalBackButton";
	backButtonElementInitInfo.sizeType = UiTransformSizeType::Manual;
	backButtonElementInitInfo.size = ArenaRenderUtils::SCREEN_SIZE;

	UiButtonInitInfo backButtonInitInfo;
	backButtonInitInfo.mouseButtonFlags = MouseButtonTypeFlags(MouseButtonType::Right);
	backButtonInitInfo.callback = GameWorldConversationTopicsModalUI::onCloseButtonSelected;
	uiManager.createButton(backButtonElementInitInfo, backButtonInitInfo, state.conversationListModalContextInstID);

	InputActionCallback backInputActionCallback = [](const InputActionCallbackValues &values)
	{
		if (values.performed)
		{
			GameWorldConversationTopicsModalUI::onCloseButtonSelected(MouseButtonType::Right);
		}
	};

	uiManager.addInputActionListener(InputActionName::Back, backInputActionCallback, GameWorldConversationListModalUI::ContextName, inputManager);

	MouseScrollChangedCallback mouseScrollChangedListener = [&uiManager, listBoxElementInstID](Game &game, MouseWheelScrollType type, Int2 position)
	{
		if (type == MouseWheelScrollType::Down)
		{
			uiManager.scrollListBoxDown(listBoxElementInstID);
		}
		else if (type == MouseWheelScrollType::Up)
		{
			uiManager.scrollListBoxUp(listBoxElementInstID);
		}
	};

	uiManager.addMouseScrollChangedListener(mouseScrollChangedListener, GameWorldConversationListModalUI::ContextName, inputManager);

	GameWorldConversationTopicsModalUI::setShopkeeperPlayerGoldVisible(shouldShowPlayerGold);

	uiManager.setContextEnabled(state.conversationListModalContextInstID, true);
}

void GameWorldShopkeeperBackgroundModalUI::show(const char *titleText)
{
	GameWorldUiState &state = GameWorldUI::state;
	Game &game = *state.game;
	UiManager &uiManager = game.uiManager;
	Renderer &renderer = game.renderer;

	const bool shouldUseSmallerFont = std::strlen(titleText) >= 32;
	const char *fontName = ArenaFontName::C;
	if (shouldUseSmallerFont)
	{
		fontName = ArenaFontName::Arena;
	}

	const UiElementInstanceID titleTextBoxElementInstID = uiManager.getElementByName("GameWorldShopkeeperBackgroundTitleTextBox");
	uiManager.setTextBoxText(titleTextBoxElementInstID, titleText);
	uiManager.setTextBoxFont(titleTextBoxElementInstID, fontName);
	uiManager.shrinkTextBoxToFit(titleTextBoxElementInstID, renderer);

	uiManager.setContextEnabled(state.shopkeeperBgModalContextInstID, true);
}
