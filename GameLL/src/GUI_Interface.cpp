#include "dev/Profiler.h"
#include "GUI_Interface.h"
#include "GUI_Manager.h"
#include "GUI_Droplist.h"
#include "World.h"
#include <algorithm>
#include <cmath>
#include <sstream>

GUI_Interface::GUI_Interface(const std::string &i_name, GUI_Manager *i_guiMgr) : GUI_Element(
        i_name, GUI_ElementType::Window, nullptr), m_parent(nullptr),
    m_guiManager(i_guiMgr), m_movable(false), m_beingMoved(false),
    m_showTitleBar(false), m_focused(false), m_scrollHorizontal(0),
    m_scrollVertical(0), m_contentRedraw(true), m_controlRedraw(true) {
    m_backdropTexture = new sf::RenderTexture();
    m_contentTexture = new sf::RenderTexture();
    m_controlTexture = new sf::RenderTexture();
}

GUI_Interface::~GUI_Interface() {
    delete m_backdropTexture;
    delete m_contentTexture;
    delete m_controlTexture;
    for (auto &itr: m_elements) {
        delete itr.second;
    }
}

void GUI_Interface::SetPosition(const sf::Vector2f &i_pos) {
    GUI_Element::SetPosition(i_pos);
    m_backdrop.setPosition(i_pos);
    m_content.setPosition(i_pos);
    m_control.setPosition(i_pos);
    m_titleBar.setPosition(m_position.x, m_position.y - m_titleBar.getSize().y);
    m_visual.m_text.setPosition(m_titleBar.getPosition() + m_styles[m_state].m_textPadding);
}

GUI_Element *GUI_Interface::GetElement(const std::string &i_name) const {
    auto itr = m_elements.find(i_name);
    if (itr == m_elements.end()) { return nullptr; }
    return itr->second;
}

bool GUI_Interface::AddElement(const GUI_ElementType &i_type, const std::string &i_name) {
    auto itr = m_elements.find(i_name);
    if (itr != m_elements.end()) { return false; }
    GUI_Element *element = m_guiManager->CreateElement(i_type, this);
    if (!element) { return false; }
    element->SetOwner(this);
    element->SetName(i_name);
    // Adopt the interface's current scale, so an element added after a resize is
    // laid out like its siblings and OnResize derives the right delta from m_scale.
    element->SetScale(m_scale);
    m_elements.emplace(i_name, element);
    m_contentRedraw = true;
    m_controlRedraw = true;
    return true;
}

bool GUI_Interface::RemoveElement(const std::string &i_name) {
    auto itr = m_elements.find(i_name);
    if (itr == m_elements.end()) { return false; }
    delete itr->second;
    m_elements.erase(itr);
    m_contentRedraw = true;
    m_contentRedraw = true;
    AdjustContentSize();
    return true;
}

bool GUI_Interface::IsInside(const sf::Vector2f &i_point) {
    if (GUI_Element::IsInside(i_point)) { return true; }
    return m_titleBar.getGlobalBounds().contains(i_point);
}

void GUI_Interface::ReadIn(std::stringstream &i_stream) {
    std::string movableState;
    std::string titleShow;
    std::string title;
    i_stream >> m_elementPadding.x >> m_elementPadding.y >> movableState >> titleShow;
    Utils::ReadQuotedString(i_stream, title);
    m_visual.m_text.setString(title);
    if (movableState == "Movable") { m_movable = true; }
    if (titleShow == "Title") { m_showTitleBar = true; }
}

