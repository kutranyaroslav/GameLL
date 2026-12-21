#include "dev/Profiler.h"
#include "InventoryManager.h"
#include "ItemManager.h"
#include "CraftManager.h"
#include "Observer.h"
#include "World.h"
#include <algorithm>

#include "StateManager.h"
InventoryManager::InventoryManager(
    ItemManager *i_itemManager,
    CraftManager *i_craftManager
)
    : m_itemManager(i_itemManager),
      m_craftManager(i_craftManager) {
    m_inventorySlots.resize(SLOTS_AMOUNT_START);
}

InventoryManager::~InventoryManager() {
}

bool InventoryManager::AddItem(Items::ItemId i_itemId, int i_amount) {
    GAMELL_PROFILE_SCOPE("InventoryManager::AddItem");
    if (!m_itemManager || i_amount <= 0) {
        return false;
    }
    const Items::ItemDef *itemDef = m_itemManager->GetItemDef(i_itemId);
    if (!itemDef || itemDef->m_maxStack <= 0 || itemDef->m_slotWidth == 0 ||
        itemDef->m_slotWidth > INVENTORY_GRID_COLUMNS) { return false; }
    const std::vector<InventorySlot> originalSlots = m_inventorySlots;
    // First try to fill existing stacks
    for (InventorySlot &slot: m_inventorySlots) {
        if (slot.m_isContinuation || slot.m_itemId != i_itemId) {
            continue;
        }
        if (slot.m_amount >= itemDef->m_maxStack) {
            continue;
        }
        int freeSpace = itemDef->m_maxStack - slot.m_amount;
        int AmountToAdd = std::min(freeSpace, i_amount);
        slot.m_amount += AmountToAdd;
        i_amount -= AmountToAdd;
        if (i_amount == 0) { break; }
    }

    while (i_amount > 0) {
        const std::size_t placement = FindFreePlacement(itemDef->m_slotWidth);
        if (placement == m_inventorySlots.size()) {
            m_inventorySlots = originalSlots;
            return false;
        }
        int amountToAdd = std::min(itemDef->m_maxStack, i_amount);
        if (!PlaceItem(placement, i_itemId, amountToAdd)) {
            m_inventorySlots = originalSlots;
            return false;
        }
        i_amount -= amountToAdd;
    }
    if (itemDef->m_category == Items::ItemCategory::Weapon) { EquipWeapon(i_itemId); }
    return true;
}

void InventoryManager::EquipWeapon(Items::ItemId i_itemId) {
    if (!m_context || !m_context->m_world || !m_context->m_systemManager) { return; }
    Map *map = m_context->m_world->GetCurrentMap();
    if (!map) { return; }
    const EntityId player = map->GetPlayerId();
    if (player == InvalidEntityId) { return; }
    Message m((MessageType) EntityMessage::Weapon_Equiped);
    m.m_sender = player;
    m.m_receiver = player;
    m.m_int = static_cast<int>(i_itemId);
    m_context->m_systemManager->GetMessageHandler()->Dispatch(m);
}

bool InventoryManager::Use(std::size_t &i_slot) {
    GAMELL_PROFILE_SCOPE("InventoryManager::Use");
    if (!m_context) { return false; }
    if (!m_itemManager) { return false; }
    if (!m_context->m_world) { return false; }
    if (!m_context->m_world->GetCurrentMap()) { return false; }
    EntityId player = m_context->m_world->GetCurrentMap()->GetPlayerId();
    if (player == InvalidEntityId) { return false; }
    const InventorySlot *usedSlot = GetSlot(i_slot);
    if (!usedSlot) { return false; }
    Items::ItemId itemId = usedSlot->m_itemId;
    const Items::ItemDef *itemDef = m_itemManager->GetItemDef(itemId);
    if (!itemDef) { return false; }
    Items::ItemCategory item = itemDef->m_category;
    if (!RemoveFromSlot(i_slot, itemDef->m_useAmount)) { return false; }
    switch (item) {
        case Items::ItemCategory::AidKit: {
            Message m((MessageType) EntityMessage::Healed);
            m.m_int = itemDef->m_quantity;
            m.m_receiver = player;
            m_context->m_systemManager->GetMessageHandler()->Dispatch(m);
            break;
        }
        case Items::ItemCategory::Weapon: {
            EquipWeapon(itemId);
            break;
        }
        default:
            break;
    }
    return true;
}

