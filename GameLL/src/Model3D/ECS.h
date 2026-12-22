#pragma once
#include "Animation.h"
#include "S_Base.h"
namespace model3d {
class Manager {
    std::unordered_map<std::string, std::weak_ptr<const Resource>> cache;

  public:
    Asset get(const std::string &path);
};
} // namespace model3d
class C_Model3D final : public C_Base {
  public:
    C_Model3D() : C_Base(Component::Model3D) {}
    model3d::Style style;
    std::unique_ptr<model3d::Instance> pose;
    std::string file, equipped;
    std::unordered_map<std::string, std::string> weapons;
    std::unique_ptr<model3d::Pose> weaponPose;
    void equip(model3d::Manager &manager, const std::string &item);
    bool point(const std::string &name, sf::Vector2f &local) const;
    std::unordered_map<std::string, std::string> clips, aliases;
    std::string preview;
    int clip(const std::string &semantic) const;
    int node(const std::string &name) const;
    float shadow = .52f;
    bool debug = false;
    void debugDraw(sf::RenderTarget &target, sf::Vector2f anchor) const;
    bool enabled = true;
    std::string loadError, fallbackReason, appearance = "pending";
    void ReadIn(std::stringstream &stream) override;
    bool open(model3d::Manager &manager, const std::string &name);
    std::vector<model3d::Draw> draws() const;
};
class S_Model3DAnimation final : public S_Base {
  public:
    model3d::Manager models;
    float updateMs = 0.f;
    std::function<bool(EntityId, const std::string &, sf::Vector2f &)> legacyAttachment;
    bool TryGetAttachmentWorldPosition(EntityId id, const std::string &name, sf::Vector2f &out) const;
    void prepareShot(EntityId id, const std::string &item, sf::Vector2f aim);
    explicit S_Model3DAnimation(SystemManager *manager);
    void Update(float dt) override;
    void Notify(const Message &) override {}
    void HandleEvent(const EntityId &, const EntityEvent &) override {}
    void LoadMaterial(const std::string &) override {}
    void LoadMaterials() override {}
};
