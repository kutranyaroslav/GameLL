#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

struct SharedContext;
class EventManager;

// Settings > Controls: every player action with its keyboard/mouse input and its
// gamepad button. Pick a cell, press Enter (or click it), then press the new key,
// mouse button or pad button; Escape cancels. Changes are saved to the user's
// bindings file at once (see EventManager::UserBindingsPath).
class ControlsMenu {
public:
    struct Action {
        const char *m_label;        // UTF-8
        const char *m_key;          // keyboard/mouse binding (press)
        const char *m_keyRelease;   // its release binding, or nullptr
        const char *m_pad;          // gamepad binding (press), or nullptr
        const char *m_padRelease;   // its release binding, or nullptr
        const char *m_padNote;      // shown instead of a pad button (e.g. the stick), or nullptr
    };

    static const std::vector<Action> &Actions();

    // Every binding name the menu can change.
    static std::vector<std::string> BindingNames();

    explicit ControlsMenu(SharedContext *i_context);

    void Open();

    void Close();

    bool IsOpen() const { return m_open; }

    // True once the player chose Back (the owner then closes it).
    bool WantsClose() const { return m_wantsClose; }

    // Menu input while open (binding names from the main menu).
    void OnKey(const std::string &i_binding);

    void OnClick(sf::Vector2f i_uiPoint);

    void OnMouseMove(sf::Vector2f i_uiPoint);

    void Draw(sf::RenderWindow &i_window, const sf::View &i_uiView);

    // Rows: one per action, then Reset and Back.
    int RowCount() const { return static_cast<int>(Actions().size()) + 2; }

    int ResetRow() const { return static_cast<int>(Actions().size()); }

    int BackRow() const { return static_cast<int>(Actions().size()) + 1; }

    int SelectedRow() const { return m_row; }

    int SelectedColumn() const { return m_column; }

    bool IsWaitingForInput() const { return m_waiting; }

    // Assigns an input to the selected cell, as if it had been pressed after Enter.
    // False if the cell does not take that kind of input.
    bool Assign(const sf::Event &i_event);

private:
    void Activate();

    void StartWaiting();

    std::string KeyText(const char *i_binding) const;

    bool IsDuplicate(const char *i_binding) const;

    bool HitTest(sf::Vector2f i_uiPoint, int &o_row, int &o_column) const;

    SharedContext *m_context;
    EventManager *m_events;
    sf::Font *m_font = nullptr;
    sf::Text m_text;
    sf::VertexArray m_shapes{sf::Triangles};
    sf::Clock m_blink;
    bool m_open = false;
    bool m_wantsClose = false;
    bool m_waiting = false;
    int m_row = 0;
    int m_column = 0; // 0 keyboard/mouse, 1 gamepad
};
