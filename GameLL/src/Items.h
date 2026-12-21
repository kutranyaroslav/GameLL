#pragma once
#include <cstdint>
#include <string>

namespace Items {
    using ItemId = std::uint32_t;

    constexpr ItemId INVALID_ITEM_ID = 0;

    // A fixed underlying type also represents unknown IDs from item data.
    enum ItemCategory : std::uint32_t {
        Consumable,
        Ammo,
        Weapon,
        KeyItem,
        Note,
        AidKit,
        Throwable   // grenades: thrown from the inventory, see Weapons.cfg
    };

    inline std::string ItemCategoryToString(const ItemCategory &i_category) {
        if (i_category == ItemCategory::Consumable) {
            return "Consumable";
        } else if (i_category == ItemCategory::Ammo) {
            return "Ammo";
        } else if (i_category == ItemCategory::Weapon) {
            return "Weapon";
        } else if (i_category == ItemCategory::KeyItem) {
            return "KeyItem";
        } else if (i_category == ItemCategory::Note) {
            return "Note";
        } else if (i_category == ItemCategory::AidKit) {
            return "AidKit";
        } else if (i_category == ItemCategory::Throwable) {
            return "Throwable";
        }
        return "Unknown";
    }

    inline ItemCategory ItemCategoryFromString(const std::string &i_category) {
        if (i_category == "Consumable") {
            return ItemCategory::Consumable;
        } else if (i_category == "Ammo") {
            return ItemCategory::Ammo;
        } else if (i_category == "Weapon") {
            return ItemCategory::Weapon;
        } else if (i_category == "KeyItem") {
            return ItemCategory::KeyItem;
        } else if (i_category == "Note") {
            return ItemCategory::Note;
        } else if (i_category == "AidKit") {
            return ItemCategory::AidKit;
        } else if (i_category == "Throwable") {
            return ItemCategory::Throwable;
        }
        // Unknown names fall back to a plain item that reads no extra fields.
        return ItemCategory::Consumable;
    }

    struct ItemDef {
        ItemId m_id = INVALID_ITEM_ID;
        std::string m_stringID = ""; //.entity key 
        std::string m_name = "";
        std::string m_icon = ""; // icon which appears
        std::string m_description = "";
        std::string m_textId = "";
        unsigned int m_slotWidth = 1;
        unsigned int m_maxAmo = 0;
        unsigned int m_damage = 0;
        int m_maxStack = 0;
        ItemCategory m_category;
        bool m_keyItem = false;
        int m_useAmount = 0;
        int m_quantity = 0;
    };
}
