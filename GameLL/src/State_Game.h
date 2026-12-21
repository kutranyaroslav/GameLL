#pragma once
#include "StateManager.h"
#include "SpriteSheet.h"
#include "Anim_Directional.h"
#include "Map.h"
#include "C_Position.h"
#include "S_Weapon.h"


class State_Game : public BaseState {
public:
    State_Game(StateManager *i_stateManager);

    void onCreate() override;

    void onDestroy() override;

    void Activate() override;

    void Deactivate() override;

    void Draw() override;

    bool DrawsScene() const override { return true; }

    // Reticle and weapon HUD, in screen space after post-processing.
    void DrawOverlay() override;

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

    // ---- Weapon controls (bindings in binding_config.cfg) ----
    void Fire(EventDetails *i_details);          // melee, or a shot while aiming; holds the trigger
    void FireStop(EventDetails *i_details);      // releases the trigger (automatic weapons)
    void Reload(EventDetails *i_details);
    void NextWeapon(EventDetails *i_details);
    void WeaponWheel(EventDetails *i_details);
    void WeaponSlot(EventDetails *i_details);    // Game_Weapon1..3 select a firearm, Game_Weapon4 throws

    // Gives every weapon, ammunition and grenades, so each feature can be tried at once.
    void GiveTestKit(EventDetails *i_details);

    // A short line in the middle of the screen ("No grenades", ...).
    void ShowMessage(const sf::String &i_text);

    void DrawMessage(sf::RenderWindow &i_window, Window &i_wind);
    void AimHold(EventDetails *i_details);       // hold-to-aim, as opposed to the T toggle
    void AimRelease(EventDetails *i_details);
    void ToggleControls(EventDetails *i_details);
    void ToggleFlashlight(EventDetails *i_details);
    void ThrowGrenade(EventDetails *i_details);

    bool IsAiming();

private:
    void DrawReticle(sf::RenderWindow &i_window, Window &i_wind, const S_Weapon::HudInfo &info);

    void DrawWeaponHud(sf::RenderWindow &i_window, Window &i_wind, S_Weapon &weapons, const S_Weapon::HudInfo &info);

    void DrawControlsLegend(sf::RenderWindow &i_window, Window &i_wind);

    using Callback = void (State_Game::*)(EventDetails *);
    const std::vector<std::pair<std::string, Callback> > m_weaponCallbacks{
        {"Game_Fire", &State_Game::Fire}, {"Game_FireKey", &State_Game::Fire}, {"Pad_Attack", &State_Game::Fire},
        {"Game_FireStop", &State_Game::FireStop}, {"Game_FireKeyStop", &State_Game::FireStop},
        {"Pad_FireStop", &State_Game::FireStop},
        {"Game_Reload", &State_Game::Reload}, {"Pad_Reload", &State_Game::Reload},
        {"Game_NextWeapon", &State_Game::NextWeapon}, {"Pad_NextWeapon", &State_Game::NextWeapon},
        {"Game_WeaponWheel", &State_Game::WeaponWheel},
        {"Game_Weapon1", &State_Game::WeaponSlot}, {"Game_Weapon2", &State_Game::WeaponSlot},
        {"Game_Weapon3", &State_Game::WeaponSlot}, {"Game_Weapon4", &State_Game::WeaponSlot},
        {"Game_TestKit", &State_Game::GiveTestKit},
        {"Game_AimHold", &State_Game::AimHold}, {"Game_AimRelease", &State_Game::AimRelease},
        {"Game_Controls", &State_Game::ToggleControls},
        {"Game_Flashlight", &State_Game::ToggleFlashlight}, {"Pad_Flashlight", &State_Game::ToggleFlashlight},
        {"Game_Throw", &State_Game::ThrowGrenade}, {"Pad_Throw", &State_Game::ThrowGrenade},
    };
    bool m_showControls = false;
    float m_controlsHint = 6.f; // seconds the "H: controls" hint stays up
    sf::String m_message;
    float m_messageTime = 0.f;  // seconds left on screen
    sf::Font *m_hudFont = nullptr;
    sf::Text m_hudText;
    S_Weapon::HudInfo m_labelInfo;
    sf::Vector2u m_labelSize;
    std::string m_grenadeLabel, m_hintKey;
    int m_grenadeCount = -1;
    float m_barTop = 0.f;
    std::vector<sf::Text> m_legendLabels;
    sf::Text m_hudLabels[5]; // independent glyph caches for persistent labels
    sf::VertexArray m_hudShapes{sf::Triangles};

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
