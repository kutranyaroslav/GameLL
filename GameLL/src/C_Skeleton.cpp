//
// Created by mariakutran on 13.12.2026.
//

#include "C_Skeleton.h"


C_Skeleton::C_Skeleton():C_Base(Component::Skeleton) {}


C_Skeleton::~C_Skeleton(){
   for (auto& slot: m_instances) {
       slot.instance.reset();
       if (m_skeletonManager && !slot.resourceId.empty()) {
           m_skeletonManager->ReleaseResource(slot.resourceId);
       }
   }
}


void C_Skeleton::ReadIn(std::stringstream &i_stream) {
    i_stream >> m_resourceId
          >> m_scale
          >> m_offsetPixels.x
          >> m_offsetPixels.y
          >> m_anchorRig.x
          >> m_anchorRig.y
          >> m_skin
          >> m_aimMinDegrees
          >> m_aimMaxDegrees
          >> m_aimSmoothing;
    
}

bool C_Skeleton::Create(SkeletonManager *i_skeleton) {
    if (!i_skeleton || m_resourceId.empty()) {
        return false;
    }

    if (m_skeletonManager) {
        return false;
    }
    m_skeletonManager = i_skeleton;
    bool loaded = false;
    for (std::size_t i = 0; i< m_instances.size(); i++) {
        auto& slot = m_instances[i];
        const std::string resourceId = m_resourceId + "_"
        + SkeletonDirectionNames[i];
        if (!m_skeletonManager->RequireResource(resourceId)) {
            continue;
        }

        try {
            auto* resource = m_skeletonManager->GetResource(resourceId);
            if (!resource || !resource->document) {
                m_skeletonManager->ReleaseResource(resourceId);
                continue;
            }
            auto instance = std::make_unique<openbone::Instance>(resource->document);
            if (!m_skin.empty()) {
                instance->skeleton->setSkin(m_skin);
            }
            slot.resourceId = resourceId;;
            slot.instance = std::move(instance);
            loaded = true;

        }catch (const std::exception& e) {
            m_skeletonManager->ReleaseResource(resourceId);

        }


    }
    if (!loaded) {
        m_skeletonManager = nullptr;
    }
    return loaded;

}


openbone::Instance* C_Skeleton::GetInstance() {
    return GetInstance(m_facing);
}
openbone::Instance* C_Skeleton::GetInstance(const Facing8& i_facing) {
    const auto index = static_cast<std::size_t>(i_facing);
    if (index >= m_instances.size()){return nullptr;}
    return m_instances[index].instance.get();

}

bool C_Skeleton::HasDirection(const Facing8 &i_facing) const {
    const auto index = static_cast<std::size_t>(i_facing);
    if (index >= m_instances.size()){return false;}
    return m_instances[index].instance != nullptr;
}
SkeletonResource* C_Skeleton::GetActiveResource() const {
    if (!m_active || !m_skeletonManager) {
        return nullptr;
    }
    return m_skeletonManager->GetResource(
        m_instances[static_cast<std::size_t>(m_facing)].resourceId
    );
}

bool C_Skeleton::GetBoneWorldPosition(
    const std::string& i_name,
    const sf::Vector2f& i_origin,
    sf::Vector2f& i_position
) const {

    const auto index = static_cast<std::size_t>(m_facing);

    if (index >= m_instances.size()) {
        return false;
    }

    const auto* instance = m_instances[index].instance.get();

    if (!instance || !instance->skeleton) {
        return false;
    }

    const auto* bone = instance->skeleton->findBone(i_name);

    if (!bone) {
        return false;
    }

    const sf::Vector2f bonePosition(
        static_cast<float>(bone->world.x),
        static_cast<float>(bone->world.y)
    );

    i_position = RigToWorld( i_origin, bonePosition);

    return true;
}

sf::Vector2f C_Skeleton::RigToWorld(
    sf::Vector2f i_origin,
    sf::Vector2f i_point
) const {

    i_point -= GetAnchor();

    if (IsMirrored()) {
        i_point.x = -i_point.x;
    }

    i_point.y = -i_point.y;

    return i_origin + GetOffset() + i_point * GetScale();
}
