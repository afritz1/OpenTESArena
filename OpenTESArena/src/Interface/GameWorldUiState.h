#pragma once

#include <functional>
#include <vector>

#include "DialogueManager.h"
#include "../Entities/EntityInstance.h"
#include "../Items/ItemLibrary.h"
#include "../Math/Rect.h"
#include "../Player/Player.h"
#include "../Rendering/RenderTextureUtils.h"
#include "../UI/UiButton.h"
#include "../UI/UiContext.h"
#include "../UI/UiElement.h"
#include "../UI/UiLibrary.h"

#include "components/utilities/Buffer.h"

class Game;
class ItemInventory;

using GameWorldModalClosedCallback = std::function<void()>;

enum class GameWorldInteractionType
{
	Default,
	Thieving
};

enum class ConversationMessageBoxType
{
	Citizen,
	CitizenRumors,
	Equipment,
	EquipmentBuyItem,
	MagesGuild,
	MagesGuildBuyItem,
	MagesGuildSteal,
	Tavern,
	TavernRumors,
	Temple
};

enum class ConversationListBoxType
{
	CitizenWhereIs,
	EquipmentWeapons,
	EquipmentArmor,
	EquipmentSell,
	EquipmentRepair,
	MagesGuildPotions,
	MagesGuildMagicItems,
	MagesGuildSpells,
	TavernDrinks,
	TavernRooms,
	TempleCuring
};

// Used with shopkeeper barter strings.
struct ConversationVendorPersonality
{
	int value1;
	int value2;

	ConversationVendorPersonality();

	void clear();
};

struct GameWorldUiInitInfo
{
	std::string textModalMessage; // For city arrival.

	void init(const std::string &textModalMessage);
};

struct GameWorldUiState
{
	GameWorldUiInitInfo initInfo;

	Game *game;
	UiContextInstanceID contextInstID;
	UiContextInstanceID textModalContextInstID;
	UiContextInstanceID lootModalContextInstID;
	UiContextInstanceID campModalContextInstID;
	UiContextInstanceID campManualHoursModalContextInstID;
	UiContextInstanceID conversationTopicsModalContextInstID;
	UiContextInstanceID conversationListModalContextInstID;
	// @todo conversation barter context
	UiContextInstanceID shopkeeperBgModalContextInstID; // Just decoration, no interaction.

	UiTextureID statusBarsTextureID; // Health + stamina + spell points.
	Buffer<UiTextureID> keyTextureIDs;
	Buffer<UiTextureID> arrowCursorTextureIDs;
	UiTextureID playerHurtTextureID;
	UiTextureID modernModeReticleTextureID;

	// Screen regions for classic interface movement in the game world, scaled to fit the current window.
	Rect nativeCursorRegions[9];

	double currentHealth;
	double maxHealth;
	double currentStamina;
	double maxStamina;
	double currentSpellPoints;
	double maxSpellPoints;

	GameWorldInteractionType interactionType;

	// Game world interface display texts have an associated time remaining. These values are not destroyed when switching away from the game world UI.
	// Camping hours text doesn't have a duration, it's only when camping is active.
	// - Trigger text: lore message from voxel trigger
	// - Action text: description of the player's current action
	// - Effect text: effect on the player (disease, drunk, silence, etc.)
	double triggerTextRemainingSeconds, actionTextRemainingSeconds, effectTextRemainingSeconds;

	double playerHurtRemainingSeconds;

	GameWorldModalClosedCallback textModalClosedCallback;
	std::function<void()> lootModalClosedCallback;

	std::string campManualHoursInputText; // Number of hours to manually rest.

	std::vector<DialogueDirectionsDetailEntry> dialogueWhereIsDetailEntries; // After asking for all inns/temples/stores in "Where Is..." menu.
	PlayerEffectsState dialogueStartPlayerEffectsState; // Cached when beginning dialogue and checked upon leaving dialogue (for drunk effect).

	GameWorldUiState();

	void init(Game &game);
	void freeTextures(Renderer &renderer);

	void updateNativeCursorRegions(int windowWidth, int windowHeight);
};

namespace GameWorldUI
{
	DECLARE_UI_CONTEXT(GameWorld);

	void onScreenToWorldInteraction(Int2 windowPoint, bool isPrimaryInteraction);
	void updateDoorKeys();
	void setCompassVisible(bool visible);
	void setInteractionType(GameWorldInteractionType type);
	void onPauseChanged(bool paused);

	void showPlayerHurt();