void GUI_Interface::OnClick(const sf::Vector2f &i_mousePos) {
    DefocusTextFields();
    for (auto &itr: m_elements) {
        if (auto *droplist = dynamic_cast<GUI_Droplist *>(itr.second)) {
            if (droplist->IsOpen() && !droplist->IsInside(i_mousePos)) {
                droplist->Close();
            }
        }
    }

    if (m_titleBar.getGlobalBounds().contains(i_mousePos) && m_movable && m_showTitleBar) {
        m_beingMoved = true;
    } else {
        GUI_Event event;
        event.m_type = GUI_EventType::Click;
        event.m_interface = m_name;
        event.m_element = "";
        event.m_clickCoordinates.x = i_mousePos.x;
        event.m_clickCoordinates.y = i_mousePos.y;
        m_guiManager->AddEvent(event);
        // An open dropdown's popup is drawn over sibling controls, so route its
        // option click before testing the header or other overlapping elements.
        for (auto &itr: m_elements) {
            if (auto *droplist = dynamic_cast<GUI_Droplist *>(itr.second)) {
                if (droplist->GetActive() && droplist->IsPopupInside(i_mousePos)) {
                    droplist->OnClick(i_mousePos);
                    event.m_element = droplist->GetName();
                    m_guiManager->AddEvent(event);
                    SetState(GUI_ElementState::Clicked);
                    return;
                }
            }
        }
        // Scrollbars sit over the content at the interface edges. Give controls
        // first refusal so a click on a bar cannot also select the covered tile.
        for (bool controlsFirst: {true, false}) {
            bool handled = false;
            for (auto &itr: m_elements) {
                GUI_Element *element = itr.second;
                if (element->IsControl() != controlsFirst || !element->GetActive() ||
                    !element->IsInside(i_mousePos)) { continue; }
                element->OnClick(i_mousePos);
                event.m_element = element->m_name;
                m_guiManager->AddEvent(event);
                handled = true;
                break;
            }
            if (handled) { break; }
        }
        SetState(GUI_ElementState::Clicked);
    }
}

void GUI_Interface::OnRelease() {
    GUI_Event event;
    event.m_type = GUI_EventType::Release;
    event.m_interface = m_name;
    event.m_element = "";
    m_guiManager->AddEvent(event);
    for (auto &itr: m_elements) {
        if (itr.second->GetState() != GUI_ElementState::Clicked) { continue; }
        itr.second->OnRelease();
        event.m_element = itr.second->GetName();
        m_guiManager->AddEvent(event);
    }
    SetState(GUI_ElementState::Neutral);
}

void GUI_Interface::OnHover(const sf::Vector2f &i_mousePos) {
    GUI_Event event;
    event.m_type = GUI_EventType::Hover;
    event.m_interface = m_name;
    event.m_element = "";
    event.m_clickCoordinates.x = i_mousePos.x;
    event.m_clickCoordinates.y = i_mousePos.y;
    m_guiManager->AddEvent(event);
    SetState(GUI_ElementState::Focused);
}

void GUI_Interface::OnLeave() {
    GUI_Event event;
    event.m_type = GUI_EventType::Leave;
    event.m_interface = m_name;
    event.m_element = "";
    m_guiManager->AddEvent(event);
    SetState(GUI_ElementState::Neutral);
}

void GUI_Interface::Update(float i_dT) {
    Window *wind = m_guiManager->GetSharedContext()->m_wind;
    sf::Vector2i pixel = sf::Mouse::getPosition(*wind->GetRenderWindow());
    sf::Vector2f mousePos = wind->GetRenderWindow()->mapPixelToCoords(
        pixel, *wind->GetUIView());
    //bednost0
    for (auto &itr: m_elements) {
        if (itr.second->m_needsRedraw) {
            if (itr.second->IsControl()) { m_controlRedraw = true; } else { m_contentRedraw = true; }
        }
        if (!itr.second->GetActive()) { continue; }
        itr.second->Update(i_dT);
        if (m_beingMoved) { continue; }
        GUI_Event event;
        event.m_interface = m_name;
        event.m_element = itr.second->GetName();
        event.m_clickCoordinates.x = mousePos.x;
        event.m_clickCoordinates.y = mousePos.y;

        if (IsInside(mousePos) &&
            itr.second->IsInside(mousePos) &&
            !m_titleBar.getGlobalBounds().contains(mousePos)) {
            itr.second->OnHover(mousePos);
            event.m_type = GUI_EventType::Hover;
            m_guiManager->AddEvent(event);
        } else {
            if (itr.second->GetState() == GUI_ElementState::Focused) {
                itr.second->OnLeave();
                event.m_type = GUI_EventType::Leave;
                m_guiManager->AddEvent(event);
            }
        }
    }
}

