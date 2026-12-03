#pragma once

#include <vector>

#include "FontDefinition.h"

#include "components/utilities/Singleton.h"

using FontDefinitionID = int;

class FontLibrary : public Singleton<FontLibrary>
{
private:
	std::vector<FontDefinition> defs;
public:
	bool init();

	int getDefinitionCount() const;
	const FontDefinition &getDefinition(FontDefinitionID id) const;
	FontDefinitionID getDefinitionID(const char *name) const;
};
