#pragma once
#include "StateManager.h"
#include "SpriteSheet.h"
#include "Anim_Directional.h"
#include "Map.h"
#include "C_Position.h"


class State_Game : public BaseState {
public:
    State_Game(StateManager *i_stateManager);

    void onCreate() override;

    void onDestroy() override;

    void Activate() override;

    void Deactivate() override;

    void Draw() override;

    bool DrawsScene() const override { return true; }

    void Update(const sf::Time &i_time) override;

    void MainMenu(EventDetails *i_details);

    void Pause(EventDetails *i_details);

    void OpenFieldTerminal(EventDetails *i_details);

    void Move(EventDetails *i_details);

    void Stop(EventDetails *i_details);

    //temp for testing
    void TempAttack(EventDetails *i_details);

    void TempCrouch(EventDetails *i_details);

    void TempTargeting(EventDetails *i_details);

private:
    void UpdateCamera();

    void UpdateMovementInput();

    sf::Texture m_texture;
    sf::Sprite m_sprite;
    sf::Vector2f m_increment;
    TextureManager m_textureMgr;
    Anim_Directional m_anim;
    SpriteSheet m_spriteSheet;
    //debug
    int once = 0;
    int m_player;
    bool m_moveLeft = false;
    bool m_moveRight = false;
    bool m_moveUp = false;
    bool m_moveDown = false;
};
