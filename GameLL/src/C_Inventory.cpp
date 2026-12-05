//
// Created by mariakutran on 05.10.2026.
//

#include "C_Inventory.h"

bool C_Inventory::AddItem(Items::ItemId i_itemId, int i_amount) {
    if (m_inventoryManager) {
        return m_inventoryManager->AddItem(i_itemId, i_amount);
    }
    return false;
}

bool C_Inventory::RemoveItem(Items::ItemId i_itemId, int i_amount) {
    if (m_inventoryManager) {
        return m_inventoryManager->RemoveItem(i_itemId, i_amount);
    }
    return false;
}

bool C_Inventory::RemoveFromSlot(std::size_t i_slot, int i_amount) {
    return m_inventoryManager && m_inventoryManager->RemoveFromSlot(i_slot, i_amount);
}

bool C_Inventory::MoveItem(std::size_t i_from, std::size_t i_to) {
    if (m_inventoryManager) {
        return m_inventoryManager->MoveItem(i_from, i_to);
    }
    return false;
}

bool C_Inventory::HasItem(const Items::ItemId &i_itemId) {
    return m_inventoryManager && m_inventoryManager->HasItem(i_itemId);
}

bool C_Inventory::Craft(Items::ItemId i_first, Items::ItemId i_second) {
    return m_inventoryManager && m_inventoryManager->Craft(i_first, i_second);
}

bool C_Inventory::Use(std::size_t i_slot) {
    if (!m_inventoryManager) { return false; }
    return m_inventoryManager->Use(i_slot);
}

bool C_Inventory::Use(const Items::ItemId &i_itemId) {
    //TO DO The logic handling for items
    if (!m_inventoryManager ||
        i_itemId == Items::INVALID_ITEM_ID) {
        return false;
    }

    const std::size_t slot =
            m_inventoryManager->GetItemsSlot(i_itemId);

    return Use(slot);
}

bool C_Inventory::Rearrange() {
    return m_inventoryManager && m_inventoryManager->Rearrange();
}

void C_Inventory::SetUpInventorySize(std::size_t i_size) {
    if (m_inventoryManager) {
        return m_inventoryManager->SetUpInventorySize(i_size);
    }
}

std::size_t C_Inventory::GetSlotCount() const {
    if (m_inventoryManager) {
        return m_inventoryManager->GetSlotCount();
    }
    return 0;
}

const InventorySlot *C_Inventory::GetSlot(std::size_t i_index) const {
    return m_inventoryManager ? m_inventoryManager->GetSlot(i_index) : nullptr;
}

std::size_t C_Inventory::GetItemsSlot(const Items::ItemId &i_itemId) {
    if (!m_inventoryManager) { return -1; }
    return m_inventoryManager->GetItemsSlot(i_itemId);
}

Items::ItemId C_Inventory::GetIdByStringId(const std::string &i_stringId) const {
    return m_inventoryManager ? m_inventoryManager->GetIdByStringId(i_stringId) : Items::INVALID_ITEM_ID;
}

const std::string &C_Inventory::GetIcon(const Items::ItemId i_itemId) const {
    static const std::string empty;
    if (m_inventoryManager) {
        return m_inventoryManager->GetIcon(i_itemId);
    }
    return empty;
}

void C_Inventory::setQuestItemWasUsed(const std::size_t &i_slot, const bool &i_used) {
    if (m_inventoryManager) {
        m_inventoryManager->setQuestItemWasUsed(i_slot, i_used);
    }
}

void C_Inventory::ReadIn(std::stringstream &i_stream) {
}