	int getCurrentServiceQuality(ArenaRandom &arenaRandom);
	ConversationVendorPersonality getCurrentVendorPersonality(int serviceQuality);

	bool isTriggerTextVisible();
	bool isActionTextVisible();
	bool isEffectTextVisible();
	bool isCampingHoursTextVisible();
	void setTriggerText(const char *str);
	void setActionText(const char *str);
	void setEffectText(const char *str);
	void setCampingHoursText(const char *str);
	void setTriggerTextDuration(const std::string_view text);
	void setActionTextDuration(const std::string_view text);
	void setEffectTextDuration(const std::string_view text);
	void resetTriggerTextDuration();
	void resetActionTextDuration();
	void resetEffectTextDuration();

	void onMouseButtonChanged(Game &game, MouseButtonType type, Int2 position, bool pressed);
	void onMouseButtonHeld(Game &game, MouseButtonType type, Int2 position, double dt);
	void onWindowResized(int width, int height);

	void onCharacterSheetButtonSelected(MouseButtonType mouseButtonType);
	void onWeaponToggleButtonSelected(MouseButtonType mouseButtonType);
	void onMapButtonSelected(MouseButtonType mouseButtonType);
	void onStealButtonSelected(MouseButtonType mouseButtonType);
	void onStatusButtonSelected(MouseButtonType mouseButtonType);
	void onMagicButtonSelected(MouseButtonType mouseButtonType);
	void onLogbookButtonSelected(MouseButtonType mouseButtonType);
	void onUseItemButtonSelected(MouseButtonType mouseButtonType);
	void onCampButtonSelected(MouseButtonType mouseButtonType);
	void onScrollUpButtonSelected(MouseButtonType mouseButtonType);
	void onScrollDownButtonSelected(MouseButtonType mouseButtonType);

	void onActivateInputAction(const InputActionCallbackValues &values);
	void onInspectInputAction(const InputActionCallbackValues &values);
	void onCharacterSheetInputAction(const InputActionCallbackValues &values);
	void onToggleWeaponInputAction(const InputActionCallbackValues &values);
	void onAutomapInputAction(const InputActionCallbackValues &values);
	void onWorldMapInputAction(const InputActionCallbackValues &values);
	void onStealInputAction(const InputActionCallbackValues &values);
	void onStatusInputAction(const InputActionCallbackValues &values);
	void onCastMagicInputAction(const InputActionCallbackValues &values);
	void onLogbookInputAction(const InputActionCallbackValues &values);
	void onUseItemInputAction(const InputActionCallbackValues &values);
	void onCampInputAction(const InputActionCallbackValues &values);
	void onToggleCompassInputAction(const InputActionCallbackValues &values);
	void onPlayerPositionInputAction(const InputActionCallbackValues &values);
	void onPauseMenuInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(GameWorldUI, onCharacterSheetButtonSelected),
		DECLARE_UI_FUNC(GameWorldUI, onWeaponToggleButtonSelected),
		DECLARE_UI_FUNC(GameWorldUI, onMapButtonSelected),
		DECLARE_UI_FUNC(GameWorldUI, onStealButtonSelected),
		DECLARE_UI_FUNC(GameWorldUI, onStatusButtonSelected),
		DECLARE_UI_FUNC(GameWorldUI, onMagicButtonSelected),
		DECLARE_UI_FUNC(GameWorldUI, onLogbookButtonSelected),
		DECLARE_UI_FUNC(GameWorldUI, onUseItemButtonSelected),
		DECLARE_UI_FUNC(GameWorldUI, onCampButtonSelected),
		DECLARE_UI_FUNC(GameWorldUI, onScrollUpButtonSelected),
		DECLARE_UI_FUNC(GameWorldUI, onScrollDownButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(GameWorldUI, onActivateInputAction),
		DECLARE_UI_FUNC(GameWorldUI, onInspectInputAction),
		DECLARE_UI_FUNC(GameWorldUI, onCharacterSheetInputAction),
		DECLARE_UI_FUNC(GameWorldUI, onToggleWeaponInputAction),
		DECLARE_UI_FUNC(GameWorldUI, onAutomapInputAction),
		DECLARE_UI_FUNC(GameWorldUI, onWorldMapInputAction),
		DECLARE_UI_FUNC(GameWorldUI, onStealInputAction),
		DECLARE_UI_FUNC(GameWorldUI, onStatusInputAction),
		DECLARE_UI_FUNC(GameWorldUI, onCastMagicInputAction),
		DECLARE_UI_FUNC(GameWorldUI, onLogbookInputAction),
		DECLARE_UI_FUNC(GameWorldUI, onUseItemInputAction),
		DECLARE_UI_FUNC(GameWorldUI, onCampInputAction),
		DECLARE_UI_FUNC(GameWorldUI, onToggleCompassInputAction),
		DECLARE_UI_FUNC(GameWorldUI, onPlayerPositionInputAction),
		DECLARE_UI_FUNC(GameWorldUI, onPauseMenuInputAction)
	};
}