void GUI_Interface::Draw(sf::RenderTarget *i_target) {
    i_target->draw(m_backdrop);
    i_target->draw(m_content);
    i_target->draw(m_control);
    i_target->draw(m_visual.m_text);
    for (auto &e: m_elements) {
        if (dynamic_cast<GUI_Droplist *>(e.second)) { continue; }
        e.second->DrawOverlay(i_target);
    }
    for (auto &e: m_elements) {
        if (dynamic_cast<GUI_Droplist *>(e.second)) {
            e.second->DrawOverlay(i_target);
        }
    }
    if (!m_showTitleBar) { return; }
    i_target->draw(m_titleBar);
}

void GUI_Interface::DrawOverlay(sf::RenderTarget *i_target) {
}

void GUI_Interface::ApplyStyle() {
    GUI_Element::ApplyStyle();
    m_visual.m_backgroundSolid.setPosition(0.f, 0.f);
    m_visual.m_backgroundImage.setPosition(0.f, 0.f);
    m_titleBar.setSize(sf::Vector2f(m_styles[m_state].m_size.x, 16.f * m_scale));
    m_titleBar.setPosition(m_position.x, m_position.y - m_titleBar.getSize().y);
    m_titleBar.setFillColor(m_styles[m_state].m_elementColor);
    m_visual.m_text.setPosition(m_titleBar.getPosition() + m_styles[m_state].m_textPadding);
    m_visual.m_glyph.setPosition(m_titleBar.getPosition() + m_styles[m_state].m_glyphPadding);
}

void GUI_Interface::CallbackSetup() {
}

void GUI_Interface::OnTextEntered(const char &i_char) {
    for (auto &itr: m_elements) {
        if (itr.second->GetType() != GUI_ElementType::Textfield) { continue; }
        if (itr.second->GetState() != GUI_ElementState::Clicked) { continue; }
        if (i_char == 8) {
            //backspace
            const auto &text = itr.second->GetText();
            itr.second->SetText(text.substr(0, text.length() - 1));
            return;
        }
        if (i_char < 32 || i_char > 126) { return; }
        std::string text = itr.second->GetText();
        text.push_back(i_char);
        itr.second->SetText(text);
    }
}

void GUI_Interface::BeginMoving() {
    if (!m_movable || !m_showTitleBar) { return; }
    m_beingMoved = true;
    SharedContext *context = m_guiManager->GetSharedContext();
    m_moveMouseLast = sf::Vector2f(context->m_eventManager->GetMousePos(context->m_wind->GetRenderWindow()));
}

void GUI_Interface::StopMoving() { m_beingMoved = false; }

void GUI_Interface::Redraw() {
    GAMELL_PROFILE_SCOPE("GUI_Interface::Redraw");
    if (m_backdropTexture->getSize().x != m_styles[m_state].m_size.x ||
        m_backdropTexture->getSize().y != m_styles[m_state].m_size.y) {
        m_backdropTexture->create(m_styles[m_state].m_size.x, m_styles[m_state].m_size.y);
    }
    m_backdropTexture->clear(sf::Color(0, 0, 0, 0));
    ApplyStyle();
    m_backdropTexture->draw(m_visual.m_backgroundSolid);
    if (m_styles[m_state].m_backgroundImage != "") {
        m_backdropTexture->draw(m_visual.m_backgroundImage);
    }
    m_backdropTexture->display();
    m_backdrop.setTexture(m_backdropTexture->getTexture());
    m_backdrop.setTextureRect(sf::IntRect(0, 0, m_styles[m_state].m_size.x, m_styles[m_state].m_size.y));
    SetRedraw(false);
}

