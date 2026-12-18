#pragma once

#include "../Stats/CharacterClassLibrary.h"
#include "../UI/UiContext.h"
#include "../UI/UiElement.h"
#include "../UI/UiLibrary.h"

class Game;

enum class MouseButtonType;

struct CharacterClassDefinition;
struct CharacterQuestion;

struct ChooseClassQuestionsUiState
{
	static constexpr int MAX_QUESTIONS = 10;

	Game *game;
	UiContextInstanceID contextInstID;
	UiContextInstanceID initialModalContextInstID;
	UiContextInstanceID suggestedClassModalContextInstID;

	TextureBuilderID bgImageTextureBuilderID;
	PaletteID bgImagePaletteID;
	UiTextureID bgImageTextureID;

	int questionIndices[MAX_QUESTIONS]; // Randomly selected each time entering this UI.
	int questionIndexCount;
	int currentQuestion;
	int categoryAnswerCounts[3]; // # of times class categories have an answer chosen.
	CharacterClassDefinitionID suggestedCharClassDefID;

	double currentScrollAmount;

	CharacterClassCategoryID vfxClassCategoryID;
	double vfxCurrentSeconds;

	ChooseClassQuestionsUiState();

	void init(Game &game);
};

namespace ChooseClassQuestionsUI
{
	DECLARE_UI_CONTEXT(ChooseClassQuestions);

	int getMaxScrollAmount();

	void onAnswerChosen(int optionIndex);
	void onVfxFinished();
	void setQuestionsPresentationVisible(bool visible);
	void setQuestionsTextBoxContent(const CharacterQuestion &question);
	void updateBackgroundTexture();

	void onMouseButtonHeld(Game &game, MouseButtonType type, Int2 position, double dt);
	void onMouseScrollChanged(Game &game, MouseWheelScrollType type, Int2 position);

	void onScrollDownButtonSelected(MouseButtonType mouseButtonType);
	void onScrollUpButtonSelected(MouseButtonType mouseButtonType);

	void onBackInputAction(const InputActionCallbackValues &values);
	void onAInputAction(const InputActionCallbackValues &values);
	void onBInputAction(const InputActionCallbackValues &values);
	void onCInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseClassQuestionsUI, onScrollDownButtonSelected),
		DECLARE_UI_FUNC(ChooseClassQuestionsUI, onScrollUpButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseClassQuestionsUI, onBackInputAction),
		DECLARE_UI_FUNC(ChooseClassQuestionsUI, onAInputAction),
		DECLARE_UI_FUNC(ChooseClassQuestionsUI, onBInputAction),
		DECLARE_UI_FUNC(ChooseClassQuestionsUI, onCInputAction)
	};
}

namespace ChooseClassQuestionsInitialModalUI
{
	DECLARE_UI_CONTEXT_MODAL(ChooseClassQuestions, InitialModal);

	void show();

	void onBackButtonSelected(MouseButtonType mouseButtonType);
	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseClassQuestionsInitialModalUI, onBackButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseClassQuestionsInitialModalUI, onBackInputAction)
	};
}

namespace ChooseClassQuestionsSuggestedClassModalUI
{
	DECLARE_UI_CONTEXT_MODAL(ChooseClassQuestions, SuggestedClassModal);

	void show(const CharacterClassDefinition &charClassDef);

	void onYesButtonSelected(MouseButtonType mouseButtonType);
	void onNoButtonSelected(MouseButtonType mouseButtonType);
	void onBackInputAction(const InputActionCallbackValues &values);

	constexpr std::pair<const char*, UiButtonDefinitionCallback> ButtonCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseClassQuestionsSuggestedClassModalUI, onYesButtonSelected),
		DECLARE_UI_FUNC(ChooseClassQuestionsSuggestedClassModalUI, onNoButtonSelected)
	};

	constexpr std::pair<const char*, UiInputListenerDefinitionCallback> InputActionCallbacks[] =
	{
		DECLARE_UI_FUNC(ChooseClassQuestionsSuggestedClassModalUI, onBackInputAction)
	};
}
