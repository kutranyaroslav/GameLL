#ifdef GAMELL_ENABLE_3D
#include "Software.h"
#include "Profile.h"
#include <algorithm>
#include <cmath>

namespace model3d {
namespace {
float cross2(vec3 a, vec3 b) { return a.x * b.y - a.y * b.x; }
float wrap(float t) { return t - std::floor(t); }
}

bool SoftwareRasterizer::draw(sf::RenderTarget &target, sf::Vector2f anchor, const Style &style,
                              const std::vector<Draw> &parts, unsigned resolution) {
    MODEL_ZONE("Renderer3D::Software");
    if (texture.getSize().x != resolution && !texture.create(resolution, resolution)) return false;
    rgba.assign(resolution * resolution * 4, 0);
    depth.assign(resolution * resolution, -65.f);
    const auto view = rotate(mat4(1), radians(style.pitch), vec3(1, 0, 0));
    const auto end = int(resolution) - 1;
    const auto pixelScale = float(resolution) / 4.f;
    bool wrote = false;
    for (bool translucent : {false, true}) {
        for (const auto &draw : parts) {
            const auto &asset = *draw.pose.asset;
            for (const auto &part : asset.parts) {
                const auto &mesh = asset.meshes[part.mesh];
                const auto &material = mesh.material;
                if (material.blend != translucent) continue;
                const auto model = draw.root * (part.skin < 0 ? draw.pose.global[part.node] : mat4(1));
                const auto transform = view * model;
                if (part.skin >= 0) {
                    const auto &skin = asset.skins[part.skin];
                    joints.resize(skin.joints.size());
                    for (size_t j = 0; j < joints.size(); ++j)
                        joints[j] = draw.pose.global[skin.joints[j]] * skin.inverseBind[j];
                }
                positions.resize(mesh.vertices.size());
                for (size_t k = 0; k < mesh.vertices.size(); ++k) {
                    const auto &v = mesh.vertices[k];
                    vec4 p(v.position, 1);
                    if (part.skin >= 0) {
                        vec4 skinned(0);
                        for (int j = 0; j < 4; ++j)
                            skinned += v.weights[j] * (joints[int(v.joints[j])] * p);
                        p = skinned;
                    }
                    vec3 q(transform * p);
                    positions[k] = {(q.x + 2) * pixelScale, (3 - q.y) * pixelScale, q.z};
                }
                const auto *image = material.image < 0 ? nullptr : &asset.images[material.image];
                const auto imageSize = image ? image->getSize() : sf::Vector2u{};
                const auto *texels = image ? image->getPixelsPtr() : nullptr;
                const bool mirrored = determinant(mat3(model)) < 0;
                for (size_t k = 0; k < mesh.indices.size(); k += 3) {
                    const unsigned ia = mesh.indices[k], ib = mesh.indices[k + 1], ic = mesh.indices[k + 2];
                    const vec3 a = positions[ia], b = positions[ib], c = positions[ic];
                    const float area = cross2(b - a, c - a);
                    if (!std::isfinite(area) || std::abs(area) < 1.e-5f ||
                        (!material.twoSided && (mirrored ? area < 0 : area > 0))) continue;
                    auto lo = [](float a, float b, float c, int end) {
                        return int(std::clamp(std::floor(std::min({a, b, c})), 0.f, float(end + 1)));
                    };
                    auto hi = [](float a, float b, float c, int end) {
                        return int(std::clamp(std::ceil(std::max({a, b, c})), -1.f, float(end)));
                    };
                    const int minX = lo(a.x, b.x, c.x, end), maxX = hi(a.x, b.x, c.x, end);
                    const int minY = lo(a.y, b.y, c.y, end), maxY = hi(a.y, b.y, c.y, end);
                    for (int y = minY; y <= maxY; ++y) {
                        for (int x = minX; x <= maxX; ++x) {
                            const vec3 p(x + .5f, y + .5f, 0);
                            const float wb = cross2(p - a, c - a) / area;
                            const float wc = cross2(b - a, p - a) / area;
                            const float wa = 1.f - wb - wc;
                            if (std::min({wa, wb, wc}) < 0.f) continue;
                            const unsigned index = unsigned(y) * resolution + unsigned(x);
                            const float z = a.z * wa + b.z * wb + c.z * wc;
                            if (!(z >= depth[index] && z <= 64.f)) continue;
                            vec4 color = material.color;
                            if (texels && imageSize.x && imageSize.y) {
                                const vec2 uv = mesh.vertices[ia].uv * wa + mesh.vertices[ib].uv * wb +
                                                mesh.vertices[ic].uv * wc;
                                const unsigned tx = std::min(imageSize.x - 1, unsigned(wrap(uv.x) * float(imageSize.x)));
                                const unsigned ty = std::min(imageSize.y - 1, unsigned(wrap(uv.y) * float(imageSize.y)));
                                const auto *s = texels + 4 * (ty * imageSize.x + tx);
                                color *= vec4(s[0], s[1], s[2], s[3]) / 255.f;
                            }
                            if (color.a < material.cutoff) continue;
                            const float alpha = translucent ? std::clamp(color.a, 0.f, 1.f) : 1.f;
                            if (alpha < .5f / 255.f) continue;
                            const vec3 rgb = clamp(vec3(color) * style.ambient, vec3(0), vec3(1));
                            auto *dst = rgba.data() + index * 4;
                            for (int channel = 0; channel < 3; ++channel)
                                dst[channel] = sf::Uint8(rgb[channel] * alpha * 255.f + dst[channel] * (1 - alpha));
                            dst[3] = sf::Uint8(alpha * 255.f + dst[3] * (1 - alpha));
                            if (!translucent) depth[index] = z;
                            wrote = true;
                        }
                    }
                }
            }
        }
    }
    if (!wrote) return false;
    texture.update(rgba.data());
    sf::Sprite sprite(texture);
    sprite.setOrigin(resolution * .5f, resolution * .75f);
    sprite.setPosition(anchor + style.offset);
    const float scale = 4.f * style.scale / resolution;
    sprite.setScale(scale, scale);
    target.draw(sprite, sf::BlendMode(sf::BlendMode::One, sf::BlendMode::OneMinusSrcAlpha));
    return true;
}
}
#endif
