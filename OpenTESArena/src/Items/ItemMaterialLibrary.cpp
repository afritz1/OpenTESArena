#include "ItemMaterialLibrary.h"
#include "../Assets/ExeData.h"

#include "components/debug/Debug.h"

void ItemMaterialLibrary::init(const ExeData &exeData)
{
	const Span<const std::string> materialNames = exeData.equipment.materialNames;
	const Span<const int8_t> materialBonuses = exeData.equipment.materialBonuses;
	const Span<const uint8_t> materialChances = exeData.equipment.materialChances;
	const Span<const uint16_t> materialPriceMultipliers = exeData.equipment.materialPriceMultipliers;
	const Span<const uint8_t> materialPaletteBases = exeData.equipment.materialPaletteBases;

	for (int i = 0; i < materialNames.getCount(); i++)
	{
		const char *materialName = materialNames[i].c_str();
		const ArenaPlateMaterialID materialID = static_cast<ArenaPlateMaterialID>(i);
		const int8_t materialBonus = materialBonuses[i];
		const uint8_t materialChance = materialChances[i];
		const uint16_t materialPriceMultiplier = materialPriceMultipliers[i];
		const uint8_t materialPaletteBaseIndex = materialPaletteBases[i];

		ItemMaterialDefinition materialDef;
		materialDef.init(materialName, materialID, materialBonus, materialChance, materialPriceMultiplier, materialPaletteBaseIndex);
		this->materialDefs.emplace_back(std::move(materialDef));
	}
}

int ItemMaterialLibrary::getCount() const
{
	return static_cast<int>(this->materialDefs.size());
}

const ItemMaterialDefinition &ItemMaterialLibrary::getDefinition(ItemMaterialDefinitionID id) const
{
	DebugAssertIndex(this->materialDefs, id);
	return this->materialDefs[id];
}

ItemMaterialDefinitionID ItemMaterialLibrary::findDefinitionByOriginalID(ArenaPlateMaterialID materialID) const
{
	for (int i = 0; i < static_cast<int>(this->materialDefs.size()); i++)
	{
		if (this->materialDefs[i].materialID == materialID)
		{
			return static_cast<ItemMaterialDefinitionID>(i);
		}
	}

	return -1;
}

std::vector<ItemMaterialDefinitionID> ItemMaterialLibrary::getDefinitionIDsIf(const ItemMaterialLibraryPredicate &predicate) const
{
	std::vector<ItemMaterialDefinitionID> ids;
	for (int i = 0; i < static_cast<int>(this->materialDefs.size()); i++)
	{
		if (predicate(this->materialDefs[i]))
		{
			ids.emplace_back(static_cast<ItemMaterialDefinitionID>(i));
		}
	}

	return ids;
}
