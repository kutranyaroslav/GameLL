//
// Created by mariakutran on 24.11.2026.
//

#ifndef GAMELL_ANIM_DIRECTIONROWS_H
#define GAMELL_ANIM_DIRECTIONROWS_H
#include "Anim_Directional.h"
#include "Directions.h"

class Anim_DirectionRows : public Anim_Directional {
public:
    void ReadIn(std::stringstream &i_stream) override;

    void CropSprite() override;
};


#endif //GAMELL_ANIM_DIRECTIONROWS_H