namespace GameWorldTextModalUI
{
	DECLARE_UI_CONTEXT_MODAL(GameWorld, TextModal);

	void show(const char *str, const std::string &fontName, TextAlignment alignment, const GameWorldModalClosedCallback &callback);
	void show(const char *str, const std::string &fontName, TextAlignment alignment);

	void onBackButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(GameWorldTextModalUI, onBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(GameWorldTextModalUI, onBackInputAction)
	};
}

namespace GameWorldLootModalUI
{
	DECLARE_UI_CONTEXT_MODAL(GameWorld, LootModal);

	void show(ItemInventory &itemInventory, const GameWorldModalClosedCallback &callback);

	void onListBoxUpButtonSelected(MouseButtonType mouseButtonType);
	void onListBoxDownButtonSelected(MouseButtonType mouseButtonType);
	void onBackButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);

	void onMouseWheelScrollChanged(Game &game, MouseWheelScrollType type, Int2 position);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(GameWorldLootModalUI, onListBoxUpButtonSelected),
		DECLARE_UI_FUNC(GameWorldLootModalUI, onListBoxDownButtonSelected),
		DECLARE_UI_FUNC(GameWorldLootModalUI, onBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(GameWorldLootModalUI, onBackInputAction)
	};
}

namespace GameWorldCampModalUI
{
	DECLARE_UI_CONTEXT_MODAL(GameWorld, CampModal);

	void show();

	void onManualHoursButtonSelected(MouseButtonType mouseButtonType);
	void onUntilHealedButtonSelected(MouseButtonType mouseButtonType);
	void onBackButtonSelected(MouseButtonType mouseButtonType);

	void onManualHoursInputAction(const InputActionCallbackValues &values);
	void onUntilHealedInputAction(const InputActionCallbackValues &values);
	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(GameWorldCampModalUI, onManualHoursButtonSelected),
		DECLARE_UI_FUNC(GameWorldCampModalUI, onUntilHealedButtonSelected),
		DECLARE_UI_FUNC(GameWorldCampModalUI, onBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(GameWorldCampModalUI, onBackInputAction),
		DECLARE_UI_FUNC(GameWorldCampModalUI, onManualHoursInputAction),
		DECLARE_UI_FUNC(GameWorldCampModalUI, onUntilHealedInputAction)
	};
}

namespace GameWorldCampManualHoursModalUI
{
	DECLARE_UI_CONTEXT_MODAL(GameWorld, CampManualHoursModal);

	void show();

	void onBackButtonSelected(MouseButtonType mouseButtonType);

	void onAcceptInputAction(const InputActionCallbackValues &values);
	void onBackInputAction(const InputActionCallbackValues &values);
	void onBackspaceInputAction(const InputActionCallbackValues &values);

	void onTextInput(const std::string_view text);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(GameWorldCampManualHoursModalUI, onBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(GameWorldCampManualHoursModalUI, onAcceptInputAction),
		DECLARE_UI_FUNC(GameWorldCampManualHoursModalUI, onBackInputAction),
		DECLARE_UI_FUNC(GameWorldCampManualHoursModalUI, onBackspaceInputAction)
	};
}

namespace GameWorldConversationTopicsModalUI
{
	DECLARE_UI_CONTEXT_MODAL(GameWorld, ConversationTopicsModal);

	void show(ConversationMessageBoxType messageBoxType);
	void setShopkeeperPlayerGoldVisible(bool visible);

	// Sets only the given map active and other conversation maps inactive.
	void setMessageBoxInputActionMapActive(const char *mapName);
	void addMessageBoxInputActionListeners(const char *mapName);

