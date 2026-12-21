#ifdef GAMELL_ENABLE_3D
#include "Model.h"
#include "Profile.h"
#define CGLTF_IMPLEMENTATION
#include <cgltf.h>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/matrix_decompose.hpp>
#include <filesystem>
#include <stdexcept>
#include <algorithm>
#include <functional>
#include <cstring>

namespace model3d {
int Resource::find(const std::string &name) const {
    for (size_t i = 0; i < nodes.size(); ++i)
        if (nodes[i].name == name)
            return int(i);
    return -1;
}
int Resource::clip(const std::string &name) const {
    for (size_t i = 0; i < clips.size(); ++i)
        if (clips[i].name == name)
            return int(i);
    return -1;
}
namespace {
void require(bool ok, const char *what) {
    if (!ok)
        throw std::runtime_error(what);
}
void read(const cgltf_accessor *a, size_t i, float *out, size_t count) {
    require(a && i < a->count && !a->is_sparse && cgltf_num_components(a->type) == count &&
                cgltf_accessor_read_float(a, i, out, count),
            "unsupported or corrupt accessor");
    for (size_t j = 0; j < count; ++j)
        require(std::isfinite(out[j]), "nonfinite value");
}
bool decode(sf::Image &dst, const cgltf_image &img, const std::filesystem::path &dir) {
    if (img.buffer_view)
        return dst.loadFromMemory(cgltf_buffer_view_data(img.buffer_view), img.buffer_view->size);
    if (!img.uri)
        return false;
    std::string uri = img.uri;
    if (uri.rfind("data:", 0) != 0) {
        cgltf_decode_uri(uri.data());
        return dst.loadFromFile((dir / uri.c_str()).string());
    }
    auto pos = uri.find(";base64,");
    if (pos == std::string::npos)
        return false;
    std::string b = uri.substr(pos + 8);
    while (!b.empty() && b.back() == '=')
        b.pop_back();
    auto n = b.size() * 6 / 8;
    void *bytes = nullptr;
    cgltf_options opt{};
    if (!n || cgltf_load_buffer_base64(&opt, n, b.c_str(), &bytes) != cgltf_result_success)
        return false;
    std::unique_ptr<void, decltype(&std::free)> owner(bytes, std::free);
    return dst.loadFromMemory(bytes, n);
}
} // namespace
Asset load(const std::string &file) {
    MODEL_ZONE("Model3D::Load");
    cgltf_options options{};
    cgltf_data *data = nullptr;
    require(cgltf_parse_file(&options, file.c_str(), &data) == cgltf_result_success, "cannot parse glTF");
    std::unique_ptr<cgltf_data, decltype(&cgltf_free)> owned(data, cgltf_free);
    auto &d = *data;
    require(!d.extensions_required_count && d.nodes_count && d.nodes_count <= 16384,
            "required extension or invalid node count");
    require(cgltf_load_buffers(&options, data, file.c_str()) == cgltf_result_success, "buffer missing");
    require(cgltf_validate(data) == cgltf_result_success, "invalid glTF");
    auto r = std::make_shared<Resource>();
    auto index = [&](cgltf_node *n) { return n ? int(n - d.nodes) : -1; };
    for (size_t i = 0; i < d.images_count; ++i) {
        auto &img = r->images.emplace_back();
        if (!decode(img, d.images[i], std::filesystem::path(file).parent_path())) {
            img.create(1, 1, sf::Color::Magenta);
            r->warnings.push_back("missing image " + std::to_string(i));
        }
    }
    for (size_t i = 0; i < d.skins_count; ++i) {
        auto &s = d.skins[i];
        auto &skin = r->skins.emplace_back();
        require(s.joints_count > 0 && s.joints_count <= 48, "skin must have 1..48 joints");
        for (size_t j = 0; j < s.joints_count; ++j) {
            require(s.joints[j], "missing joint");
            skin.joints.push_back(index(s.joints[j]));
            auto &m = skin.inverseBind.emplace_back(1.f);
            if (s.inverse_bind_matrices)
                read(s.inverse_bind_matrices, j, &m[0][0], 16);
        }
    }
    std::unordered_map<cgltf_primitive *, int> imported;
    auto mesh = [&](cgltf_primitive &p, int skin) {
        auto attr = [&](cgltf_attribute_type t) { return cgltf_find_accessor(&p, t, 0); };
        auto pos = attr(cgltf_attribute_type_position), uv = attr(cgltf_attribute_type_texcoord),
             joints = attr(cgltf_attribute_type_joints), weights = attr(cgltf_attribute_type_weights);
        require(pos && pos->count && pos->count <= 4000000 && p.type == cgltf_primitive_type_triangles &&
                    !p.targets_count,
                "expected triangles with POSITION");
        if (skin >= 0)
            require(joints && weights && !cgltf_find_accessor(&p, cgltf_attribute_type_weights, 1),
                    "expected four skin influences");
        if (!imported.count(&p)) {
            imported[&p] = int(r->meshes.size());
            auto &m = r->meshes.emplace_back();
            if (auto *mat = p.material) {
                auto &a = m.material;
                a.blend = mat->alpha_mode == cgltf_alpha_mode_blend;
                a.cutoff = mat->alpha_mode == cgltf_alpha_mode_mask ? mat->alpha_cutoff : -1.f;
                a.twoSided = mat->double_sided;
                if (mat->has_pbr_metallic_roughness) {
                    auto &b = mat->pbr_metallic_roughness;
                    std::copy_n(b.base_color_factor, 4, &a.color.x);
                    if (auto t = b.base_color_texture.texture) {
                        require(t->image && uv && b.base_color_texture.texcoord == 0,
                                "missing texture source or UV0");
                        a.image = int(t->image - d.images);
                    }
                }
            }
            m.vertices.resize(pos->count);
            for (size_t j = 0; j < pos->count; ++j) {
                auto &v = m.vertices[j];
                read(pos, j, &v.position.x, 3);
                if (uv)
                    read(uv, j, &v.uv.x, 2);
                if (joints && weights) {
                    read(joints, j, &v.joints.x, 4);
                    read(weights, j, &v.weights.x, 4);
                    float sum = dot(v.weights, vec4(1));
                    require(sum > 0 && all(greaterThanEqual(v.weights, vec4(0))), "invalid weights");
                    v.weights /= sum;
                }
            }
            auto n = p.indices ? p.indices->count : pos->count;
            require(n && n % 3 == 0 && n <= 12000000 && (!p.indices || !p.indices->is_sparse),
                    "invalid indices");
            for (size_t k = 0; k < n; ++k) {
                auto v = p.indices ? cgltf_accessor_read_index(p.indices, k) : k;
                require(v < pos->count, "bad index");
                m.indices.push_back(unsigned(v));
            }
        }
        int id = imported.at(&p);
        if (skin >= 0)
            for (auto &v : r->meshes[id].vertices)
                for (int j = 0; j < 4; ++j)
                    require(v.joints[j] >= 0 && v.joints[j] < r->skins[skin].joints.size() &&
                                floor(v.joints[j]) == v.joints[j],
                            "invalid joint index");
        return id;
    };
    r->nodes.resize(d.nodes_count);
    std::vector<bool> visited(d.nodes_count);
    std::function<void(cgltf_node *, bool, int)> visit = [&](cgltf_node *n, bool visible, int depth) {
        int i = index(n);
        require(i >= 0 && depth < 256 && !visited[i], "invalid tree");
        visited[i] = true;
        r->order.push_back(i);
        auto &node = r->nodes[i];
        node.name = n->name ? n->name : "";
        node.parent = index(n->parent);
        auto &t = node.bind;
        if (n->has_matrix) {
            mat4 m;
            cgltf_node_transform_local(n, &m[0][0]);
            vec3 skew;
            vec4 perspective;
            require(decompose(m, t.scale, t.rotation, t.translation, skew, perspective), "bad matrix");
        } else {
            std::copy_n(n->translation, 3, &t.translation.x);
            std::copy_n(n->scale, 3, &t.scale.x);
            auto q = n->rotation;
            t.rotation = quat(q[3], q[0], q[1], q[2]);
            require(length(t.rotation) > 0, "invalid rotation");
            t.rotation = normalize(t.rotation);
        }
        if (visible && n->mesh)
            for (size_t j = 0; j < n->mesh->primitives_count; ++j) {
                int s = n->skin ? int(n->skin - d.skins) : -1;
                r->parts.push_back({i, mesh(n->mesh->primitives[j], s), s});
            }
        for (size_t j = 0; j < n->children_count; ++j)
            visit(n->children[j], visible, depth + 1);
    };
    auto scene = d.scene ? d.scene : (d.scenes_count ? d.scenes : nullptr);
    if (scene)
        for (size_t i = 0; i < scene->nodes_count; ++i)
            visit(scene->nodes[i], true, 0);
    for (size_t i = 0; i < d.nodes_count; ++i)
        if (!visited[i] && !d.nodes[i].parent)
            visit(d.nodes + i, !scene, 0);
    require(!r->parts.empty() && r->order.size() == d.nodes_count, "empty scene or cycle");
    for (size_t i = 0; i < d.animations_count; ++i) {
        auto &a = d.animations[i];
        auto &c = r->clips.emplace_back();
        c.name = a.name ? a.name : std::to_string(i);
        for (size_t j = 0; j < a.channels_count; ++j) {
            auto &channel = a.channels[j];
            auto &s = *channel.sampler;
            auto &t = c.tracks.emplace_back();
            t.node = index(channel.target_node);
            require(t.node >= 0 && s.input && s.output && s.input->count, "missing animation target");
            switch (channel.target_path) {
            case cgltf_animation_path_type_translation:
                t.path = Path::Translation;
                break;
            case cgltf_animation_path_type_rotation:
                t.path = Path::Rotation;
                break;
            case cgltf_animation_path_type_scale:
                t.path = Path::Scale;
                break;
            default:
                throw std::runtime_error("unsupported animation path");
            }
            t.mode = s.interpolation == cgltf_interpolation_type_step           ? Mode::Step
                     : s.interpolation == cgltf_interpolation_type_cubic_spline ? Mode::Cubic
                                                                                : Mode::Linear;
            require(s.output->count == s.input->count * (t.mode == Mode::Cubic ? 3 : 1),
                    "key count mismatch");
            for (size_t k = 0; k < s.input->count; ++k) {
                float time;
                read(s.input, k, &time, 1);
                require(time >= 0 && (k == 0 || time > t.times.back()), "invalid key times");
                t.times.push_back(time);
                c.duration = std::max(c.duration, time);
            }
            for (size_t k = 0; k < s.output->count; ++k) {
                auto &v = t.values.emplace_back(0.f);
                read(s.output, k, &v.x, t.path == Path::Rotation ? 4 : 3);
                if (t.path == Path::Rotation && (t.mode != Mode::Cubic || k % 3 == 1))
                    require(length(v) > 0, "zero key rotation");
            }
        }
    }
    return r;
}
} // namespace model3d
#endif