void GUI_Interface::RedrawContent() {
    GAMELL_PROFILE_SCOPE("GUI_Interface::RedrawContent");
    if (m_contentTexture->getSize().x != m_contentSize.x ||
        m_contentTexture->getSize().y != m_contentSize.y) {
        m_contentTexture->create(m_contentSize.x, m_contentSize.y);
    }
    m_contentTexture->clear(sf::Color(0, 0, 0, 0));
    for (auto itr: m_elements) {
        GUI_Element *element = itr.second;
        if (!element->GetActive() || element->IsControl()) { continue; }
        element->ApplyStyle();
        element->Draw(m_contentTexture);
        element->SetRedraw(false);
    }
    m_contentTexture->display();
    m_content.setTexture(m_contentTexture->getTexture());
    const sf::Vector2f visible = GetContentViewportSize();
    m_content.setTextureRect(sf::IntRect(m_scrollHorizontal, m_scrollVertical,
                                         static_cast<int>(visible.x), static_cast<int>(visible.y)));
    m_contentRedraw = false;
}

void GUI_Interface::RedrawControls() {
    GAMELL_PROFILE_SCOPE("GUI_Interface::RedrawControls");
    if (m_controlTexture->getSize().x != m_styles[m_state].m_size.x ||
        m_controlTexture->getSize().y != m_styles[m_state].m_size.y) {
        m_controlTexture->create(m_styles[m_state].m_size.x, m_styles[m_state].m_size.y);
    }
    m_controlTexture->clear(sf::Color(0, 0, 0, 0));
    for (auto itr: m_elements) {
        GUI_Element *element = itr.second;
        if (!element->GetActive() || !element->IsControl()) { continue; }
        element->ApplyStyle();
        element->Draw(m_controlTexture);
        element->SetRedraw(false);
    }
    m_controlTexture->display();
    m_control.setTexture(m_controlTexture->getTexture());
    m_control.setTextureRect(sf::IntRect(0, 0, m_styles[m_state].m_size.x, m_styles[m_state].m_size.y));
    m_controlRedraw = false;
}

void GUI_Interface::UpdateScrollHorizontal(float i_percent) {
    i_percent = std::clamp(i_percent, 0.f, 100.f);
    const float maxScroll = std::max(0.f, m_contentSize.x - GetContentViewportSize().x);
    m_scrollHorizontal = static_cast<int>(std::round(maxScroll * (i_percent / 100.f)));
    sf::IntRect rect = m_content.getTextureRect();
    m_content.setTextureRect(sf::IntRect(m_scrollHorizontal, m_scrollVertical, rect.width, rect.height));
}

void GUI_Interface::UpdateScrollVertical(float i_percent) {
    i_percent = std::clamp(i_percent, 0.f, 100.f);
    const float maxScroll = std::max(0.f, m_contentSize.y - GetContentViewportSize().y);
    m_scrollVertical = static_cast<int>(std::round(maxScroll * (i_percent / 100.f)));
    sf::IntRect rect = m_content.getTextureRect();
    m_content.setTextureRect(sf::IntRect(m_scrollHorizontal, m_scrollVertical, rect.width, rect.height));
}

void GUI_Interface::AdjustContentSize(GUI_Element *i_reference) {
    // Recompute from the live children. Tileset elements are replaced when the
    // selected sheet changes, so only growing this box leaves the old sheet's
    // scroll range behind and makes the scrollbar thumb lie about the content.
    const sf::Vector2f visible = GetContentViewportSize();
    sf::Vector2f farthest = visible;
    for (auto &itr: m_elements) {
        GUI_Element *element = itr.second;
        if (!element->GetActive() || element->IsControl()) { continue; }
        sf::Vector2f bottomRight = element->GetPosition() + element->GetSize();
        if (bottomRight.x > farthest.x) {
            farthest.x = bottomRight.x;
            m_controlRedraw = true;
        }
        if (bottomRight.y > farthest.y) {
            farthest.y = bottomRight.y;
            m_controlRedraw = true;
        }
    }
    if (i_reference && i_reference->GetActive() && !i_reference->IsControl()) {
        const sf::Vector2f bottomRight = i_reference->GetPosition() + i_reference->GetSize();
        farthest.x = std::max(farthest.x, bottomRight.x);
        farthest.y = std::max(farthest.y, bottomRight.y);
    }
    const int maxX = static_cast<int>(std::ceil(std::max(0.f, farthest.x - visible.x)));
    const int maxY = static_cast<int>(std::ceil(std::max(0.f, farthest.y - visible.y)));
    const int scrollX = std::clamp(m_scrollHorizontal, 0, maxX);
    const int scrollY = std::clamp(m_scrollVertical, 0, maxY);
    if (farthest != m_contentSize || scrollX != m_scrollHorizontal || scrollY != m_scrollVertical) {
        SetContentSize(farthest);
        m_scrollHorizontal = scrollX;
        m_scrollVertical = scrollY;
        m_contentRedraw = true;
        m_controlRedraw = true;
    }
}

