#include "GUI_Element.h"
#include "GUI_Manager.h"
#include <algorithm>
#include <cmath>

GUI_Element::GUI_Element(const std::string &i_name, const GUI_ElementType &i_type, GUI_Interface *i_owner)
    : m_name(i_name), m_type(i_type), m_owner(i_owner), m_state(GUI_ElementState::Neutral),
      m_needsRedraw(false), m_active(true), m_isControl(false), m_scale(1.0f) {
}

GUI_Element::~GUI_Element() { ReleaseResources(); }

void GUI_Element::SetScale(const float &i_scale) {
    m_scale = i_scale;
    SetRedraw(true);
}

float GUI_Element::GetScale() {
    return m_scale;
}

void GUI_Element::SetName(const std::string &i_name) {
    m_name = i_name;
}

std::string &GUI_Element::GetName() { return m_name; }
void GUI_Element::SetOwner(GUI_Interface *i_owner) { m_owner = i_owner; }
GUI_Interface *GUI_Element::GetOwner() { return m_owner; }

void GUI_Element::SetRedraw(const bool &i_redraw) {
    m_needsRedraw = i_redraw;
}

void GUI_Element::SetState(const GUI_ElementState &i_state) {
    if (i_state == m_state) { return; }
    m_state = i_state;
    SetRedraw(true);
}

GUI_ElementState &GUI_Element::GetState() { return m_state; }
GUI_ElementType &GUI_Element::GetType() { return m_type; }

void GUI_Element::SetPosition(const sf::Vector2f &i_pos) {
    m_position = i_pos;
    if (m_owner == nullptr) { return; }
    const auto &padding = m_owner->GetPadding();
    if (m_position.x < padding.x) { m_position.x = padding.x; }
    if (m_position.y < padding.y) { m_position.y = padding.y; }
    SetRedraw(true);
}

sf::Vector2f &GUI_Element::GetPosition() { return m_position; }

void GUI_Element::SetPositionPercent(const sf::Vector2f &i_percent) {
    m_positionPercent = i_percent;
}

sf::Vector2f &GUI_Element::GetMargin() { return m_styles[m_state].m_margin; }

sf::Vector2f GUI_Element::GetGlobalPosition() {
    sf::Vector2f position = GetPosition();
    if (m_owner == nullptr) { return position; }
    position += m_owner->GetGlobalPosition();
    if (IsControl()) { return position; }
    position.x -= m_owner->m_scrollHorizontal;
    position.y -= m_owner->m_scrollVertical;
    return position;
}

sf::RectangleShape &GUI_Element::GetSlider() {
    return m_slider;
}

void GUI_Element::SetContentSize(sf::Vector2f &i_size) { m_styles.at(m_state).m_size = i_size; }

void GUI_Element::SetSize(const sf::Vector2f &i_size) {
    m_styles[GUI_ElementState::Clicked].m_size = i_size;
    m_styles[GUI_ElementState::Focused].m_size = i_size;
    m_styles[GUI_ElementState::Neutral].m_size = i_size;
}

unsigned int GUI_Element::ScaleTextSize(unsigned int i_base) const {
    const float scale = (m_scale > 0.f ? m_scale : 1.f);
    const long scaled = std::lround(static_cast<float>(i_base) * scale);
    // setCharacterSize(0) draws nothing, so a shrink must never erase the text.
    return (scaled > 1 ? static_cast<unsigned int>(scaled) : 1u);
}

void GUI_Element::SetTextSize(const unsigned int &i_size) {
    // i_size is the authored size, same convention as UpdateStyle.
    const unsigned int scaled = ScaleTextSize(i_size);
    m_styles[GUI_ElementState::Clicked].m_baseTextSize = i_size;
    m_styles[GUI_ElementState::Focused].m_baseTextSize = i_size;
    m_styles[GUI_ElementState::Neutral].m_baseTextSize = i_size;
    m_styles[GUI_ElementState::Clicked].m_textSize = scaled;
    m_styles[GUI_ElementState::Focused].m_textSize = scaled;
    m_styles[GUI_ElementState::Neutral].m_textSize = scaled;
}

