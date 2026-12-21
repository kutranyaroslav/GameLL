#ifdef GAMELL_ENABLE_3D
#include "Animation.h"
#include "Profile.h"
#include <algorithm>
namespace model3d {
namespace {
quat quaternion(vec4 v) { return normalize(quat(v.w, v.x, v.y, v.z)); }
TRS blend(const TRS &a, const TRS &b, float k) {
    return {mix(a.translation, b.translation, k), mix(a.scale, b.scale, k),
            normalize(slerp(a.rotation, b.rotation, k))};
}
void reset(const Resource &r, Locals &local) {
    local.resize(r.nodes.size());
    for (size_t i = 0; i < local.size(); ++i)
        local[i] = r.nodes[i].bind;
}
} // namespace
vec4 sample(const Track &t, float time) {
    bool cubic = t.mode == Mode::Cubic;
    auto key = [&](size_t k) { return t.values[cubic ? 3 * k + 1 : k]; };
    if (time <= t.times.front())
        return key(0);
    if (time >= t.times.back())
        return key(t.times.size() - 1);
    size_t i = std::upper_bound(t.times.begin(), t.times.end(), time) - t.times.begin() - 1;
    vec4 a = key(i), b = key(i + 1);
    if (t.mode == Mode::Step)
        return a;
    float dt = t.times[i + 1] - t.times[i], u = (time - t.times[i]) / dt;
    if (cubic) {
        float u2 = u * u, u3 = u2 * u;
        vec4 v = (2 * u3 - 3 * u2 + 1) * a + (u3 - 2 * u2 + u) * dt * t.values[i * 3 + 2] +
                 (3 * u2 - 2 * u3) * b + (u3 - u2) * dt * t.values[(i + 1) * 3];
        return t.path == Path::Rotation ? (length(v) > 0 ? normalize(v) : a) : v;
    }
    if (t.path == Path::Rotation) {
        auto q = slerp(quaternion(a), quaternion(b), u);
        return {q.x, q.y, q.z, q.w};
    }
    return mix(a, b, u);
}
void Layer::play(const Resource &r, int next, bool repeat, float transition) {
    if (next < 0 || next >= int(r.clips.size()))
        next = -1;
    if (clip == next && loop == repeat)
        return;
    clip = next;
    time = elapsed = 0;
    loop = repeat;
    from = local;
    fade = from.empty() ? 0 : transition;
}
void Layer::update(const Resource &r, float dt) {
    reset(r, local);
    if (clip >= 0) {
        MODEL_ZONE("Animation3D::Sample");
        auto &c = r.clips[clip];
        time = loop && c.duration > 0 ? std::fmod(time + dt, c.duration) : std::min(c.duration, time + dt);
        for (auto &track : c.tracks) {
            vec4 value = sample(track, time);
            auto &tr = local[track.node];
            if (track.path == Path::Rotation)
                tr.rotation = quaternion(value);
            else if (track.path == Path::Translation)
                tr.translation = vec3(value);
            else
                tr.scale = vec3(value);
        }
    }
    elapsed += dt;
    if (elapsed < fade) {
        MODEL_ZONE("Animation3D::Blend");
        for (size_t i = 0; i < local.size(); ++i)
            local[i] = blend(from[i], local[i], elapsed / fade);
    }
}
Instance::Instance(Asset r) : Pose(std::move(r)) { reset(*asset, local); }
void Instance::setMask(int node) {
    if (node == spine)
        return;
    spine = node;
    mask.assign(asset->nodes.size(), false);
    for (int i : asset->order) {
        int p = asset->nodes[i].parent;
        mask[i] = i == node || (p >= 0 && mask[p]);
    }
}
void Instance::face(sf::Vector2f motion, sf::Vector2f aim, float pitch) {
    auto heading = [pitch](sf::Vector2f d) { return std::atan2(d.x * std::sin(radians(pitch)), d.y); };
    bool moving = motion.x * motion.x + motion.y * motion.y > 1.f;
    if (moving)
        yaw = heading(motion);
    twist = 0;
    if (aim != sf::Vector2f{}) {
        float desired = heading(aim);
        if (moving && spine >= 0) {
            twist = std::clamp(std::remainder(desired - yaw, 6.2831853f), -1.25f, 1.25f);
        }
        yaw = desired - twist;
    }
}
void Instance::update(float seconds) {
    MODEL_ZONE("Animation3D::Update");
    float dt = paused ? 0 : std::max(0.f, seconds * speed);
    base.update(*asset, dt);
    {
        MODEL_ZONE("Skeleton3D::UpdatePose");
        local = base.local;
    }
    {
        MODEL_ZONE("ProceduralAnimation3D::Update");
        if (spine >= 0) {
            weight = std::clamp(weight + (upper.clip < 0 ? -1.f : 1.f) * dt * 10.f, 0.f, 1.f);
            if (upper.clip >= 0)
                upper.update(*asset, dt);
            if (weight > 0 && !upper.local.empty()) {
                for (size_t i = 0; i < local.size(); ++i)
                    if (mask[i])
                        local[i] = blend(local[i], upper.local[i], weight);
            }
            auto &torso = local[spine];
            torso.rotation =
                angleAxis(twist, vec3(0, 1, 0)) * torso.rotation * angleAxis(-recoil, vec3(1, 0, 0));
        }
        recoil *= std::exp(-dt * 17.f);
    }
    matrices();
}
void Instance::matrices() {
    MODEL_ZONE("Skeleton3D::CalculateMatrices");
    for (int i : asset->order) {
        int parent = asset->nodes[i].parent;
        global[i] = (parent < 0 ? mat4(1) : global[parent]) * local[i].matrix();
    }
}
} // namespace model3d
#endif