bool InventoryManager::RemoveItem(Items::ItemId i_itemId, int i_amount) {
    GAMELL_PROFILE_SCOPE("InventoryManager::RemoveItem");
    if (!m_itemManager || i_amount <= 0) { return false; }
    for (std::size_t index = 0; index < m_inventorySlots.size(); ++index) {
        InventorySlot &slot = m_inventorySlots[index];
        if (slot.m_isContinuation) { continue; }
        if (slot.m_itemId != i_itemId) { continue; }
        int m_amountToRemove = std::min(slot.m_amount, i_amount);
        slot.m_amount -= m_amountToRemove;
        i_amount -= m_amountToRemove;
        if (slot.m_amount == 0) {
            ClearItemAt(index);
        }
        if (i_amount == 0) { return true; }
    }
    return false;
}

bool InventoryManager::RemoveFromSlot(std::size_t i_slot, int i_amount) {
    if (i_slot >= m_inventorySlots.size() || i_amount <= 0 || !m_itemManager) { return false; }
    // A continuation slot holds no item id of its own; read the item from the slot it extends.
    if (m_inventorySlots[i_slot].m_isContinuation) {
        i_slot = m_inventorySlots[i_slot].m_parentIndex;
        if (i_slot >= m_inventorySlots.size()) { return false; }
    }
    const Items::ItemDef *item = m_itemManager->GetItemDef(m_inventorySlots[i_slot].m_itemId);
    if (!item) { return false; }
    if (item->m_category == Items::ItemCategory::Ammo ||
        item->m_category == Items::ItemCategory::Consumable ||
        item->m_category == Items::ItemCategory::AidKit) {
        if (m_inventorySlots[i_slot].m_isContinuation) {
            i_slot = m_inventorySlots[i_slot].m_parentIndex;
        }
        if (i_slot >= m_inventorySlots.size()) { return false; }
        InventorySlot &slot = m_inventorySlots[i_slot];
        if (slot.isEmpty() || i_amount > slot.m_amount) { return false; }
        slot.m_amount -= i_amount;
        if (slot.m_amount == 0) { ClearItemAt(i_slot); }
        return true;
    } else if (item->m_category == Items::ItemCategory::KeyItem ||
               item->m_category == Items::ItemCategory::Weapon) {
        if (m_inventorySlots[i_slot].m_questItemWasUsed) {
            if (m_inventorySlots[i_slot].m_isContinuation) {
                i_slot = m_inventorySlots[i_slot].m_parentIndex;
            }
            if (i_slot >= m_inventorySlots.size()) { return false; }
            InventorySlot &slot = m_inventorySlots[i_slot];
            if (slot.isEmpty() || i_amount > slot.m_amount) { return false; }
            slot.m_amount -= i_amount;
            if (slot.m_amount == 0) { ClearItemAt(i_slot); }
            return true;
        }
    }
    return false;
}

