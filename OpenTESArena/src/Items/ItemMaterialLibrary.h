#pragma once

#include <functional>
#include <vector>

#include "ItemDefinition.h"

#include "components/utilities/Singleton.h"

struct ExeData;

using ItemMaterialLibraryPredicate = std::function<bool(const ItemMaterialDefinition &materialDef)>;

// Stores all item materials for the game. Intended for weapons and armor.
class ItemMaterialLibrary : public Singleton<ItemMaterialLibrary>
{
private:
	std::vector<ItemMaterialDefinition> materialDefs;
public:
	void init(const ExeData &exeData);

	int getCount() const;
	const ItemMaterialDefinition &getDefinition(ItemMaterialDefinitionID id) const;
	ItemMaterialDefinitionID findDefinitionByOriginalID(ArenaPlateMaterialID materialID) const;
	std::vector<ItemMaterialDefinitionID> getDefinitionIDsIf(const ItemMaterialLibraryPredicate &predicate) const;
};