void GUI_Element::SetWorkArea(float i_area) {
    m_workArea = i_area;
}

sf::Vector2f &GUI_Element::GetSize() {
    return m_styles.at(m_state).m_size;
}

sf::Vector2i GUI_Element::GetBgImageSize() {
    return m_visual.m_backgroundImage.getTextureRect().getSize();
}

void GUI_Element::SetActive(const bool &i_active) {
    if (i_active != m_active) {
        m_active = i_active;
        SetRedraw(true);
    }
}

const bool &GUI_Element::GetActive() const { return m_active; }

void GUI_Element::SetText(const std::string &i_string) {
    if (m_visual.m_text.getString() == sf::String(i_string)) { return; }
    m_visual.m_text.setString(i_string);
    SetRedraw(true);
}

void GUI_Element::SetUnicodeText(const sf::String &text) {
    if (m_visual.m_text.getString() == text) { return; }
    m_visual.m_text.setString(text);
    SetRedraw(true);
}

void GUI_Element::SetBackgroundImage(const std::string &i_texture) {
    for (auto &entry: m_styles) {
        auto &texture = entry.second.m_backgroundImage;
        if (texture == i_texture) { continue; }
        RequireTexture(i_texture);
        ReleaseTexture(texture);
        texture = i_texture;
    }
    SetRedraw(true);
}

bool GUI_Element::GerRedraw() { return m_needsRedraw; }
std::string GUI_Element::GetText() const { return m_visual.m_text.getString().toAnsiString(); }
const bool GUI_Element::IsControl() { return m_isControl; }

bool GUI_Element::IsInside(const sf::Vector2f &i_point) {
    sf::Vector2f position = GetGlobalPosition();
    return (i_point.x >= position.x && i_point.y >= position.y &&
            i_point.x <= position.x + m_styles.at(m_state).m_size.x &&
            i_point.y <= position.y + m_styles.at(m_state).m_size.y);
}

void GUI_Element::ReleaseResources() {
    for (auto &itr: m_styles) {
        ReleaseTexture(itr.second.m_backgroundImage);
        ReleaseTexture(itr.second.m_glyph);
        ReleaseFont(itr.second.m_textFont);
    }
}

void GUI_Element::ReleaseTexture(const std::string &i_name) {
    if (i_name == "" || m_owner == nullptr) { return; }
    m_owner->GetGuiManager()->GetSharedContext()->m_textureManager->ReleaseResource(i_name);
}

void GUI_Element::RequireTexture(const std::string &i_name) {
    if (i_name == "" || m_owner == nullptr) { return; }
    m_owner->GetGuiManager()->GetSharedContext()->m_textureManager->RequireResource(i_name);
}

void GUI_Element::ReleaseFont(const std::string &i_name) {
    if (i_name == "" || m_owner == nullptr) { return; }
    m_owner->GetGuiManager()->GetSharedContext()->m_fontManager->ReleaseResource(i_name);
}

void GUI_Element::RequireFont(const std::string &i_name) {
    if (i_name == "" || m_owner == nullptr) { return; }
    m_owner->GetGuiManager()->GetSharedContext()->m_fontManager->RequireResource(i_name);
}


sf::Vector2f GUI_Element::GetStyleReference() {
    return (m_owner ? m_owner->GetSize() : sf::Vector2f(0.f, 0.f));
}

