#pragma once
#include "StateManager.h"

class GUI_Droplist;

class State_FieldTerminal : public BaseState {
public:
    explicit State_FieldTerminal(StateManager *i_stateManager);

    void onCreate() override;

    void onDestroy() override;

    void Activate() override;

    void Deactivate() override;

    void Update(const sf::Time &i_time) override;

    void Draw() override;

    void DrawOverlay() override;

    void OnResize(const sf::Vector2u &i_size) override;

private:
    void Close(EventDetails *i_details);

    void PreviousPage(EventDetails *i_details);

    void NextPage(EventDetails *i_details);

    void SelectInventory(EventDetails *i_details);

    void SelectMap(EventDetails *i_details);

    void SelectNotes(EventDetails *i_details);

    void ScrollNotesUp(EventDetails *i_details);

    void ScrollNotesDown(EventDetails *i_details);

    void OpenItemActions(EventDetails *i_details);

    void HandleItemActionSelected(EventDetails *i_details);

    void HandleClick(EventDetails *i_details);

    void HandleRelease(EventDetails *i_details);

    void HandleDropTextEntered(EventDetails *i_details);

    void HandleDropBackspace(EventDetails *i_details);

    void SetPage(int i_page);

    void NavigateInventory(int i_delta);

    void ExecuteItemAction(std::size_t i_action);

    void SetupItemActionDropdown();

    GUI_Droplist *GetItemActionDropdown() const;

    void DrawText(sf::RenderWindow *i_window, const std::string &i_text,
                  unsigned int i_size, const sf::Color &i_color, const sf::Vector2f &i_position) const;

    void DrawWrappedText(sf::RenderWindow *i_window, const std::string &i_text,
                         unsigned int i_size, const sf::Color &i_color, const sf::Vector2f &i_position,
                         float i_maxWidth) const;

    void DrawPanel(sf::RenderWindow *i_window, const sf::FloatRect &i_bounds) const;

    sf::Font *m_font = nullptr;
    int m_page = 0;
    std::size_t m_noteOffset = 0;
    std::size_t m_selectedInventorySlot = 0;
    bool m_useSelectMode = false;
    std::size_t m_useSlot = 0;
    bool m_craftSelectMode = false;
    std::size_t m_craftFirstSlot = 0;
    bool m_draggingItem = false;
    std::size_t m_dragSourceSlot = 0;
    bool m_dropAmountMode = false;
    std::size_t m_dropSlot = 0;
    std::string m_dropAmountText;
    std::string m_dropAmountError;
    std::string m_inventoryNotice;
    sf::FloatRect m_panel;
    std::vector<std::string> m_dynamicBindings;
};
