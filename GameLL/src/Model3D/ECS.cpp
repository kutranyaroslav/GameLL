#ifdef GAMELL_ENABLE_3D
#include "ECS.h"
#include "Utilitites.h"
#include "C_Movable.h"
#include "C_Weapon.h"
#include "StateManager.h"
#include "ItemManager.h"
#include <iostream>
#include <filesystem>
#include <SFML/System/Clock.hpp>
model3d::Asset model3d::Manager::get(const std::string &path) {
    std::string name = (std::filesystem::path(Utils::GetWorkingDirectory()) / "Assets" / "Models" / path)
                           .lexically_normal()
                           .string();
    auto &weak = cache[name];
    if (auto existing = weak.lock())
        return existing;
    auto asset = load(name);
    for (auto &warning : asset->warnings)
        std::cerr << path << ": " << warning << "\n";
    weak = asset;
    return asset;
}
void C_Model3D::ReadIn(std::stringstream &stream) {
    stream >> file >> style.scale >> style.offset.x >> style.offset.y >> style.rotation;
    std::string token;
    while (stream >> token) {
        auto split = token.find('=');
        if (split == std::string::npos)
            continue;
        auto key = token.substr(0, split), value = token.substr(split + 1);
        float number;
        if (std::istringstream(value) >> number && std::isfinite(number)) {
            if (key == "pitch")
                style.pitch = std::clamp(number, 5.f, 85.f);
            if (key == "resolution")
                style.resolution = unsigned(std::clamp(number, 64.f, 512.f));
            if (key == "ambient")
                style.ambient = std::clamp(number, 0.f, 2.f);
            if (key == "shadow")
                shadow = std::clamp(number, 0.f, 2.f);
            if (key == "smooth")
                style.smooth = number != 0;
            if (key == "dither")
                style.dither = number != 0;
        }
        if (key.rfind("weapon.", 0) == 0)
            weapons[key.substr(7)] = value;
        if (key.rfind("clip.", 0) == 0)
            clips[key.substr(5)] = value;
        if (key.rfind("bone.", 0) == 0)
            aliases[key.substr(5)] = value;
    }
    if (!(style.scale > 0))
        style.scale = 32;
}
bool C_Model3D::open(model3d::Manager &manager, const std::string &name) {
    try {
        auto next = std::make_unique<model3d::Instance>(manager.get(name));
        file = name;
        loadError.clear();
        pose = std::move(next);
        preview.clear();
        equipped.clear();
        weaponPose.reset();
        return true;
    } catch (const std::exception &e) {
        loadError = e.what();
        std::cerr << "Model3D " << name << ": " << e.what() << "\n";
        return false;
    }
}
std::vector<model3d::Draw> C_Model3D::draws() const {
    if (!pose || !enabled)
        return {};
    glm::mat4 root = glm::rotate(glm::mat4(1), pose->yaw + glm::radians(style.rotation), glm::vec3(0, 1, 0));
    std::vector<model3d::Draw> result{{*pose, root}};
    int socket = node("weapon_socket");
    if (weaponPose && socket >= 0)
        result.push_back({*weaponPose, root * pose->global[socket]});
    return result;
}
void C_Model3D::equip(model3d::Manager &manager, const std::string &item) {
    if (equipped == item)
        return;
    equipped = item;
    weaponPose.reset();
    if (item.empty() || !weapons.count(item) || node("weapon_socket") < 0)
        return;
    try {
        weaponPose = std::make_unique<model3d::Pose>(manager.get(weapons.at(item)));
    } catch (const std::exception &e) {
        std::cerr << "Weapon model " << item << ": " << e.what() << "\n";
    }
}
bool C_Model3D::point(const std::string &name, sf::Vector2f &local) const {
    const auto parts = draws();
    for (auto it = parts.rbegin(); it != parts.rend(); ++it) {
        int i = it->pose.asset->find(aliases.count(name) ? aliases.at(name) : name);
        if (i < 0)
            continue;
        local = style.project(glm::vec3(it->root * it->pose.global[i][3]));
        return true;
    }
    return false;
}
bool S_Model3DAnimation::TryGetAttachmentWorldPosition(EntityId id, const std::string &name,
                                                       sf::Vector2f &out) const {
    auto *e = m_systemMgr->GetEntityManager();
    auto *pos = e->GetComponent<C_Position>(id, Component::Position);
    if (!pos)
        return false;
    auto *c = e->GetComponent<C_Model3D>(id, Component::Model3D);
    sf::Vector2f local;
    if (c && c->point(name, local)) {
        out = pos->GetPosition() + local;
        return true;
    }
    return legacyAttachment && legacyAttachment(id, name, out);
}
void S_Model3DAnimation::prepareShot(EntityId id, const std::string &item, sf::Vector2f aim) {
    auto *e = m_systemMgr->GetEntityManager();
    auto *c = e->GetComponent<C_Model3D>(id, Component::Model3D);
    if (!c || !c->enabled || !c->pose)
        return;
    c->equip(models, item);
    auto &a = *c->pose;
    auto *move = e->GetComponent<C_Movable>(id, Component::Movable);
    a.setMask(c->node("spine"));
    a.face(move ? move->GetVelocity() : sf::Vector2f{}, aim, c->style.pitch);
    a.update(0);
    a.recoil = .18f;
    if (a.upper.clip == c->clip("shoot"))
        a.upper.time = 0;
}
S_Model3DAnimation::S_Model3DAnimation(SystemManager *m) : S_Base(System::Model3DAnimation, m) {
    Bitmask mask;
    mask.turnOnBit(unsigned(Component::Model3D));
    mask.turnOnBit(unsigned(Component::Position));
    m_requiredComponents.push_back(mask);
}

