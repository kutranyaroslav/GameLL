#include <gtest/gtest.h>
#include <memory>

#include "CraftManager.h"
#include "InventoryManager.h"
#include "ItemManager.h"

// Uses the real nav/Items.cfg and nav/Recepies.cfg. No SharedContext is set, which
// is how a unit test (or any caller before the game state exists) sees the inventory.
class InventoryTest : public ::testing::Test {
protected:
    void SetUp() override {
        m_items.LoadItems();
        m_crafts = std::make_unique<CraftManager>(&m_items);
        m_inventory = std::make_unique<InventoryManager>(&m_items, m_crafts.get());
    }

    Items::ItemId Id(const std::string &i_name) const {
        const Items::ItemId id = m_items.GetIdByStringId(i_name);
        EXPECT_NE(id, Items::INVALID_ITEM_ID) << i_name << " is missing from Items.cfg";
        return id;
    }

    int Total(Items::ItemId i_id) const {
        int total = 0;
        for (std::size_t i = 0; i < m_inventory->GetSlotCount(); ++i) {
            const InventorySlot *slot = m_inventory->GetSlot(i);
            if (!slot->m_isContinuation && slot->m_itemId == i_id) { total += slot->m_amount; }
        }
        return total;
    }

    ItemManager m_items;
    std::unique_ptr<CraftManager> m_crafts;
    std::unique_ptr<InventoryManager> m_inventory;
};

// Regression: AddItem used to dereference the game context unconditionally.
TEST_F(InventoryTest, AddItemWorksWithoutGameContext) {
    EXPECT_TRUE(m_inventory->AddItem(Id("AidKit"), 1));
    EXPECT_TRUE(m_inventory->AddItem(Id("WeaponDefault"), 1));
    EXPECT_EQ(Total(Id("AidKit")), 1);
    EXPECT_EQ(Total(Id("WeaponDefault")), 1);
}

TEST_F(InventoryTest, AddItemStacksUpToMaxStack) {
    const auto aidKit = Id("AidKit"); // maxStack 3
    EXPECT_TRUE(m_inventory->AddItem(aidKit, 3));
    const std::size_t slot = m_inventory->GetItemsSlot(aidKit);
    ASSERT_LT(slot, m_inventory->GetSlotCount());
    EXPECT_EQ(m_inventory->GetSlot(slot)->m_amount, 3);
}

// Regression: topping up a part-full stack used to return early and drop the rest.
TEST_F(InventoryTest, AddItemKeepsOverflowAfterToppingUpAStack) {
    const auto aidKit = Id("AidKit");
    EXPECT_TRUE(m_inventory->AddItem(aidKit, 2));
    EXPECT_TRUE(m_inventory->AddItem(aidKit, 3));
    EXPECT_EQ(Total(aidKit), 5);
}

TEST_F(InventoryTest, AddItemRollsBackWhenThereIsNoRoom) {
    const auto aidKit = Id("AidKit");
    m_inventory->SetUpInventorySize(1);
    EXPECT_TRUE(m_inventory->AddItem(aidKit, 2));
    EXPECT_FALSE(m_inventory->AddItem(aidKit, 3)); // 1 fits, 2 do not
    EXPECT_EQ(Total(aidKit), 2);
}

TEST_F(InventoryTest, WideItemsTakeAContinuationSlot) {
    const auto weapon = Id("WeaponDefault"); // 2 slots wide
    EXPECT_TRUE(m_inventory->AddItem(weapon, 1));
    const std::size_t slot = m_inventory->GetItemsSlot(weapon);
    ASSERT_LT(slot + 1, m_inventory->GetSlotCount());
    EXPECT_TRUE(m_inventory->GetSlot(slot + 1)->m_isContinuation);
    EXPECT_EQ(m_inventory->GetSlot(slot + 1)->m_parentIndex, slot);
}

