#pragma once

#include <string>

#include "../Assets/TextureUtils.h"
#include "../Math/Rect.h"
#include "../Math/Vector2.h"
#include "../Rendering/ArenaRenderUtils.h"
#include "../UI/ArenaFontName.h"
#include "../UI/TextAlignment.h"
#include "../UI/TextRenderUtils.h"
#include "../Utilities/Color.h"

#include "components/utilities/Buffer.h"

class Game;

struct InputActionCallbackValues;

namespace LevelUpUiModel
{
	std::string getPlayerHealth(Game &game);
	std::string getPlayerStamina(Game &game);
	std::string getPlayerSpellPoints(Game &game);

	std::string getBonusPointsRemainingText(Game &game);
}

namespace LevelUpUiView
{
	constexpr Int2 UpDownButtonFirstTopLeftPosition(38, 48);
}