sf::Vector2f GUI_Interface::GetContentViewportSize() {
    sf::Vector2f visible = GetSize();
    if (auto *bar = GetElement("ScrollbarVertical"); bar && bar->GetActive()) {
        visible.x = std::max(0.f, visible.x - bar->GetSize().x);
    }
    if (auto *bar = GetElement("ScrollbarHorizontal"); bar && bar->GetActive()) {
        visible.y = std::max(0.f, visible.y - bar->GetSize().y);
    }
    return visible;
}

sf::Vector2f GUI_Interface::GetStyleReference() {
    if (m_parent) { return m_parent->GetSize(); }
    if (m_guiManager && m_guiManager->GetSharedContext()
        && m_guiManager->GetSharedContext()->m_wind) {
        return sf::Vector2f(m_guiManager->GetSharedContext()->m_wind->GetWindowSize());
    }
    return sf::Vector2f(0.f, 0.f);
}

void GUI_Interface::OnResize(const sf::Vector2f &i_scale) {
    GUI_Element::OnResize(i_scale);
    // OnResize writes m_position directly, but the backdrop/content/control sprites
    // and the title bar only follow it through SetPosition. Without this they keep
    // the position they were loaded at and the whole interface draws in the wrong
    // place -- far enough down, at small window sizes, to leave the screen.
    SetPosition(m_position);
    for (auto &itr: m_elements) {
        if (itr.second) {
            itr.second->OnResize(i_scale);
        }
    }
    AdjustContentSize();
    m_contentRedraw = true;
    m_controlRedraw = true;
    SetRedraw(true);
}

void GUI_Interface::SetContentSize(const sf::Vector2f &i_vec) { m_contentSize = i_vec; }


sf::Vector2f GUI_Interface::GetGlobalPosition() {
    sf::Vector2f position = m_position;
    GUI_Interface *i = m_parent;
    while (i) {
        position += i->GetPosition();
        i = i->m_parent;
    }
    return position;
}

sf::Vector2f GUI_Interface::GetPadding() { return m_elementPadding; }
sf::Vector2f GUI_Interface::GetContentSize() { return m_contentSize; }
GUI_Manager *GUI_Interface::GetGuiManager() { return m_guiManager; }

const Elements &GUI_Interface::GetElements() {
    return m_elements;
}

bool GUI_Interface::IsBeingMoved() { return m_beingMoved; }
bool GUI_Interface::IsFocused() { return m_focused; }
void GUI_Interface::Focus() { m_focused = true; }
void GUI_Interface::Defocus() { m_focused = false; }

int GUI_Interface::GetScrollHorizontal() {
    return m_scrollHorizontal;
}

int GUI_Interface::GetScrollVertical() {
    return m_scrollVertical;
}

void GUI_Interface::ReleaseTexture(const std::string &i_name) {
    if (i_name == "") { return; }
    m_guiManager->GetSharedContext()->m_textureManager->ReleaseResource(i_name);
}

void GUI_Interface::RequireTexture(const std::string &i_name) {
    if (i_name == "") { return; }
    m_guiManager->GetSharedContext()->m_textureManager->RequireResource(i_name);
}