void GUI_Element::OnResize(const sf::Vector2f &i_scale) {
    float newScale = std::min(i_scale.x, i_scale.y);
    float delta = newScale / m_scale;
    m_scale = newScale;
    // An axis authored as a percentage is re-resolved against the current
    // reference; one authored in pixels is scaled. Resolving a percentage once at
    // load and then scaling it applies the window size twice.
    const sf::Vector2f reference = GetStyleReference();
    for (GUI_ElementState state: {
             GUI_ElementState::Neutral,
             GUI_ElementState::Focused, GUI_ElementState::Clicked
         }) {
        GUI_Style &style = m_styles[state];
        if (style.m_sizePercent.x >= 0.f && reference.x > 0.f) {
            style.m_size.x = reference.x * (style.m_sizePercent.x / 100.f);
        } else { style.m_size.x *= delta; }
        if (style.m_sizePercent.y >= 0.f && reference.y > 0.f) {
            style.m_size.y = reference.y * (style.m_sizePercent.y / 100.f);
        } else { style.m_size.y *= delta; }
    }
    // m_textSize is an unsigned int, so it is recomputed from the authored size
    // rather than scaled repeatedly. m_scale was updated above.
    m_styles[GUI_ElementState::Clicked].m_textSize =
            ScaleTextSize(m_styles[GUI_ElementState::Clicked].m_baseTextSize);
    m_styles[GUI_ElementState::Focused].m_textSize =
            ScaleTextSize(m_styles[GUI_ElementState::Focused].m_baseTextSize);
    m_styles[GUI_ElementState::Neutral].m_textSize =
            ScaleTextSize(m_styles[GUI_ElementState::Neutral].m_baseTextSize);
    m_styles[GUI_ElementState::Clicked].m_margin *= delta;
    m_styles[GUI_ElementState::Focused].m_margin *= delta;
    m_styles[GUI_ElementState::Neutral].m_margin *= delta;
    // GUI_Scrollbar sizes its slider from m_elementSize.
    m_styles[GUI_ElementState::Clicked].m_elementSize *= delta;
    m_styles[GUI_ElementState::Focused].m_elementSize *= delta;
    m_styles[GUI_ElementState::Neutral].m_elementSize *= delta;
    m_styles[GUI_ElementState::Clicked].m_textPadding *= delta;
    m_styles[GUI_ElementState::Focused].m_textPadding *= delta;
    m_styles[GUI_ElementState::Neutral].m_textPadding *= delta;
    m_styles[GUI_ElementState::Clicked].m_glyphPadding *= delta;
    m_styles[GUI_ElementState::Focused].m_glyphPadding *= delta;
    m_styles[GUI_ElementState::Neutral].m_glyphPadding *= delta;
    // Same rule as the size axes: a position authored as a percentage is
    // re-resolved against the current reference, an absolute one is scaled.
    if (m_positionPercent.x >= 0.f && reference.x > 0.f) {
        m_position.x = reference.x * (m_positionPercent.x / 100.f);
    } else { m_position.x *= delta; }
    if (m_positionPercent.y >= 0.f && reference.y > 0.f) {
        m_position.y = reference.y * (m_positionPercent.y / 100.f);
    } else { m_position.y *= delta; }
    SetRedraw(true);
}

void GUI_Element::UpdateStyle(const GUI_ElementState &i_state, const GUI_Style &i_style) {
    if (i_style.m_backgroundImage != m_styles[i_state].m_backgroundImage) {
        ReleaseTexture(m_styles[i_state].m_backgroundImage);
        RequireTexture(i_style.m_backgroundImage);
    }
    if (i_style.m_glyph != m_styles[i_state].m_glyph) {
        ReleaseTexture(m_styles[i_state].m_glyph);
        RequireTexture(i_style.m_glyph);
    }
    if (i_style.m_textFont != m_styles[i_state].m_textFont) {
        ReleaseFont(m_styles[i_state].m_textFont);
        RequireFont(i_style.m_textFont);
    }
    m_styles[i_state] = i_style;
    // i_style carries the authored size straight from the .style file: keep it as
    // the base and derive the live size from it at the current scale.
    m_styles[i_state].m_baseTextSize = i_style.m_textSize;
    m_styles[i_state].m_textSize = ScaleTextSize(i_style.m_textSize);
    if (i_state == m_state) {
        SetRedraw(true);
        ApplyStyle();
    }
}