TEST_F(InventoryTest, RemoveFromSlotTakesConsumables) {
    const auto aidKit = Id("AidKit");
    EXPECT_TRUE(m_inventory->AddItem(aidKit, 3));
    const std::size_t slot = m_inventory->GetItemsSlot(aidKit);
    EXPECT_TRUE(m_inventory->RemoveFromSlot(slot, 2));
    EXPECT_EQ(m_inventory->GetSlot(slot)->m_amount, 1);
    EXPECT_FALSE(m_inventory->RemoveFromSlot(slot, 2)); // more than the slot holds
    EXPECT_TRUE(m_inventory->RemoveFromSlot(slot, 1));
    EXPECT_TRUE(m_inventory->GetSlot(slot)->isEmpty());
}

// Regression: an empty slot has no item definition and used to crash.
TEST_F(InventoryTest, RemoveFromSlotOnEmptySlotReturnsFalse) {
    EXPECT_FALSE(m_inventory->RemoveFromSlot(0, 1));
    EXPECT_FALSE(m_inventory->RemoveFromSlot(m_inventory->GetSlotCount(), 1));
}

// Regression: key items that were not used yet fell off the end without a return value.
TEST_F(InventoryTest, RemoveFromSlotKeepsKeyItemsUntilUsed) {
    const auto spanner = Id("Spanner");
    EXPECT_TRUE(m_inventory->AddItem(spanner, 1));
    const std::size_t slot = m_inventory->GetItemsSlot(spanner);
    EXPECT_FALSE(m_inventory->RemoveFromSlot(slot, 1));
    EXPECT_TRUE(m_inventory->HasItem(spanner));

    m_inventory->setQuestItemWasUsed(slot, true);
    EXPECT_TRUE(m_inventory->RemoveFromSlot(slot, 1));
    EXPECT_FALSE(m_inventory->HasItem(spanner));
}

// Regression: notes are never consumed; this path also had no return value.
TEST_F(InventoryTest, RemoveFromSlotNeverConsumesNotes) {
    const auto note = Id("Note");
    EXPECT_TRUE(m_inventory->AddItem(note, 1));
    EXPECT_FALSE(m_inventory->RemoveFromSlot(m_inventory->GetItemsSlot(note), 1));
    EXPECT_TRUE(m_inventory->HasItem(note));
}

// Regression: a continuation slot holds no item id, which used to crash the lookup.
TEST_F(InventoryTest, RemoveFromSlotThroughContinuationSlotUsesTheParent) {
    const auto weapon = Id("WeaponDefault");
    EXPECT_TRUE(m_inventory->AddItem(weapon, 1));
    const std::size_t slot = m_inventory->GetItemsSlot(weapon);
    m_inventory->setQuestItemWasUsed(slot, true);
    EXPECT_TRUE(m_inventory->RemoveFromSlot(slot + 1, 1));
    EXPECT_TRUE(m_inventory->GetSlot(slot)->isEmpty());
    EXPECT_TRUE(m_inventory->GetSlot(slot + 1)->isEmpty());
}

TEST_F(InventoryTest, UseWithoutGameContextReturnsFalse) {
    EXPECT_TRUE(m_inventory->AddItem(Id("AidKit"), 1));
    std::size_t slot = m_inventory->GetItemsSlot(Id("AidKit"));
    EXPECT_FALSE(m_inventory->Use(slot));
    EXPECT_EQ(Total(Id("AidKit")), 1);
}

TEST_F(InventoryTest, CraftsAidKitBoostFromTwoAidKits) {
    const auto aidKit = Id("AidKit");
    const auto boost = Id("AidKidBoost");
    EXPECT_TRUE(m_inventory->AddItem(aidKit, 2));
    EXPECT_TRUE(m_inventory->Craft(aidKit, aidKit));
    EXPECT_EQ(Total(aidKit), 0);
    EXPECT_EQ(Total(boost), 1);
}

TEST_F(InventoryTest, CraftWithoutARecipeChangesNothing) {
    const auto aidKit = Id("AidKit");
    const auto spanner = Id("Spanner");
    EXPECT_TRUE(m_inventory->AddItem(aidKit, 1));
    EXPECT_TRUE(m_inventory->AddItem(spanner, 1));
    EXPECT_FALSE(m_inventory->Craft(aidKit, spanner));
    EXPECT_EQ(Total(aidKit), 1);
    EXPECT_EQ(Total(spanner), 1);
}
