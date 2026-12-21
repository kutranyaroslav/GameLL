//
// Created by mariakutran on 13.12.2026.
//

#ifndef GAMELL_C_SKELETON_H
#define GAMELL_C_SKELETON_H
#include <array>
#include <memory>
#include <string>
#include <exception>
#include "C_Base.h"
#include "SFML/Graphics.hpp"
#include <openbone/runtime.hpp>
#include "SkeletonManager.h"
#include "SkeletonTypes.h"

class C_Skeleton final: public C_Base {
public:
    C_Skeleton();
    ~C_Skeleton() override;
    void ReadIn(std::stringstream &i_stream) override;
    bool Create(SkeletonManager* i_skeleton);
    //getting the instance instance = skelet
    openbone::Instance* GetInstance() ;
    openbone::Instance* GetInstance(const Facing8& i_facing);
    bool HasDirection(const Facing8& i_facing) const;
    // return the current action a.k.a state
    SkeletonAction GetAction()const{return m_action;}
    void SetAction(const SkeletonAction& i_action) {m_action = i_action;}

    //return the facing8 a.k.a direction
    Facing8 GetFacing()const{ return m_facing; }
    void SetFacing(const Facing8& i_facing) { m_facing = i_facing;}

    const std::string& GetResource()const {
        return m_resourceId;
    }
    const std::string& GetCurrentClip()const {
        return m_currentClip;
    }
    void SetCurrentClip(const std::string & i_clip) {
        m_currentClip = i_clip;
    }
    bool IsActive()const {
        return m_active;
    }
    void SetActive(const bool& i_active) {
        m_active = i_active;
    }
    bool IsMirrored()const {
        return m_mirror;
    }
    void SetMirrored(const bool& i_mirror) {
        m_mirror = i_mirror;
    }
    float GetScale()const {
        return m_scale;
    }
    sf::Vector2f GetAnchor() const {
        return m_anchorRig;
    }
    sf::Vector2f GetOffset()const {
        return m_offsetPixels;
    }

    float GetAimAngle()const { return m_aimAngle;}
    void SetAimAngle(const float& i_angle){m_aimAngle = i_angle;}

    float GetRecoil()const{return m_recoil;}
    void AddRecoil(const float& i_number) { m_recoil += i_number;}
    void SetRecoil(const float& i_number) { m_recoil = i_number;}

    float GetAimMax()const { return m_aimMaxDegrees; }
    float GetAimMin() const {return m_aimMinDegrees; }
    float GetAimSmoothing()const {return m_aimSmoothing;}

    SkeletonResource* GetActiveResource() const;

    bool GetBoneWorldPosition(const std::string& i_name,
    const sf::Vector2f& i_origin,
    sf::Vector2f& i_position) const;

    sf::Vector2f RigToWorld(sf::Vector2f i_origin, sf::Vector2f i_point) const;
private:
    std::string m_resourceId;
    std::string m_skin = "default";
    SkeletonManager* m_skeletonManager = nullptr;

    struct DirectionInstance {
        std::string resourceId;

        std::unique_ptr<openbone::Instance> instance;
    };

    std::array<DirectionInstance, 8> m_instances;

    Facing8 m_facing = Facing8::E;
    sf::Vector2f  m_offsetPixels{0.f, -18.f};
    sf::Vector2f m_anchorRig{0.f,0.f};

    SkeletonAction m_action = SkeletonAction::Idle;
    std::string m_currentClip = "";
    bool m_active = false;
    bool m_mirror = false;
    float m_scale = 1.f;


    float m_aimAngle = 0.f;
    float m_aimMinDegrees = -70.f;
    float m_aimMaxDegrees = 70.f;
    float m_aimSmoothing = 12.f;
    float m_recoil =0.f;





};



#endif //GAMELL_C_SKELETON_H
