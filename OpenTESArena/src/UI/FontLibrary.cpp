#include "ArenaFontName.h"
#include "FontLibrary.h"

#include "components/debug/Debug.h"
#include "components/utilities/String.h"

bool FontLibrary::init()
{
	for (const char *fontName : ArenaFontName::FontPtrs)
	{
		FontDefinition fontDef;
		if (!fontDef.init(fontName))
		{
			DebugLogWarningFormat("Couldn't init font definition \"%s\".", fontName);
			return false;
		}

		this->defs.emplace_back(std::move(fontDef));
	}

	return true;
}

int FontLibrary::getDefinitionCount() const
{
	return static_cast<int>(this->defs.size());
}

const FontDefinition &FontLibrary::getDefinition(FontDefinitionID id) const
{
	DebugAssertIndex(this->defs, id);
	return this->defs[id];
}

FontDefinitionID FontLibrary::getDefinitionID(const char *name) const
{
	if (String::isNullOrEmpty(name))
	{
		return -1;
	}

	const int defCount = static_cast<int>(this->defs.size());
	for (int i = 0; i < defCount; i++)
	{
		const FontDefinition &def = this->defs[i];
		if (StringView::caseInsensitiveEquals(def.name, name))
		{
			return static_cast<FontDefinitionID>(i);
		}
	}

	return -1;
}