bool InventoryManager::MoveItem(std::size_t i_from, std::size_t i_to) {
    GAMELL_PROFILE_SCOPE("InventoryManager::MoveItem");
    if (i_from >= m_inventorySlots.size() || i_to >= m_inventorySlots.size()) {
        return false;
    }
    if (m_inventorySlots[i_from].m_isContinuation) {
        i_from = m_inventorySlots[i_from].m_parentIndex;
    }
    if (i_from >= m_inventorySlots.size() || m_inventorySlots[i_from].isEmpty()) { return false; }

    const InventorySlot moving = m_inventorySlots[i_from];
    const Items::ItemDef *def = m_itemManager ? m_itemManager->GetItemDef(moving.m_itemId) : nullptr;
    if (!def) { return false; }
    if (m_inventorySlots[i_to].m_isContinuation) { i_to = m_inventorySlots[i_to].m_parentIndex; }
    if (i_to % INVENTORY_GRID_COLUMNS + def->m_slotWidth > INVENTORY_GRID_COLUMNS) { return false; }

    const std::size_t oldEnd = i_from + def->m_slotWidth;
    const std::size_t newEnd = i_to + def->m_slotWidth;
    if (i_to == i_from) { return true; }
    for (std::size_t index = i_to; index < newEnd; ++index) {
        if (index >= m_inventorySlots.size()) { return false; }
        if (!m_inventorySlots[index].isEmpty() && (index < i_from || index >= oldEnd)) { return false; }
    }
    ClearItemAt(i_from);
    return PlaceItem(i_to, moving.m_itemId, moving.m_amount);
}

int InventoryManager::CountItem(Items::ItemId i_item) const {
    int total = 0;
    for (const auto &slot: m_inventorySlots) {
        if (!slot.m_isContinuation && slot.m_itemId == i_item) { total += slot.m_amount; }
    }
    return total;
}

bool InventoryManager::HasItem(const Items::ItemId &i_item) {
    for (auto &slot: m_inventorySlots) {
        if (slot.m_itemId == i_item) { return true; }
    }
    return false;
}

bool InventoryManager::Craft(Items::ItemId i_first, Items::ItemId i_second) {
    GAMELL_PROFILE_SCOPE("InventoryManager::Craft");
    if (!m_itemManager || !m_craftManager) { return false; }
    const Items::ItemDef *first = m_itemManager->GetItemDef(i_first);
    const Items::ItemDef *second = m_itemManager->GetItemDef(i_second);
    if (!first || !second) { return false; }

    const std::string outcomeString = m_craftManager->GetRecepyOutcome(
        first->m_stringID, second->m_stringID);
    if (outcomeString.empty()) { return false; }
    const Items::ItemId outcome = m_itemManager->GetIdByStringId(outcomeString);
    if (outcome == Items::INVALID_ITEM_ID) { return false; }

    const std::vector<InventorySlot> originalSlots = m_inventorySlots;
    if (!RemoveItem(i_first, 1) || !RemoveItem(i_second, 1) || !AddItem(outcome, 1)) {
        m_inventorySlots = originalSlots;
        return false;
    }
    return true;
}

bool InventoryManager::Rearrange() {
    GAMELL_PROFILE_SCOPE("InventoryManager::Rearrange");
    const std::vector<InventorySlot> originalSlots = m_inventorySlots;
    m_inventorySlots.assign(originalSlots.size(), InventorySlot{});
    for (std::size_t index = 0; index < originalSlots.size(); ++index) {
        const InventorySlot &slot = originalSlots[index];
        if (slot.m_isContinuation || slot.isEmpty()) { continue; }
        const Items::ItemDef *def = m_itemManager ? m_itemManager->GetItemDef(slot.m_itemId) : nullptr;
        if (!def) {
            m_inventorySlots = originalSlots;
            return false;
        }
        const std::size_t placement = FindFreePlacement(def->m_slotWidth);
        if (placement == m_inventorySlots.size() || !PlaceItem(placement, slot.m_itemId, slot.m_amount)) {
            m_inventorySlots = originalSlots;
            return false;
        }
    }
    return true;
}

std::size_t InventoryManager::FindFreePlacement(unsigned int i_width) const {
    if (i_width == 0 || i_width > INVENTORY_GRID_COLUMNS) { return m_inventorySlots.size(); }
    for (std::size_t start = 0; start < m_inventorySlots.size(); ++start) {
        if (start % INVENTORY_GRID_COLUMNS + i_width > INVENTORY_GRID_COLUMNS) { continue; }
        if (start + i_width > m_inventorySlots.size()) { continue; }
        bool free = true;
        for (std::size_t offset = 0; offset < i_width; ++offset) {
            if (!m_inventorySlots[start + offset].isEmpty()) {
                free = false;
                break;
            }
        }
        if (free) { return start; }
    }
    return m_inventorySlots.size();
}

