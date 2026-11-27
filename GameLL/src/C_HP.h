//
// Created by mariakutran on 27.11.2026.
//

#ifndef GAMELL_C_HP_H
#define GAMELL_C_HP_H
#include "C_Base.h"

class C_HP:public C_Base {
public:
    C_HP():C_Base(Component::HP){}
    void ReadIn(std::stringstream &i_stream) override;
    void SetHealth(const float& i_amount);
    float GetHealth();
private:
    float m_health = 0.1f;

};

inline void C_HP::ReadIn(std::stringstream &i_stream) {
}

inline void C_HP::SetHealth(const float &i_amount) {
    m_health = i_amount;
    if (m_health > 1) {m_health = 1;}
    if (m_health < 0) {m_health = 0;}
}

inline float C_HP::GetHealth() {
    return m_health;
}


#endif //GAMELL_C_HP_H