int C_Model3D::node(const std::string &name) const {
    return pose ? pose->asset->find(aliases.count(name) ? aliases.at(name) : name) : -1;
}
int C_Model3D::clip(const std::string &semantic) const {
    return pose ? pose->asset->clip(clips.count(semantic) ? clips.at(semantic) : semantic) : -1;
}
namespace {
std::string action(EntityState state) {
    switch (state) {
    case EntityState::Walking:
        return "walk";
    case EntityState::Run:
        return "run";
    case EntityState::Run_Crouch:
        return "crouch_walk";
    case EntityState::Idle_Crouch:
        return "crouch";
    case EntityState::Targeting:
    case EntityState::Targeting_Run:
        return "aim";
    case EntityState::Attack_Gun:
    case EntityState::Attack_Crouch:
        return "shoot";
    case EntityState::Attack_Melee:
        return "melee";
    case EntityState::Reload:
        return "reload";
    case EntityState::Hurt:
        return "hurt";
    case EntityState::Dying:
        return "death";
    case EntityState::Interacted:
        return "interact";
    default:
        return "idle";
    }
}
} // namespace
void S_Model3DAnimation::Update(float dt) {
    sf::Clock timer;
    auto *e = m_systemMgr->GetEntityManager();
    for (auto id : m_entities) {
        auto &c = *e->GetComponent<C_Model3D>(id, Component::Model3D);
        if (!c.pose || !c.enabled)
            continue;
        auto &a = *c.pose;
        auto *state = e->GetComponent<C_State>(id, Component::State);
        auto name = state ? action(state->GetState()) : "idle";
        a.setMask(c.node("spine"));
        auto *move = e->GetComponent<C_Movable>(id, Component::Movable);
        auto *weapon = e->GetComponent<C_Weapon>(id, Component::Weapon);
        auto *ctx = m_systemMgr->GetSharedContext();
        if (weapon && ctx && ctx->m_itemManager) {
            auto *item = weapon->GetWeaponEquiped()
                             ? ctx->m_itemManager->GetItemDef(weapon->GetSelectedItem())
                             : nullptr;
            c.equip(models, item ? item->m_stringID : "");
        }
        sf::Vector2f motion = move ? move->GetVelocity() : sf::Vector2f{};
        sf::Vector2f aim{};
        int upper = -1;
        if (c.preview.empty() &&
            (name == "aim" || name == "shoot" || name == "reload" || name == "melee" || name == "interact")) {
            if (weapon && (name == "aim" || name == "shoot" || name == "reload")) {
                auto *reticle = weapon->GetAim();
                aim = reticle->getTransform().transformPoint(reticle->getSize() * .5f) -
                      e->GetComponent<C_Position>(id, Component::Position)->GetPosition();
            }
            if (a.spine >= 0 && c.clip(name) >= 0) {
                upper = c.clip(name);
                name = std::hypot(motion.x, motion.y) > 1.f
                           ? (state && state->GetState() == EntityState::Targeting_Run ? "run" : "walk")
                           : "idle";
                if (state && state->GetState() == EntityState::Attack_Crouch)
                    name = std::hypot(motion.x, motion.y) > 1.f ? "crouch_walk" : "crouch";
            }
        }
        if (move && motion == sf::Vector2f{} && aim == sf::Vector2f{} && c.preview.empty())
            a.yaw = glm::radians(90.f - 45.f * int(move->GetDirection()));
        a.face(motion, aim, c.style.pitch);
        a.upper.play(*a.asset, upper, upper == c.clip("aim"), .08f);
        bool loop = name == "idle" || name == "walk" || name == "run" || name == "aim" ||
                    name == "crouch" || name == "crouch_walk";
        int index = c.clip(name);
        if (index < 0 && name == "crouch_walk") index = c.clip("walk");
        if (index < 0) {
            index = c.clip("idle");
            loop = true;
        }
        if (!c.preview.empty()) {
            index = a.asset->clip(c.preview);
            loop = true;
        }
        a.base.play(*a.asset, index, loop, .12f);
        a.update(dt);
    }
    updateMs = timer.getElapsedTime().asMicroseconds() / 1000.f;
}
void C_Model3D::debugDraw(sf::RenderTarget &target, sf::Vector2f anchor) const {
    sf::VertexArray lines(sf::Lines);
    for (auto &d : draws()) {
        auto pointAt = [&](int i) { return anchor + style.project(glm::vec3(d.root * d.pose.global[i][3])); };
        for (int i : d.pose.asset->order) {
            int p = d.pose.asset->nodes[i].parent;
            if (p < 0)
                continue;
            lines.append({pointAt(p), sf::Color::Cyan});
            lines.append({pointAt(i), sf::Color::Yellow});
        }
    }
    target.draw(lines);
    sf::Vector2f local;
    if (point("muzzle", local)) {
        sf::CircleShape dot(2);
        dot.setOrigin(2, 2);
        dot.setFillColor(sf::Color::Red);
        dot.setPosition(anchor + local);
        target.draw(dot);
    }
}
#endif