bool InventoryManager::PlaceItem(std::size_t i_start, Items::ItemId i_itemId, int i_amount) {
    const Items::ItemDef *def = m_itemManager ? m_itemManager->GetItemDef(i_itemId) : nullptr;
    if (!def || i_start >= m_inventorySlots.size() ||
        i_start % INVENTORY_GRID_COLUMNS + def->m_slotWidth > INVENTORY_GRID_COLUMNS ||
        i_start + def->m_slotWidth > m_inventorySlots.size()) { return false; }
    for (std::size_t offset = 0; offset < def->m_slotWidth; ++offset) {
        if (!m_inventorySlots[i_start + offset].isEmpty()) { return false; }
    }
    m_inventorySlots[i_start] = InventorySlot{};
    m_inventorySlots[i_start].m_itemId = i_itemId;
    m_inventorySlots[i_start].m_amount = i_amount;
    for (std::size_t offset = 1; offset < def->m_slotWidth; ++offset) {
        InventorySlot &continuation = m_inventorySlots[i_start + offset];
        continuation = InventorySlot{};
        continuation.m_isContinuation = true;
        continuation.m_parentIndex = i_start;
    }
    return true;
}

void InventoryManager::ClearItemAt(std::size_t i_index) {
    if (i_index >= m_inventorySlots.size()) { return; }
    if (m_inventorySlots[i_index].m_isContinuation) {
        i_index = m_inventorySlots[i_index].m_parentIndex;
        if (i_index >= m_inventorySlots.size()) { return; }
    }
    const Items::ItemDef *def = m_itemManager
                                    ? m_itemManager->GetItemDef(m_inventorySlots[i_index].m_itemId)
                                    : nullptr;
    const unsigned int width = def ? def->m_slotWidth : 1;
    for (std::size_t offset = 0; offset < width && i_index + offset < m_inventorySlots.size(); ++offset) {
        m_inventorySlots[i_index + offset] = InventorySlot{};
    }
}

void InventoryManager::SetUpInventorySize(std::size_t i_size) {
    m_inventorySlots.resize(i_size);
}

std::size_t InventoryManager::GetItemsSlot(const Items::ItemId &i_itemId) {
    if (i_itemId == Items::INVALID_ITEM_ID) {
        return m_inventorySlots.size();
    }

    for (std::size_t i = 0; i < m_inventorySlots.size(); ++i) {
        const InventorySlot &slot = m_inventorySlots[i];

        if (!slot.m_isContinuation &&
            slot.m_amount > 0 &&
            slot.m_itemId == i_itemId) {
            return i;
        }
    }

    return m_inventorySlots.size(); // Not found: outside valid indices.
}

std::size_t InventoryManager::GetSlotCount() const {
    return m_inventorySlots.size();
}

const InventorySlot *InventoryManager::GetSlot(std::size_t i_index) const {
    return i_index < m_inventorySlots.size() ? &m_inventorySlots[i_index] : nullptr;
}

ItemManager *InventoryManager::GetItemManager() const {
    return m_itemManager;
}

Items::ItemId InventoryManager::GetIdByStringId(const std::string &i_stringId) const {
    return m_itemManager ? m_itemManager->GetIdByStringId(i_stringId) : Items::INVALID_ITEM_ID;
}

const std::string &InventoryManager::GetIcon(const Items::ItemId &i_itemId) {
    static const std::string empty;
    const Items::ItemDef *def = m_itemManager ? m_itemManager->GetItemDef(i_itemId) : nullptr;
    return def ? def->m_icon : empty;
}

void InventoryManager::setQuestItemWasUsed(const std::size_t &i_slot, const bool &i_used) {
    m_inventorySlots[i_slot].m_questItemWasUsed = i_used;
}

void InventoryManager::SetContext(SharedContext *i_context) {
    m_context = i_context;
}

SharedContext *InventoryManager::GetContext() {
    return m_context;
}
