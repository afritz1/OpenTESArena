#pragma once

#include <string>
#include <vector>

#include "../Assets/TextureAsset.h"
#include "../Assets/TextureUtils.h"
#include "../Math/Rect.h"
#include "../Math/Vector2.h"
#include "../Rendering/ArenaRenderUtils.h"
#include "../Stats/CharacterClassLibrary.h"
#include "../Stats/PrimaryAttribute.h"
#include "../UI/ArenaFontName.h"
#include "../UI/TextAlignment.h"
#include "../UI/TextRenderUtils.h"
#include "../UI/UiListBox.h"
#include "../UI/UiMessageBox.h"
#include "../Utilities/Color.h"

#include "components/utilities/Buffer.h"

class ArenaRandom;
class Game;

struct CharacterClassDefinition;
struct InputActionCallbackValues;

namespace CharacterCreationUiModel
{
	std::string getPlayerName(Game &game);
	std::string getPlayerRaceName(Game &game);
	std::string getPlayerClassName(Game &game);
	const PrimaryAttributes &getPlayerAttributes(Game &game);
	std::string getPlayerLevel(Game &game);
	std::string getPlayerExperience(Game &game);
}

namespace ChooseClassCreationUiModel
{
	std::string getTitleText(Game &game);
	std::string getGenerateButtonText(Game &game);
	std::string getSelectButtonText(Game &game);
}

namespace ChooseClassQuestionsUiModel
{
	std::string getInitialPopUpText(Game &game);
	std::string getSuggestedClassPopUpText(const CharacterClassDefinition &charClassDef);
}

namespace ChooseClassUiModel
{
	std::string getTitleText(Game &game);
	std::string getArmorTooltipText(const CharacterClassDefinition &charClassDef);
	std::string getShieldTooltipText(const CharacterClassDefinition &charClassDef);
	std::string getWeaponTooltipText(const CharacterClassDefinition &charClassDef, Game &game);
	std::string getFullTooltipText(const CharacterClassDefinition &charClassDef, Game &game);
}

namespace ChooseGenderUiModel
{
	std::string getTitleText(Game &game);
	std::string getMaleText(Game &game);
	std::string getFemaleText(Game &game);
}

namespace ChooseNameUiModel
{
	std::string getTitleText(Game &game);
	bool isCharacterAccepted(char c);
}

namespace ChooseRaceUiModel
{
	std::string getTitleText(Game &game);
	std::string getProvinceConfirmTitleText(Game &game);
	std::string getProvinceConfirmYesText(Game &game);
	std::string getProvinceConfirmNoText(Game &game);
	std::string getProvinceConfirmedFirstText(Game &game);
	std::string getProvinceConfirmedSecondText(Game &game);
	std::string getProvinceConfirmedThirdText(Game &game);
	std::string getProvinceConfirmedFourthText(Game &game);
}

namespace ChooseAttributesUiModel
{
	// Based on reversed wiki values
	constexpr int PrimaryAttributeRandomMax = 20;
	constexpr int BonusPointsRandomMax = 25;

	int rollClassic(int n, ArenaRandom &random);

	std::string getPlayerHealth(Game &game);
	std::string getPlayerStamina(Game &game);
	std::string getPlayerSpellPoints(Game &game);
	std::string getPlayerGold(Game &game);

	std::string getInitialText(Game &game);

	std::string getMessageBoxTitleText(Game &game);
	std::string getMessageBoxSaveText(Game &game);
	std::string getMessageBoxRerollText(Game &game);

	std::string getBonusPointsRemainingText(Game &game);
	std::string getAppearanceText(Game &game);
}

// ------------------------

namespace CharacterCreationUiView
{
	TextureAsset getNightSkyTextureAsset();

	UiTextureID allocNightSkyTexture(TextureManager &textureManager, Renderer &renderer);
}

namespace ChooseClassQuestionsUiView
{
	
}

namespace ChooseClassUiView
{
	constexpr int MaxTooltipLineLength = 40;
}

namespace ChooseRaceUiView
{
	
}

namespace ChooseAttributesUiView
{
	constexpr Int2 UpDownButtonFirstTopLeftPosition(38, 48);

	Int2 getBodyOffset(Game &game);
	Int2 getHeadOffset(Game &game);
	Int2 getShirtOffset(Game &game);
	Int2 getPantsOffset(Game &game);

	TextureAsset getBodyTextureAsset(Game &game);
	Buffer<TextureAsset> getHeadTextureAssets(Game &game);
	TextureAsset getShirtTextureAsset(Game &game);
	TextureAsset getPantsTextureAsset(Game &game);

	UiTextureID allocBodyTexture(Game &game);
	UiTextureID allocShirtTexture(Game &game);
	UiTextureID allocPantsTexture(Game &game);
	UiTextureID allocHeadTexture(const TextureAsset &textureAsset, TextureManager &textureManager, Renderer &renderer);
}

// ------------------------

namespace ChooseClassCreationUiController
{
	void onBackToMainMenuInputAction(const InputActionCallbackValues &values);

	void onGenerateButtonSelected(Game &game);
	void onSelectButtonSelected(Game &game);
}

namespace ChooseClassQuestionsUiController
{
	void onBackToChooseClassCreationInputAction(const InputActionCallbackValues &values);
}

namespace ChooseClassUiController
{
	void onBackToChooseClassCreationInputAction(const InputActionCallbackValues &values);
	void onItemButtonSelected(Game &game, CharacterClassDefinitionID charClassDefID);
}

namespace ChooseGenderUiController
{
	void onBackToChooseNameInputAction(const InputActionCallbackValues &values);
	void onMaleButtonSelected(Game &game);
	void onFemaleButtonSelected(Game &game);
}

namespace ChooseNameUiController
{
	void onBackToChooseClassInputAction(const InputActionCallbackValues &values);
	void onTextInput(const std::string_view text, std::string &name, bool *outDirty);
	void onBackspaceInputAction(const InputActionCallbackValues &values, std::string &name, bool *outDirty);
	void onAcceptInputAction(const InputActionCallbackValues &values, const std::string &name);
}

namespace ChooseAttributesUiController
{
	// -- Cinematic after character creation --
	void onPostCharacterCreationCinematicFinished(Game &game);
}
