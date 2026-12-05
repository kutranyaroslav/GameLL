#pragma once
#include "C_Base.h"
#include "SFML/Graphics.hpp"
#include  "Directions.h"
#include <array>

enum class Origin { Top_Left, Abs_Center, Mid_Bottom, Mid_Right };

class C_Collidable : public C_Base {
public:
    C_Collidable();

    void ReadIn(std::stringstream &i_stream) override;

    void CollideOnX();

    void CollideOnY();

    void ResetCollisionFlags();

    void SetSize(const sf::Vector2f &i_vec);

    void SetPosition(const sf::Vector2f &i_vec);

    sf::FloatRect &GetCollidable();

    sf::FloatRect &GetInitialCollidable();

    void SetCollidable(const sf::FloatRect &i_AABB);

    void SetCrouchPose(const sf::Sprite *sprite, Direction direction, const sf::IntRect *sheetBox = nullptr);

private:
    std::array<sf::FloatRect, 8> m_crouchFrames{};
    sf::FloatRect m_crouchLocal;
    bool m_hasCrouchFrames = false;
    bool m_usingCrouchFrame = false;
    sf::FloatRect m_AABB;
    sf::FloatRect m_AABBinitial;
    sf::Vector2f m_offset;
    Origin m_origin;
    bool m_collidingOnX;
    bool m_collidingOnY;
};