void GUI_Interface::ReleaseFont(const std::string &i_name) {
    if (i_name == "") { return; }
    m_guiManager->GetSharedContext()->m_fontManager->ReleaseResource(i_name);
}

void GUI_Interface::RequireFont(const std::string &i_name) {
    if (i_name == "") { return; }
    m_guiManager->GetSharedContext()->m_fontManager->RequireResource(i_name);
}

void GUI_Interface::ApplyTextStyle() {
    FontManager *fonts = m_guiManager->GetSharedContext()->m_fontManager;
    const GUI_Style &currentStyle = m_styles[m_state];
    if (currentStyle.m_textFont != "") {
        m_visual.m_text.setFont(*fonts->GetResource(currentStyle.m_textFont));
        m_visual.m_text.setFillColor(currentStyle.m_textColor);
        m_visual.m_text.setCharacterSize(currentStyle.m_textSize);
        if (currentStyle.m_textCenterOrigin) {
            sf::FloatRect rect = m_visual.m_text.getLocalBounds();
            sf::FloatRect rectBg = m_visual.m_backgroundSolid.getLocalBounds();
            m_visual.m_text.setOrigin(rect.left + rect.width / 2.f, rect.top + rect.height / 2.f);
            m_visual.m_text.setStyle(sf::Text::Bold);
            m_visual.m_text.setPosition(m_position.x + m_styles[m_state].m_size.x / 2.f,
                                        m_position.y + m_styles[m_state].m_size.y / 2.f);
        } else {
            m_visual.m_text.setOrigin(0.f, 0.f);
            m_visual.m_text.setPosition(m_position + currentStyle.m_textPadding);
        }
    }
}

void GUI_Interface::ApplyBgStyle() {
    TextureManager *textureMgr = m_guiManager->GetSharedContext()->m_textureManager;


    const GUI_Style &currentStyle = m_styles[m_state];
    m_visual.m_backgroundSolid.setSize(currentStyle.m_size);
    m_visual.m_backgroundSolid.setFillColor(currentStyle.m_backgroundColor);
    m_visual.m_backgroundSolid.setPosition(m_position);
    if (currentStyle.m_backgroundImage != "") {
        if (currentStyle.m_backgroundImageFullElement) {
            float intefaceWidth = m_styles[m_state].m_size.x;
            float interfaceHeight = m_styles[m_state].m_size.y;
            float scaleX = intefaceWidth / textureMgr->GetResource(currentStyle.m_backgroundImage)->getSize().x;
            float scaleY = interfaceHeight / textureMgr->GetResource(currentStyle.m_backgroundImage)->getSize().y;
            m_visual.m_backgroundImage.setScale(scaleX, scaleY);
        }
        m_visual.m_backgroundImage.setColor(currentStyle.m_backgroundImageColor);
        m_visual.m_backgroundImage.setTexture(*textureMgr->GetResource(currentStyle.m_backgroundImage));
        m_visual.m_backgroundImage.setPosition(m_position);
    }
}

void GUI_Interface::ApplyGlyphStyle() {
    TextureManager *textureMgr = m_guiManager->GetSharedContext()->m_textureManager;
    const GUI_Style &currentStyle = m_styles[m_state];
    if (currentStyle.m_glyph != "") {
        m_visual.m_glyph.setTexture(*textureMgr->GetResource(currentStyle.m_glyph));
    }
    m_visual.m_glyph.setPosition(m_position + currentStyle.m_glyphPadding);
}


bool GUI_Interface::GetContentRedraw() { return m_contentRedraw; }
bool GUI_Interface::GetControlRedraw() { return m_controlRedraw; }

void GUI_Interface::DefocusTextFields() {
    GUI_Event event;
    event.m_type = GUI_EventType::Release;
    event.m_interface = m_name;
    event.m_element = "";
    for (auto &itr: m_elements) {
        if (itr.second->GetType() != GUI_ElementType::Textfield) { continue; }
        itr.second->SetState(GUI_ElementState::Neutral);
        event.m_element = itr.second->GetName();
        m_guiManager->AddEvent(event);
    }
}
