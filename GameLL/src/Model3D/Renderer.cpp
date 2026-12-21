#ifdef GAMELL_ENABLE_3D
#include "Renderer.h"
#include "Profile.h"
#define GL_SILENCE_DEPRECATION
#include <SFML/OpenGL.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <map>
#include <iostream>
#include <algorithm>
#ifndef APIENTRY
#define APIENTRY
#endif
namespace model3d {
sf::Vector2f Style::project(vec3 p) const {
    float a = radians(pitch);
    return offset + sf::Vector2f(p.x, sin(a) * p.z - cos(a) * p.y) * scale;
}
sf::FloatRect Style::bounds(sf::Vector2f anchor) const {
    return {anchor + offset - sf::Vector2f(2, 3) * scale, sf::Vector2f(4, 4) * scale};
}
Pose::Pose(Asset a) : asset(std::move(a)), global(asset->nodes.size()) {
    for (int i : asset->order) {
        auto &n = asset->nodes[i];
        global[i] = (n.parent < 0 ? mat4(1) : global[n.parent]) * n.bind.matrix();
    }
}
namespace {
constexpr GLenum arrayBuffer = 0x8892, indexBuffer = 0x8893, unit0 = 0x84C0;
#define PROC(name, ...)                                                                                      \
    using name##Type = void(APIENTRY *)(__VA_ARGS__);                                                        \
    name##Type name = reinterpret_cast<name##Type>(sf::Context::getFunction("gl" #name))
struct GL {
    PROC(GenBuffers, GLsizei, GLuint *);
    PROC(DeleteBuffers, GLsizei, const GLuint *);
    PROC(BindBuffer, GLenum, GLuint);
    PROC(BufferData, GLenum, std::ptrdiff_t, const void *, GLenum);
    PROC(ClientActiveTexture, GLenum);
    PROC(ActiveTexture, GLenum);
    PROC(UseProgram, GLuint);
    PROC(BlendFuncSeparate, GLenum, GLenum, GLenum, GLenum);
    bool valid() const {
        return GenBuffers && DeleteBuffers && BindBuffer && BufferData && ClientActiveTexture &&
               ActiveTexture && UseProgram && BlendFuncSeparate;
    }
};
#undef PROC
struct State {
    sf::RenderTarget &target;
    GL &gl;
    GLint program = 0, vbo = 0, ibo = 0;
    State(sf::RenderTarget &t, GL &api) : target(t), gl(api) {
        glGetIntegerv(0x8B8D, &program);
        glGetIntegerv(0x8894, &vbo);
        glGetIntegerv(0x8895, &ibo);
        target.pushGLStates();
    }
    ~State() {
        target.setActive(true);
        target.popGLStates();
        target.resetGLStates();
        gl.BindBuffer(arrayBuffer, vbo);
        gl.BindBuffer(indexBuffer, ibo);
        gl.UseProgram(program);
    }
};
struct Upload {
    GL &gl;
    std::vector<GLuint> ids;
    std::vector<sf::Texture> images;
    Upload(GL &api, const Resource &r) : gl(api), ids(2 * r.meshes.size()), images(r.images.size()) {
        MODEL_ZONE("Model3D::UploadGPU");
        for (size_t i = 0; i < images.size(); ++i) {
            if (!images[i].loadFromImage(r.images[i]))
                throw std::runtime_error("texture upload failed");
            images[i].setRepeated(true);
        }
        gl.GenBuffers(GLsizei(ids.size()), ids.data());
        for (size_t i = 0; i < r.meshes.size(); ++i) {
            auto &m = r.meshes[i];
            gl.BindBuffer(arrayBuffer, ids[i * 2]);
            gl.BufferData(arrayBuffer, m.vertices.size() * sizeof(Vertex), m.vertices.data(), 0x88E4);
            gl.BindBuffer(indexBuffer, ids[i * 2 + 1]);
            gl.BufferData(indexBuffer, m.indices.size() * sizeof(unsigned), m.indices.data(), 0x88E4);
        }
    }
    ~Upload() { gl.DeleteBuffers(GLsizei(ids.size()), ids.data()); }
};
const char *vs = R"GLSL(#version 120
uniform mat4 projection, view, model, bones[48];
uniform bool skinned;
varying vec2 uv;
void main(){
    vec4 p=gl_Vertex;
    if(skinned){
        vec4 j=gl_MultiTexCoord1,w=gl_MultiTexCoord2;
        p=(w.x*bones[int(j.x)]+w.y*bones[int(j.y)]+w.z*bones[int(j.z)]+w.w*bones[int(j.w)])*p;
    }
    gl_Position=projection*view*model*p;
    uv=gl_MultiTexCoord0.xy;
})GLSL";
const char *fs = R"GLSL(#version 120
uniform sampler2D diffuse;
uniform vec4 tint;
uniform float cutoff, ambient;
uniform bool translucent, dither;
varying vec2 uv;
void main(){
    vec4 c=texture2D(diffuse,uv)*tint;
    if(c.a<cutoff)discard;
    if(!translucent)c.a=1.0;
    c.rgb*=ambient;
    if(dither)c.rgb=floor(c.rgb*31.0+mod(gl_FragCoord.x+gl_FragCoord.y,2.0)*0.5)/31.0;
    gl_FragColor=c;
})GLSL";
sf::Glsl::Mat4 uniform(const mat4 &m) { return sf::Glsl::Mat4(value_ptr(m)); }
} // namespace
struct Renderer::Impl {
    GL gl;
    sf::Shader shader;
    sf::Texture white;
    std::map<unsigned, std::unique_ptr<sf::RenderTexture>> buffers;
    std::map<std::weak_ptr<const Resource>, std::unique_ptr<Upload>, std::owner_less<>> uploads;
    bool ready = false;
    Impl() {
        sf::Image pixel;
        pixel.create(1, 1, sf::Color::White);
        ready = gl.valid() && sf::Shader::isAvailable() && shader.loadFromMemory(vs, fs) &&
                white.loadFromImage(pixel);
        if (!ready)
            std::cerr << "GameLL 3D: OpenGL 2.1 compatibility context required\n";
    }
    ~Impl() {
        if (!uploads.empty()) {
            std::unique_ptr<sf::Context> context;
            if (!sf::Context::getActiveContextId())
                context = std::make_unique<sf::Context>();
            uploads.clear();
        }
    }
    void render(const Draw &draw, bool blend, const Style &style, size_t &calls) {
        auto &pose = draw.pose;
        auto &r = *pose.asset;
        auto &gpu = uploads[pose.asset];
        if (!gpu)
            gpu = std::make_unique<Upload>(gl, r);
        for (auto part : r.parts) {
            auto &mesh = r.meshes[part.mesh];
            auto &m = mesh.material;
            if (m.blend != blend)
                continue;
            mat4 model = draw.root;
            if (part.skin < 0)
                model *= pose.global[part.node];
            else {
                auto &s = r.skins[part.skin];
                std::vector<sf::Glsl::Mat4> palette;
                for (size_t k = 0; k < s.joints.size(); ++k)
                    palette.push_back(uniform(pose.global[s.joints[k]] * s.inverseBind[k]));
                shader.setUniformArray("bones", palette.data(), palette.size());
            }
            shader.setUniform("skinned", part.skin >= 0);
            shader.setUniform("model", uniform(model));
            shader.setUniform("cutoff", m.cutoff);
            shader.setUniform("translucent", blend);
            shader.setUniform("tint", sf::Glsl::Vec4(m.color.r, m.color.g, m.color.b, m.color.a));
            auto &tex = m.image >= 0 ? gpu->images[m.image] : white;
            tex.setSmooth(style.smooth);
            sf::Texture::bind(&tex);
            if (m.twoSided)
                glDisable(GL_CULL_FACE);
            else
                glEnable(GL_CULL_FACE);
            glFrontFace(determinant(mat3(model)) < 0 ? GL_CW : GL_CCW);
            gl.BindBuffer(arrayBuffer, gpu->ids[part.mesh * 2]);
            gl.BindBuffer(indexBuffer, gpu->ids[part.mesh * 2 + 1]);
            glEnableClientState(GL_VERTEX_ARRAY);
            glVertexPointer(3, GL_FLOAT, sizeof(Vertex), nullptr);
            auto coord = [&](int unit, int n, size_t offset) {
                gl.ClientActiveTexture(unit0 + unit);
                glEnableClientState(GL_TEXTURE_COORD_ARRAY);
                glTexCoordPointer(n, GL_FLOAT, sizeof(Vertex), reinterpret_cast<void *>(offset));
            };
            coord(0, 2, offsetof(Vertex, uv));
            coord(1, 4, offsetof(Vertex, joints));
            coord(2, 4, offsetof(Vertex, weights));
            glDrawElements(GL_TRIANGLES, GLsizei(mesh.indices.size()), GL_UNSIGNED_INT, nullptr);
            ++calls;
        }
    }
};
Renderer::Renderer() = default;
Renderer::~Renderer() = default;
bool Renderer::draw(sf::RenderTarget &target, sf::Vector2f anchor, const Style &style,
                    const std::vector<Draw> &draws) {
    MODEL_ZONE("Renderer3D::Render");
    if (!target.setActive(true))
        return false;
    if (!impl)
        impl = std::make_unique<Impl>();
    auto &p = *impl;
    if (!p.ready)
        return false;
    unsigned res = 64;
    while (res < style.resolution && res < 512)
        res *= 2;
    auto &rt = p.buffers[res];
    {
        State guard(target, p.gl);
        if (!rt) {
            auto t = std::make_unique<sf::RenderTexture>();
            if (!t->create(res, res, sf::ContextSettings(24)))
                return false;
            rt = std::move(t);
        }
        if (!rt->setActive(true))
            return false;
        for (auto it = p.uploads.begin(); it != p.uploads.end();)
            if (it->first.expired())
                it = p.uploads.erase(it);
            else
                ++it;
        glViewport(0, 0, res, res);
        glDisable(GL_SCISSOR_TEST);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LEQUAL);
        glClearDepth(1);
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glDisable(GL_ALPHA_TEST);
        glDisableClientState(GL_COLOR_ARRAY);
        glCullFace(GL_BACK);
        p.gl.ActiveTexture(unit0);
        p.gl.ClientActiveTexture(unit0);
        auto &shader = p.shader;
        sf::Shader::bind(&shader);
        shader.setUniform("projection", uniform(ortho(-2.f, 2.f, -1.f, 3.f, -64.f, 64.f)));
        shader.setUniform("view", uniform(rotate(mat4(1), radians(style.pitch), vec3(1, 0, 0))));
        shader.setUniform("ambient", style.ambient);
        shader.setUniform("dither", style.dither);
        shader.setUniform("diffuse", 0);
        glDisable(GL_BLEND);
        for (auto &d : draws)
            p.render(d, false, style, calls);
        glEnable(GL_BLEND);
        glDepthMask(GL_FALSE);
        p.gl.BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        for (auto &d : draws)
            p.render(d, true, style, calls);
        p.gl.ClientActiveTexture(unit0);
        p.gl.BindBuffer(arrayBuffer, 0);
        p.gl.BindBuffer(indexBuffer, 0);
        sf::Shader::bind(nullptr);
        rt->display();
        rt->setActive(false);
    }
    {
        MODEL_ZONE("Renderer3D::Composite");
        sf::Sprite sprite(rt->getTexture());
        sprite.setOrigin(res * .5f, res * .75f);
        sprite.setPosition(anchor + style.offset);
        float factor = 4 * style.scale / res;
        sprite.setScale(factor, factor);
        target.draw(sprite, sf::BlendMode(sf::BlendMode::One, sf::BlendMode::OneMinusSrcAlpha));
        ++calls;
    }
    return true;
}
} // namespace model3d
#endif
