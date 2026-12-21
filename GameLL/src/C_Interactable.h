#pragma once
#include "C_Base.h"
#include "lighting/Occlusion.h"
#include <string>

enum class InteractionType {
    None = 0, Door, AidKit, PickupItem, ReadNote,
    ToggleLever, Examine, SavePoint, Terminal, Elevator
};

class C_Interactable : public C_Base {
public:
    C_Interactable();

    void ReadIn(std::stringstream &i_stream) override;
    Lighting::Material &Shadow() { return m_shadow; }

    InteractionType GetType() const { return m_type; }
    bool IsOneShot() const { return m_oneShot; }
    bool IsUsed() const { return m_used; }
    void SetUsed(bool i_used) { m_used = i_used; }
    void SetQuantity(int i_quantity) { m_quantity = i_quantity; }
    void SetDoorOpened(bool i_opened) { m_isDoorOpened = i_opened; }
    void SetDoorOpenedWithKey(const bool &i_openedWithKey) { m_openedWithKey = i_openedWithKey; }
    bool GetDoorOpened() const { return m_isDoorOpened; }

    // AidKit
    float GetAmount() const { return m_amount; }
    // Door
    bool RequiresKey() const { return m_requiresKey; }
    bool DoorOpenedWithKey() const { return m_openedWithKey; }
    int GetKeyId() const { return m_keyId; }
    // PickupItem
    const std::string &GetItemId() const { return m_itemId; }
    int GetQuantity() const { return m_quantity; }
    // ReadNote / Examine / Terminal
    // ToggleLever
    int GetTargetId() const { return m_targetId; }
    // Elevator
    const std::string &GetTargetMap() const { return m_targetMap; }

private:
    Lighting::Material m_shadow;
    InteractionType m_type;
    bool m_oneShot;
    bool m_used;
    bool m_isDoorOpened;
    bool m_openedWithKey = false;

    float m_amount;
    bool m_requiresKey;
    int m_keyId;
    std::string m_itemId;
    int m_quantity;
    int m_targetId;
    std::string m_targetMap;
};
