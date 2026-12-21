//
// Created by mariakutran on 17.12.2026.
//

#ifndef HUMANOID_E_OBONE_S_SKELETONANIMATION_H
#define HUMANOID_E_OBONE_S_SKELETONANIMATION_H
#include "S_Base.h"
#include "EntityManagerNew.h"
#include "SkeletonTypes.h"
#include "C_Skeleton.h"
#include "SkeletonClipMap.h"

class S_SkeletonAnimation:public S_Base {
    public:
    S_SkeletonAnimation(SystemManager* i_systemMgr);
    void HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) override;

    void Update(float i_dT) override;

    void Notify(const Message &i_message) override;

    void LoadMaterial(const std::string &i_materialName) override;

    void LoadMaterials() override;

private:
    void UpdateEntity(const EntityId& i_entity, float i_dt);
    SkeletonAction ReadAction(const EntityId& i_entity)const;
    Facing8 ReadFacing(const EntityId& i_entity)const ;
    void ApplyAim(const EntityId& i_entity,C_Skeleton& i_skeleton, float i_dt);
    void ApplyRecoil(const EntityId& i_entity, float i_dt);


    SkeletonClipMap m_clip;
};


#endif //HUMANOID_E_OBONE_S_SKELETONANIMATION_H
