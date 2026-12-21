//
// Created by mariakutran on 17.12.2026.
//

#include "S_SkeletonAnimation.h"
#include "C_State.h"
#include "C_Movable.h"
#include "C_Skeleton.h"
S_SkeletonAnimation::S_SkeletonAnimation(SystemManager* i_systemMgr):
S_Base(System::SkeletonAnimation, i_systemMgr), m_clip(BuildOperativeClipMap()) {
        Bitmask requirements;
        requirements.turnOnBit(static_cast<unsigned>(Component::Skeleton));
        requirements.turnOnBit(static_cast<unsigned>(Component::Position));
        requirements.turnOnBit(static_cast<unsigned>(Component::Movable));
        requirements.turnOnBit(static_cast<unsigned>(Component::State));
        m_requiredComponents.push_back(requirements);
}

void S_SkeletonAnimation::HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) {
}

void S_SkeletonAnimation::Update(float i_dT) {
        for (auto& entity: m_entities) {
                UpdateEntity(entity, i_dT);
        }
}
void S_SkeletonAnimation::UpdateEntity(const EntityId& i_entity, float i_dT) {
        C_Skeleton* skeleton = m_systemMgr->GetEntityManager()->GetComponent<C_Skeleton>(i_entity,
                Component::Skeleton);
        if (!skeleton){ return; }
        const auto action = ReadAction(i_entity);
        const auto facing = ReadFacing(i_entity);

        auto* instance = skeleton->GetInstance(facing);
        const auto* clip = m_clip.Find(action, facing);
        if (!instance || !clip ||
        !instance->doc->findAnimation(clip->clipName)) {
                skeleton->SetActive(false);
                skeleton->SetCurrentClip("");
                return;
        }
        const bool animationChanged = skeleton->GetCurrentClip()  != clip->clipName
        || skeleton->GetFacing() != facing ;
        skeleton->SetFacing(facing);
        skeleton->SetAction(action);
        skeleton->SetMirrored(clip->mirrorX);
        if (animationChanged) {
                instance->play(clip->clipName, clip->loop);
                skeleton->SetCurrentClip(clip->clipName);
        }

        skeleton->SetActive(true);
        //moved the animation on +i_dt
        instance->advance(i_dT);


}

void S_SkeletonAnimation::Notify(const Message &i_message) {
}

void S_SkeletonAnimation::LoadMaterial(const std::string &i_materialName) {
}

void S_SkeletonAnimation::LoadMaterials() {
}



SkeletonAction S_SkeletonAnimation::ReadAction(const EntityId &i_entity) const {
        auto* state = m_systemMgr->GetEntityManager()
       ->GetComponent<C_State>(i_entity, Component::State);

        if (!state) {
                return SkeletonAction::Unsupported;
        }
        EntityState entityState = state->GetState();
        switch (entityState) {
                case EntityState::Idle:
                        return SkeletonAction::Idle;

                case EntityState::Walking:
                        return SkeletonAction::Walk;

                case EntityState::Run:
                        return SkeletonAction::Run;
                case EntityState::Targeting:
                        return SkeletonAction::AimIdle;

                case EntityState::Targeting_Run:
                        return SkeletonAction::AimRun;

                case EntityState::Attack_Gun:
                        return SkeletonAction::Shoot;

                case EntityState::Reload:
                        return SkeletonAction::Reload;
                case EntityState::Hurt:
                        return SkeletonAction::Hurt;

                case EntityState::Dying:
                        return SkeletonAction::Death;

                default:
                        return SkeletonAction::Unsupported;
        }
}





Facing8 S_SkeletonAnimation::ReadFacing(const EntityId &i_entity) const {
        auto * mov = m_systemMgr->GetEntityManager()->
        GetComponent<C_Movable>(i_entity, Component::Movable);
        if (!mov) {return Facing8::E;}

        return (Facing8)mov->GetDirection();
}

void S_SkeletonAnimation::ApplyAim(const EntityId &i_entity, C_Skeleton &i_skeleton, float i_dt) {
}

void S_SkeletonAnimation::ApplyRecoil(const EntityId &i_entity, float i_dt) {
}