	GameWorldModalClosedCallback makeReturnToMessageBoxCallback(ConversationMessageBoxType messageBoxType);
	UiButtonCallback makeDirectionsEntryCallback(const DialogueDirectionsEntry &entry);
	UiButtonCallback makeDirectionsDetailEntryCallback(const DialogueDirectionsDetailEntry &detailEntry);
	UiButtonCallback makeShopkeeperItemPurchaseCallback(ItemDefinitionID itemDefID, int itemGoldPrice, ConversationMessageBoxType returnMessageBoxType);
	UiButtonCallback makeShopkeeperItemSellCallback(int playerInventorySlotIndex);
	UiButtonCallback makeShopkeeperItemRepairCallback(int playerInventorySlotIndex);
	UiButtonCallback makeMagesGuildSpellPurchaseCallback(const std::string &spellName);
	UiButtonCallback makeTavernDrinkPurchaseCallback(const std::string &drinkName, int drinkGoldPrice);
	UiButtonCallback makeTavernRoomPurchaseCallback(int roomType, int goldPrice);
	UiButtonCallback makeTempleCurePurchaseCallback();
	void onPlayerStealItemSuccess(const ItemLibraryPredicate &stealableItemsPredicate, ConversationMessageBoxType mainMessageBoxType);
	void onPlayerStealItemFailure();

	void onCloseButtonSelected(MouseButtonType mouseButtonType);
	void onNpcWhoAreYouButtonSelected(MouseButtonType mouseButtonType);
	void onNpcWhereIsButtonSelected(MouseButtonType mouseButtonType);
	void onNpcRumorsButtonSelected(MouseButtonType mouseButtonType);
	void onNpcRumorsGeneralButtonSelected(MouseButtonType mouseButtonType);
	void onNpcRumorsWorkButtonSelected(MouseButtonType mouseButtonType);
	void onEquipmentBuyButtonSelected(MouseButtonType mouseButtonType);
	void onEquipmentSellButtonSelected(MouseButtonType mouseButtonType);
	void onEquipmentRepairButtonSelected(MouseButtonType mouseButtonType);
	void onEquipmentStealButtonSelected(MouseButtonType mouseButtonType);
	void onEquipmentBuyWeaponsButtonSelected(MouseButtonType mouseButtonType);
	void onEquipmentBuyArmorButtonSelected(MouseButtonType mouseButtonType);
	void onMagesGuildBuyButtonSelected(MouseButtonType mouseButtonType);
	void onMagesGuildDetectMagicButtonSelected(MouseButtonType mouseButtonType);
	void onMagesGuildSpellmakerButtonSelected(MouseButtonType mouseButtonType);
	void onMagesGuildStealButtonSelected(MouseButtonType mouseButtonType);
	void onMagesGuildBuyPotionsButtonSelected(MouseButtonType mouseButtonType);
	void onMagesGuildBuyMagicItemsButtonSelected(MouseButtonType mouseButtonType);
	void onMagesGuildBuySpellsButtonSelected(MouseButtonType mouseButtonType);
	void onMagesGuildStealPotionsButtonSelected(MouseButtonType mouseButtonType);
	void onMagesGuildStealMagicItemsButtonSelected(MouseButtonType mouseButtonType);
	void onTavernBuyDrinksButtonSelected(MouseButtonType mouseButtonType);
	void onTavernGetARoomButtonSelected(MouseButtonType mouseButtonType);
	void onTavernSneakIntoARoomButtonSelected(MouseButtonType mouseButtonType);
	void onTavernRumorsButtonSelected(MouseButtonType mouseButtonType);
	void onTavernRumorsGeneralButtonSelected(MouseButtonType mouseButtonType);
	void onTavernRumorsWorkButtonSelected(MouseButtonType mouseButtonType);
	void onTempleBlessButtonSelected(MouseButtonType mouseButtonType);
	void onTempleCureButtonSelected(MouseButtonType mouseButtonType);
	void onTempleHealButtonSelected(MouseButtonType mouseButtonType);