void GUI_Element::ApplyStyle() {
    ApplyBgStyle();
    ApplyTextStyle();
    ApplyGlyphStyle();

    if (IsControl()) {
        m_owner->AdjustContentSize();
    }
}

void GUI_Element::ApplyTextStyle() {
    FontManager *fonts = m_owner->GetGuiManager()->GetSharedContext()->m_fontManager;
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
            m_visual.m_text.setPosition((m_position.x + m_styles[m_state].m_size.x / 2.f),
                                        (m_position.y + m_styles[m_state].m_size.y / 2.f));
        } else {
            m_visual.m_text.setOrigin(0.f, 0.f);
            m_visual.m_text.setPosition((m_position + currentStyle.m_textPadding));
        }
    }
}

SharedContext *GUI_Element::GetContext() {
    return m_context;
}

void GUI_Element::ApplyBgStyle() {
    TextureManager *textureMgr = m_owner->GetGuiManager()->GetSharedContext()->m_textureManager;


    const GUI_Style &currentStyle = m_styles[m_state];
    m_visual.m_backgroundSolid.setSize(currentStyle.m_size);
    m_visual.m_backgroundSolid.setFillColor(currentStyle.m_backgroundColor);
    m_visual.m_backgroundSolid.setPosition(m_position);
    m_visual.m_backgroundSolid.getFillColor();

    if (currentStyle.m_backgroundImage != "") {
        if (currentStyle.m_backgroundImageFullElement) {
            float intefaceWidth = m_styles[m_state].m_size.x;
            float interfaceHeight = m_styles[m_state].m_size.y;
            float scaleX = intefaceWidth / textureMgr->GetResource
                           (currentStyle.m_backgroundImage)->getSize().x;
            float scaleY = interfaceHeight / textureMgr->GetResource
                           (currentStyle.m_backgroundImage)->getSize().y;
            m_visual.m_backgroundImage.setScale(scaleX, scaleY);
        }
        m_visual.m_backgroundImage.setColor(currentStyle.m_backgroundImageColor);
        m_visual.m_backgroundImage.setTexture(*textureMgr->GetResource(currentStyle.m_backgroundImage));
        m_visual.m_backgroundImage.setPosition(m_position);
        //sets the size to gui_tileset appropriate to the size of the texture made in shitty way may cause the problem in the future
    }
}

void GUI_Element::ApplyGlyphStyle() {
    TextureManager *textureMgr = m_owner->GetGuiManager()->GetSharedContext()->m_textureManager;
    const GUI_Style &currentStyle = m_styles[m_state];
    if (currentStyle.m_glyph != "") {
        m_visual.m_glyph.setTexture(*textureMgr->GetResource(currentStyle.m_glyph));
    }
    m_visual.m_glyph.setPosition((m_position + currentStyle.m_glyphPadding));
}


void GUI_Element::SetWorld(World *i_world) {
    m_world = i_world;
}

World *GUI_Element::GetWorld() {
    return m_world;
}

void GUI_Element::SetWindow(Window *i_wind) {
    m_wind = i_wind;
}

Window *GUI_Element::GetWindow() {
    return m_wind;
}

void GUI_Element::SetTextureManager(TextureManager *i_textureManager) {
    m_textureManager = i_textureManager;
}

TextureManager *GUI_Element::GetTextureManager() {
    return m_textureManager;
}

void GUI_Element::SetZoomLevel() {
    m_zoomLevel = 1.f;
    sf::Vector2f size = GetSize();
    m_view.setSize(size);
    m_view.setCenter(size.x * 0.5f, size.y * 0.5f);
}

float GUI_Element::GetZoomLevel() {
    return m_zoomLevel;
}

void GUI_Element::SetLayer(const int &i_layer) {
    m_layerIndex = i_layer;
}

int GUI_Element::GetLayer() {
    return m_layerIndex;
}

void GUI_Element::SetContext(SharedContext *i_context) {
    m_context = i_context;
}
