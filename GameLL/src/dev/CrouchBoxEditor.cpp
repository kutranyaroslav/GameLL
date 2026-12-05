#include "CrouchBoxEditor.h"
#include <algorithm>
#include <cmath>
#include <filesystem>

namespace {
constexpr Direction clockwise[] = {Direction::Right,Direction::RightDown,Direction::Down,Direction::LeftDown,
    Direction::Left,Direction::LeftUp,Direction::Up,Direction::RightUp};
constexpr const char* labels[] = {"Right","Down-right","Down","Down-left","Left","Up-left","Up","Up-right"};
void Fill(sf::RenderTarget& target,sf::FloatRect r,sf::Color color) {
    sf::RectangleShape shape(r.getSize());
    shape.setPosition(r.getPosition()); shape.setFillColor(color); target.draw(shape);
}
}

void CrouchBoxEditor::Close() {
    m_preview.reset(); m_open=false; m_edge=-1;
}

void CrouchBoxEditor::Open(TextureManager& textures, SpriteSheet* source,sf::FloatRect viewport) {
    Close();
    if (viewport.width<=0 || viewport.height<=0) { return; }
    m_open=true;
    m_scale=std::min({1.f,viewport.width/392.f,viewport.height/364.f});
    m_origin={viewport.left+(viewport.width-392*m_scale)/2,viewport.top+(viewport.height-364*m_scale)/2};
    m_direction=0; m_name.clear();
    m_status="Select an entity in Edit entities first.";
    if (!source) { return; }
    m_name=std::filesystem::path(source->SourceFile()).stem().string();
    auto preview=std::make_unique<SpriteSheet>(&textures);
    EntityState pose=EntityState::Idle_Crouch;
    m_status="This sheet has no directional crouch clip.";
    if (!preview->LoadSheet(source->SourceFile(), &pose) || !preview->GenerateCrouchBoxes(m_boxes,m_detected)) { return; }
    m_preview=std::move(preview);
    m_status.clear();
}

sf::FloatRect CrouchBoxEditor::Area(float x,float y,float w,float h) const {
    return {m_origin.x+x*m_scale,m_origin.y+y*m_scale,w*m_scale,h*m_scale};
}
sf::FloatRect CrouchBoxEditor::Frame() const {
    auto size=m_preview->GetSpriteSize();
    float factor=200.f/std::max(size.x,size.y);
    float w=size.x*factor,h=size.y*factor;
    return Area((392-w)/2,45+(200-h)/2,w,h);
}
sf::FloatRect CrouchBoxEditor::Outline() const {
    auto f=Frame();
    const float zoom=f.width/m_preview->GetSpriteSize().x;
    auto r=m_boxes[static_cast<size_t>(clockwise[m_direction])];
    return {f.left+r.left*zoom,f.top+r.top*zoom,r.width*zoom,r.height*zoom};
}
void CrouchBoxEditor::Turn(int step) {
    m_direction=(m_direction+step+8)%8;
    m_preview->SetSpriteDir(clockwise[m_direction]); m_edge=-1;
}
void CrouchBoxEditor::Click(sf::Vector2f p) {
    if (Area(12,318,88,34).contains(p)) { Close(); return; }
    if (!m_preview) { return; }
    if (Area(94,250,45,30).contains(p)) { Turn(-1); return; }
    if (Area(253,250,45,30).contains(p)) { Turn(1); return; }
    if (Area(158,318,222,34).contains(p)) {
        if (m_preview->SaveCrouchBoxes(m_boxes)) { Close(); }
        else { m_status="Save failed. Check sheet write access."; }
        return;
    }
    auto r=Outline();
    if (r.width<=0 || r.height<=0) { return; }
    const float tolerance=6*m_scale;
    if (!sf::FloatRect(r.left-tolerance,r.top-tolerance,r.width+2*tolerance,r.height+2*tolerance).contains(p)) { return; }
    const float distances[]={std::abs(p.x-r.left),std::abs(p.x-r.left-r.width),
        std::abs(p.y-r.top),std::abs(p.y-r.top-r.height)};
    auto nearest=std::min_element(distances,distances+4);
    if (*nearest<=tolerance) { m_edge=int(nearest-distances); }
}
void CrouchBoxEditor::Drag(sf::Vector2f p) {
    if (m_edge<0 || !m_preview) { return; }
    auto size=m_preview->GetSpriteSize(); auto f=Frame();
    int x=std::lround((p.x-f.left)*size.x/f.width),y=std::lround((p.y-f.top)*size.y/f.height);
    auto& r=m_boxes[static_cast<size_t>(clockwise[m_direction])];
    const int right=r.left+r.width,bottom=r.top+r.height;
    switch(m_edge) {
    case 0: r.left=std::clamp(x,0,right-1); r.width=right-r.left; break;
    case 1: r.width=std::clamp(x,r.left+1,size.x)-r.left; break;
    case 2: r.top=std::clamp(y,0,bottom-1); r.height=bottom-r.top; break;
    case 3: r.height=std::clamp(y,r.top+1,size.y)-r.top; break;
    }
}
void CrouchBoxEditor::Release(sf::Vector2f point) { Drag(point); m_edge=-1; }
void CrouchBoxEditor::Update(float seconds) { if (m_preview) { m_preview->Update(sf::seconds(seconds)); } }
void CrouchBoxEditor::Draw(sf::RenderTarget& target,const sf::Font& font) const {
    auto label=[&](sf::FloatRect r,const std::string& value) {
        sf::Text text(value,font,std::max(8u,static_cast<unsigned>(16*m_scale)));
        auto b=text.getLocalBounds(); text.setOrigin(b.left+b.width/2,b.top+b.height/2);
        text.setPosition(r.left+r.width/2,r.top+r.height/2); target.draw(text);
    };
    auto button=[&](sf::FloatRect r,const std::string& text) { Fill(target,r,{55,89,126}); label(r,text); };
    Fill(target,Area(0,0,392,364),{34,39,49});
    label(Area(0,0,392,40),m_name.empty()?"Crouch hitboxes":m_name+"  /  Idle crouch");
    button(Area(12,318,88,34),"Cancel");
    if (!m_preview) { label(Area(0,130,392,44),m_status); return; }
    auto frame=Frame(); Fill(target,frame,{20,24,31});
    auto sprite=*m_preview->GetSprite();
    sprite.setOrigin(0,0); sprite.setPosition(frame.getPosition());
    float zoom=frame.width/m_preview->GetSpriteSize().x;
    sprite.setScale(zoom,zoom); target.draw(sprite);
    auto r=Outline();
    if(r.width>0 && r.height>0) {
        sf::RectangleShape outline(r.getSize()); outline.setPosition(r.getPosition());
        outline.setFillColor(sf::Color::Transparent); outline.setOutlineColor({104,236,178});
        outline.setOutlineThickness(1.5f*m_scale); target.draw(outline);
    }
    button(Area(94,250,45,30),"<"); button(Area(253,250,45,30),">");
    label(Area(139,250,114,30),labels[m_direction]);
    const bool detected=m_detected[static_cast<size_t>(clockwise[m_direction])];
    label(Area(0,282,392,31),!m_status.empty()?m_status:detected?"Drag a green edge to adjust":"Empty direction: previous bounds retained");
    button(Area(158,318,222,34),"Save to "+m_name);
}