	void onCloseInputAction(const InputActionCallbackValues &values);
	void onNpcWhoAreYouInputAction(const InputActionCallbackValues &values);
	void onNpcWhereIsInputAction(const InputActionCallbackValues &values);
	void onNpcRumorsInputAction(const InputActionCallbackValues &values);
	void onNpcExitInputAction(const InputActionCallbackValues &values);
	void onNpcRumorsGeneralInputAction(const InputActionCallbackValues &values);
	void onNpcRumorsWorkInputAction(const InputActionCallbackValues &values);
	void onEquipmentStoreBuyInputAction(const InputActionCallbackValues &values);
	void onEquipmentStoreSellInputAction(const InputActionCallbackValues &values);
	void onEquipmentStoreRepairInputAction(const InputActionCallbackValues &values);
	void onEquipmentStoreStealInputAction(const InputActionCallbackValues &values);
	void onEquipmentStoreExitInputAction(const InputActionCallbackValues &values);
	void onEquipmentStoreBuyWeaponInputAction(const InputActionCallbackValues &values);
	void onEquipmentStoreBuyArmorInputAction(const InputActionCallbackValues &values);
	void onMagesGuildBuyInputAction(const InputActionCallbackValues &values);
	void onMagesGuildDetectMagicInputAction(const InputActionCallbackValues &values);
	void onMagesGuildSpellmakerInputAction(const InputActionCallbackValues &values);
	void onMagesGuildStealInputAction(const InputActionCallbackValues &values);
	void onMagesGuildExitInputAction(const InputActionCallbackValues &values);
	void onMagesGuildBuyPotionsInputAction(const InputActionCallbackValues &values);
	void onMagesGuildBuyMagicItemsInputAction(const InputActionCallbackValues &values);
	void onMagesGuildBuySpellsInputAction(const InputActionCallbackValues &values);
	void onMagesGuildStealPotionsInputAction(const InputActionCallbackValues &values);
	void onMagesGuildStealMagicItemsInputAction(const InputActionCallbackValues &values);
	void onTavernBuyDrinksInputAction(const InputActionCallbackValues &values);
	void onTavernGetRoomInputAction(const InputActionCallbackValues &values);
	void onTavernSneakIntoRoomInputAction(const InputActionCallbackValues &values);
	void onTavernRumorsInputAction(const InputActionCallbackValues &values);
	void onTavernExitInputAction(const InputActionCallbackValues &values);
	void onTavernRumorsGeneralInputAction(const InputActionCallbackValues &values);
	void onTavernRumorsWorkInputAction(const InputActionCallbackValues &values);
	void onTempleBlessInputAction(const InputActionCallbackValues &values);
	void onTempleCureInputAction(const InputActionCallbackValues &values);
	void onTempleHealInputAction(const InputActionCallbackValues &values);
	void onTempleExitInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onCloseButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onNpcWhoAreYouButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onNpcWhereIsButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onNpcRumorsButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onNpcRumorsGeneralButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onNpcRumorsWorkButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onEquipmentBuyButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onEquipmentSellButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onEquipmentRepairButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onEquipmentStealButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onEquipmentBuyWeaponsButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onEquipmentBuyArmorButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildBuyButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildDetectMagicButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildSpellmakerButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildStealButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildBuyPotionsButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildBuyMagicItemsButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildBuySpellsButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildStealPotionsButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildStealMagicItemsButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTavernBuyDrinksButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTavernGetARoomButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTavernSneakIntoARoomButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTavernRumorsButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTavernRumorsGeneralButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTavernRumorsWorkButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTempleBlessButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTempleCureButtonSelected),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTempleHealButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onNpcWhoAreYouInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onNpcWhereIsInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onNpcRumorsInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onNpcExitInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onNpcRumorsGeneralInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onNpcRumorsWorkInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onEquipmentStoreBuyInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onEquipmentStoreSellInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onEquipmentStoreRepairInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onEquipmentStoreStealInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onEquipmentStoreExitInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onEquipmentStoreBuyWeaponInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onEquipmentStoreBuyArmorInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildBuyInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildDetectMagicInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildSpellmakerInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildStealInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildExitInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildBuyPotionsInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildBuyMagicItemsInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildBuySpellsInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildStealPotionsInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onMagesGuildStealMagicItemsInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTavernBuyDrinksInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTavernGetRoomInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTavernSneakIntoRoomInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTavernRumorsInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTavernExitInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTavernRumorsGeneralInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTavernRumorsWorkInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTempleBlessInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTempleCureInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTempleHealInputAction),
		DECLARE_UI_FUNC(GameWorldConversationTopicsModalUI, onTempleExitInputAction)
	};
}

namespace GameWorldConversationListModalUI
{
	DECLARE_UI_CONTEXT_MODAL(GameWorld, ConversationListModal);

	void show(ConversationListBoxType listBoxType);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		{ "", UiButtonDefinitionCallback() }
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		{ "", UiInputListenerDefinitionCallback() }
	};
}

namespace GameWorldShopkeeperBackgroundModalUI
{
	DECLARE_UI_CONTEXT_MODAL(GameWorld, ShopkeeperBackgroundModal);

	void show(const char *titleText);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		{ "", UiButtonDefinitionCallback() }
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		{ "", UiInputListenerDefinitionCallback() }
	};
}
