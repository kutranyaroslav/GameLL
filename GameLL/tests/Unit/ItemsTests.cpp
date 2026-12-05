#include <gtest/gtest.h>

#include "ItemManager.h"

TEST(ItemCategory, RoundTripsEveryCategory) {
    for (auto category: {Items::Consumable, Items::Ammo, Items::Weapon,
                         Items::KeyItem, Items::Note, Items::AidKit, Items::Throwable}) {
        EXPECT_EQ(Items::ItemCategoryFromString(Items::ItemCategoryToString(category)), category);
    }
}

TEST(ItemCategory, UnknownNameFallsBackToConsumable) {
    EXPECT_EQ(Items::ItemCategoryFromString("Bogus"), Items::Consumable);
    EXPECT_EQ(Items::ItemCategoryFromString(""), Items::Consumable);
}

TEST(ItemCategory, UnknownValuePrintsUnknown) {
    EXPECT_EQ(Items::ItemCategoryToString(static_cast<Items::ItemCategory>(99)), "Unknown");
}

TEST(ItemManager, LoadsItemsCfg) {
    ItemManager items;
    items.LoadItems();

    const Items::ItemDef *aidKit = items.GetItemDef("AidKit");
    ASSERT_NE(aidKit, nullptr);
    EXPECT_EQ(aidKit->m_category, Items::AidKit);
    EXPECT_EQ(aidKit->m_maxStack, 3);
    EXPECT_EQ(aidKit->m_quantity, 50);
    EXPECT_EQ(aidKit->m_slotWidth, 1u);

    const Items::ItemDef *weapon = items.GetItemDef("WeaponDefault");
    ASSERT_NE(weapon, nullptr);
    EXPECT_EQ(weapon->m_category, Items::Weapon);
    EXPECT_EQ(weapon->m_slotWidth, 2u);
    EXPECT_EQ(weapon->m_damage, 20u);

    const Items::ItemDef *note = items.GetItemDef("Note");
    ASSERT_NE(note, nullptr);
    EXPECT_EQ(note->m_textId, "maintenance_text");
}

TEST(ItemManager, InvalidIdsReturnNull) {
    ItemManager items;
    items.LoadItems();
    EXPECT_EQ(items.GetItemDef(Items::INVALID_ITEM_ID), nullptr);
    EXPECT_EQ(items.GetItemDef(static_cast<Items::ItemId>(100000)), nullptr);
    EXPECT_EQ(items.GetIdByStringId("NoSuchItem"), Items::INVALID_ITEM_ID);
}
