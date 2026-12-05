//
// Created by mariakutran on 27.11.2026.
//

#ifndef GAMELL_C_HP_H
#define GAMELL_C_HP_H
#include "C_Base.h"
#include "SFML/Graphics.hpp"

class C_HP : public C_Base {
public:
    C_HP() : C_Base(Component::HP) {
        m_healthBar.setSize(sf::Vector2f(100, 10));
        m_healthBar.setFillColor(sf::Color::Green);
    }

    void ReadIn(std::stringstream &i_stream) override;

    void SetHealth(const int &i_amount);

    float GetHealth();

    sf::RectangleShape *GetHealthBar();

private:
    float m_health = 100;
    sf::RectangleShape m_healthBar;
};

inline void C_HP::ReadIn(std::stringstream &i_stream) {
}

inline void C_HP::SetHealth(const int &i_amount) {
    m_health = i_amount;
    if (m_health > 100) { m_health = 100; }
    if (m_health < 0) { m_health = 0; }
}

inline float C_HP::GetHealth() {
    return m_health;
}

inline sf::RectangleShape *C_HP::GetHealthBar() {
    return &m_healthBar;
}


#endif //GAMELL_C_HP_H
