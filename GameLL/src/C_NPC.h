//
// Created by mariakutran on 01.12.2026.
//

#ifndef GAMELL_C_NPC_H
#define GAMELL_C_NPC_H
#include "C_Base.h"

class C_NPC : public C_Base {
public:
    C_NPC() : C_Base(Component::NPC) {
    }

    void ReadIn(std::stringstream &i_stream) override;

private:
};


#endif //GAMELL_C_NPC_H
