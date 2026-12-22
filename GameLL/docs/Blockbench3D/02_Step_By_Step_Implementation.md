# Воспроизведение с 069ca6f

Все пути от GameLL/ внутри репозитория. До выполнения шага прочитайте соответствующие листинги ниже.


## Как пользоваться листингами

Начните с чистой отдельной копии коммита 069ca6f. Конфигурация и команды для шага 0 приведены в [04](04_Testing_Guide.md). После каждого этапа запускайте сборку и соответствующий фильтр. Нумерация с точкой обозначает обязательную поправку к предыдущему этапу. Все листинги идут в порядке применения. Новые файлы приводятся целиком. В изменяемых файлах удалите строки со знаком минус, добавьте строки со знаком плюс и оставьте остальные строки на месте. Строки с @@ задают координаты фрагмента. Заголовки include включены в код. Никаких изменений CMake между явно указанными правками не требуется.

Для повторения без копирования вручную все исходники лежат в этой же ветке. Команда из каталога GameLL выводит проверяемые изменения в коде и данных.

~~~sh
git diff 069ca6f HEAD -- src CMakeLists.txt tests nav probes tools Assets/Entities
~~~

Порядок сборки внутри каждого этапа — заголовки, реализации, данные, тесты. Сборку запускать после заполнения всех файлов этапа. Вручную создайте папку Assets/Models и выполните python3 tools/make_models.py после добавления генератора. Если после обновления кода упал только VisualStudioProjectListsEverySource, выполните python3 ../tools/sync_vcxproj.py из GameLL. Для стадии 4 скопируйте Assets/maps/DEMO.map в HYBRID.map и замените ENTITY Operative 80 272 3 следующим блоком.

~~~text
ENTITY Agent3D 80 272 3
ENTITY Guard3D 180 230 3
ENTITY Skin3D 235 220 3
ENTITY Crate3D 150 368 3
~~~

На этапе 9 добавьте перед строкой Guard3D две строки.

~~~text
ENTITY Observer2D 201 320 3
ENTITY FacilityLampWhite 114 312 3
~~~

## Проверяемые границы между шагами

| Шаг | Что должно работать | Где искать расхождение |
|---|---|---|
| 0 | GameLLCore и два бинарника тестов | Путь SFML и доступ к оконной сессии |
| 1 | Ресурс живёт после освобождения cgltf_data | read проверяет число компонент. JOINTS индексирует skin.joints |
| 2 | На синем фоне видны ящик и зелёный квадрат | Применить и 2.1, проверить повторную активацию target |
| 3 | Стена перекрывает часть ящика при зуме | Сверить sf::View, pivot и размер проекции |
| 4 | Две Entity имеют общий asset, но разные указатели pose | Не создавать Manager на каждую Entity |
| 5 | Нога движется при walk, death не зациклен | Проверить секунды и порядок xyzw при чтении |
| 6 | Корпус следует курсору, шаг независим | Сверить spine и преобразование sin(pitch) |
| 7 | Дуло перемещается со сменой оружия | Сверить weapon.ID, путь от тела до дула и проверку двери |
| 8 | Окружение и модель темнеют вместе | Сравнить кадр до и после Window::ApplyLightmap |
| 9 | После выбора маркера видны узлы и управление | Проверить фокус, режим Edit entities и наличие Component 17 |
| 10 | ON, OFF, UBSan и измерения | Различать все запуски CTest, профиль стенда и фактическую игру |
| 11 | Новая копия восстанавливается по файлам | Сверить список изменений в 05 и текущую базу |

## 0. Проверить базу

Точка входа — CMakeLists.txt, src/ECS_Types.h. Собрать без изменений, записать CTest. Сравнивать ошибки с исходным списком, запускать с дисплеем.

## 1. Импорт

Точка входа — src/Model3D/Model.h, Import.cpp. Задать опцию сборки, подключить cgltf и GLM. Проверить cgltf_validate, диапазоны, индексирование, PNG, parent, skin и каналы. Сгенерировать GLB и glTF. Проверить отказ на повреждённом файле.

## 2. Рендер

Точка входа — src/Model3D/Renderer.cpp. Создать прозрачный sf::RenderTexture с depth, GLSL 120, VBO и IBO. Нарисовать статическую модель и затем SFML-примитив. Проверить alpha и восстановление состояния.

## 3. Композиция

Точка входа — src/S_Renderer.cpp. Включить отрисовку в цикл слоёв, задать общую ортографическую проекцию и якорь. Проверить смещение вида и прозрачность в DEMO.

## 4. ECS

Точка входа — src/EntityManagerNew.cpp, src/SystemManager.cpp. Добавить бит 16, C_Model3D и S_Model3DAnimation, weak-кэш, альтернативную маску рендера. Создать и удалить два экземпляра.

## 5. Скелет

Точка входа — src/Model3D/Animation.cpp. Сэмплировать каналы TRS, кватернионы и переходы по времени, вычислять parent * local и палитру. Сравнить bind и середину клипа.

## 6. Процедурная поза

Точка входа — src/Model3D/Animation.cpp. Выбрать нижний слой по скорости, маску по spine, направить торс на курсор и затушить отдачу. Проверить четыре квадранта.

## 7. Оружие

Точка входа — src/S_Weapon.cpp. Привязать weapon_root к weapon_socket, спроецировать muzzle, проверить путь от тела. Сравнить выстрел перед стеной с исходным тестом.

## 8. Свет и стиль

Точка входа — src/S_Renderer.cpp. Добавить контактную тень, параметры фильтрации, разрешения и освещения до композиции. Сравнить в темноте и у лампы.

## 9. Редактор

Точка входа — src/GUI_Viewport.cpp. Вывести текущую модель, клипы и узлы с управлением для выбранного ID. Проверить выделение без SpriteSheet.

## 10. Регрессии и измерения

Точка входа — tests/Unit, tests/Integration. Прогнать ON и OFF, тесты SFML, smoke, сравнить кэш, время и память для 1/5/10/25/50. Не выдавать CPU submit за время GPU.

## 11. Передача

Точка входа — docs/Blockbench3D. Сверить полный код, известные ограничения и команды с результатами сборки.

## Реализация 1

Реализуйте model3d::load, который копирует данные из временного дерева cgltf в Resource. Сначала соберите через CMake, затем запустите GameLLUnitTests --gtest_filter=Model3D.* из GameLL. Ожидается пять проверок. Если не найден буфер, проверьте каталог модели. Код генератора создаёт двоичные данные до сборки, готовые файлы уже включены.

Создать `Assets/Models/agent.glb`

Воспроизведение данных описано в начале инструкции и в разделе 04.

Создать `Assets/Models/crate.glb`

Воспроизведение данных описано в начале инструкции и в разделе 04.

Создать `Assets/Models/crate.gltf`

Воспроизведение данных описано в начале инструкции и в разделе 04.

Создать `Assets/Models/missing.gltf`

Воспроизведение данных описано в начале инструкции и в разделе 04.

Создать `Assets/Models/pistol.glb`

Воспроизведение данных описано в начале инструкции и в разделе 04.

Создать `Assets/Models/rifle.glb`

Воспроизведение данных описано в начале инструкции и в разделе 04.

Создать `Assets/Models/skin.glb`

Воспроизведение данных описано в начале инструкции и в разделе 04.

Изменить `CMakeLists.txt`

~~~diff
--- a/CMakeLists.txt
+++ b/CMakeLists.txt
@@ -27,7 +27,31 @@
 set(GAMELL_MAIN "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
 list(REMOVE_ITEM GAMELL_SOURCES "${GAMELL_MAIN}")

+option(GAMELL_ENABLE_3D "Enable GameLL 3D model support" ON)
+option(GAMELL_TRACY "Instrument 3D code with an installed Tracy client" OFF)
+if(NOT GAMELL_ENABLE_3D)
+    list(FILTER GAMELL_SOURCES EXCLUDE REGEX "/Model3D/")
+endif()
+
 add_library(GameLLCore STATIC ${GAMELL_SOURCES})
+
+if(GAMELL_ENABLE_3D)
+    include(FetchContent)
+    FetchContent_Declare(cgltf GIT_REPOSITORY https://github.com/jkuhlmann/cgltf.git
+        GIT_TAG 360db1a95480fe102ae9c69b27c5d101167ff5ba SOURCE_SUBDIR headers_only)
+    FetchContent_Declare(glm GIT_REPOSITORY https://github.com/g-truc/glm.git
+        GIT_TAG 0af55ccecd98d4e5a8d1fad7de25ba429d60e863 SOURCE_SUBDIR headers_only)
+    FetchContent_MakeAvailable(cgltf glm)
+    find_package(OpenGL REQUIRED)
+    target_include_directories(GameLLCore SYSTEM PUBLIC "${glm_SOURCE_DIR}" PRIVATE "${cgltf_SOURCE_DIR}")
+    target_compile_definitions(GameLLCore PUBLIC GAMELL_ENABLE_3D=1)
+    target_link_libraries(GameLLCore PUBLIC OpenGL::GL)
+    if(GAMELL_TRACY)
+        find_package(Tracy CONFIG REQUIRED)
+        target_compile_definitions(GameLLCore PRIVATE GAMELL_TRACY TRACY_ENABLE)
+        target_link_libraries(GameLLCore PRIVATE Tracy::TracyClient)
+    endif()
+endif()

 find_package(Threads REQUIRED)
 target_link_libraries(GameLLCore PUBLIC Threads::Threads)

~~~

Создать `src/Model3D/Import.cpp`

~~~cpp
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

~~~

Создать `src/Model3D/Model.h`

~~~cpp
#pragma once
#include <SFML/Graphics/Image.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace model3d {
using namespace glm;
struct TRS {
    vec3 translation{0}, scale{1};
    quat rotation{1, 0, 0, 0};
    mat4 matrix() const {
        return translate(mat4(1), translation) * mat4_cast(rotation) * glm::scale(mat4(1), scale);
    }
};
struct Node {
    std::string name;
    int parent = -1;
    TRS bind;
};
struct Vertex {
    vec3 position{};
    vec2 uv{};
    vec4 joints{}, weights{};
};
struct Material {
    int image = -1;
    vec4 color{1};
    float cutoff = -1;
    bool blend = false, twoSided = false;
};
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<unsigned> indices;
    Material material;
};
struct Skin {
    std::vector<int> joints;
    std::vector<mat4> inverseBind;
};
struct Part {
    int node, mesh, skin;
};
enum class Path { Translation, Rotation, Scale };
enum class Mode { Step, Linear, Cubic };
struct Track {
    int node;
    Path path;
    Mode mode;
    std::vector<float> times;
    std::vector<vec4> values;
};
struct Clip {
    std::string name;
    float duration = 0;
    std::vector<Track> tracks;
};
struct Resource {
    std::vector<Node> nodes;
    std::vector<int> order;
    std::vector<Part> parts;
    std::vector<Mesh> meshes;
    std::vector<Skin> skins;
    std::vector<Clip> clips;
    std::vector<sf::Image> images;
    std::vector<std::string> warnings;
    int find(const std::string &name) const;
    int clip(const std::string &name) const;
};
using Asset = std::shared_ptr<const Resource>;
Asset load(const std::string &file);
} // namespace model3d

~~~

Создать `src/Model3D/Profile.h`

~~~cpp
#pragma once
#ifdef GAMELL_TRACY
#include <tracy/Tracy.hpp>
#define MODEL_ZONE(label) ZoneScopedN(label)
#else
#define MODEL_ZONE(label) ((void)0)
#endif

~~~

Создать `tests/Unit/Model3DTests.cpp`

~~~cpp
#ifdef GAMELL_ENABLE_3D
#include <gtest/gtest.h>
#include "Model3D/Model.h"
using namespace model3d;
TEST(Model3D, Import) {
    for (auto file : {"crate.glb", "crate.gltf"}) {
        auto a = load(std::string("Assets/Models/") + file);
        ASSERT_EQ(a->parts.size(), 3u);
        EXPECT_EQ(a->meshes[0].vertices.size(), 24u);
        EXPECT_EQ(a->meshes[0].indices.size(), 36u);
        EXPECT_EQ(a->meshes[0].vertices[1].uv.x, 1.f);
        EXPECT_EQ(a->images.at(0).getSize().x, 4u);
        EXPECT_EQ(a->meshes[0].material.image, 0);
    }
}
TEST(Model3D, Invalid) {
    EXPECT_THROW(load("CMakeLists.txt"), std::runtime_error);
    EXPECT_THROW(load("bad.glb"), std::runtime_error);
}
TEST(Model3D, MissingTexture) {
    auto a = load("Assets/Models/missing.gltf");
    EXPECT_EQ(a->warnings.size(), 1u);
    EXPECT_EQ(a->images[0].getPixel(0, 0), sf::Color::Magenta);
}
TEST(Model3D, Hierarchy) {
    auto a = load("Assets/Models/agent.glb");
    EXPECT_EQ(a->nodes.at(a->find("spine")).parent, a->find("pelvis"));
    EXPECT_EQ(a->find("?"), -1);
    EXPECT_EQ(a->clips.size(), 10u);
    EXPECT_TRUE(a->skins.empty());
}
TEST(Model3D, Skin) {
    auto a = load("Assets/Models/skin.glb");
    EXPECT_EQ(a->skins.at(0).inverseBind.at(1)[3].y, -.5f);
    EXPECT_EQ(a->parts[0].skin, 0);
}
#endif

~~~

Создать `tools/make_models.py`

~~~python
"""Generate original GameLL fixtures with only the Python standard library."""
import json, struct, zlib, math, base64
from pathlib import Path
out=Path(__file__).resolve().parents[1]/'Assets/Models'
out.mkdir(parents=True,exist_ok=True)
def chunk(tag,b):
    return struct.pack('>I',len(b))+tag+b+struct.pack('>I',zlib.crc32(tag+b))
png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',4,4,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(b'\0'+bytes([v,v,v])*4 for v in [255,230,215,200])))+chunk(b'IEND',b'')
def generate(name):
    data=bytearray()
    nodes=[]; views=[]; acc=[]; meshes=[]; mats=[]; animations=[]
    g=dict(asset=dict(version='2.0',generator='GameLL fixture'),scene=0,scenes=[dict(nodes=[0])],nodes=nodes,meshes=meshes,materials=mats,accessors=acc,bufferViews=views,textures=[dict(source=0)])
    def view(b):
        data.extend(bytes(-len(data)%4))
        views.append(dict(buffer=0,byteOffset=len(data),byteLength=len(b))); data.extend(b)
        return len(views)-1
    def add(rows,fmt='f'):
        n=len(rows[0]);v=view(b''.join(struct.pack('<'+str(n)+fmt,*r) for r in rows))
        a=dict(bufferView=v,componentType={'H':5123,'f':5126}[fmt],type={1:'SCALAR',2:'VEC2',3:'VEC3',4:'VEC4',16:'MAT4'}[n],count=len(rows))
        if n in [1,3]:a.update(min=list(map(min,zip(*rows))),max=list(map(max,zip(*rows))))
        acc.append(a);return len(acc)-1
    g['images']=[dict(bufferView=view(png),mimeType='image/png')]
    def node(label,parent=None,t=(0,0,0)):
        i=len(nodes);nodes.append(dict(name=label,translation=t))
        if parent is not None:nodes[parent].setdefault('children',[]).append(i)
        return i
    def box(parent,t,size,color,skin=False):
        i=node('part'+str(len(meshes)),parent,t)
        verts=[(x*size[0]/2,y*size[1]/2+(0.5 if skin else 0),z*size[2]/2) for z in (-1,1) for y in (-1,1) for x in (-1,1)]
        faces=[[4,5,7,6],[1,0,2,3],[0,4,6,2],[5,1,3,7],[6,7,3,2],[0,1,5,4]]
        vs=[verts[k] for f in faces for k in f]
        attrs=dict(POSITION=add(vs),TEXCOORD_0=add([(0,1),(1,1),(1,0),(0,0)]*6))
        if skin:
            attrs.update(JOINTS_0=add([(0,1,0,0)]*24,'H'),WEIGHTS_0=add([(1-y,y,0,0) for x,y,z in vs]))
            nodes[i]['skin']=0
        nodes[i]['mesh']=len(meshes)
        meshes.append(dict(primitives=[dict(attributes=attrs,indices=add([(k*4+j,) for k in range(6) for j in [0,1,2,0,2,3]],'H'),material=len(mats))]))
        mats.append(dict(pbrMetallicRoughness=dict(baseColorTexture=dict(index=0),baseColorFactor=[v/255 for v in bytes.fromhex(color)]+[1],metallicFactor=0)))
    def clip(label,tracks,duration=1):
        a=dict(name=label,channels=[],samplers=[])
        for target,path,values in tracks:
            a['channels'].append(dict(target=dict(node=target,path=path),sampler=len(a['samplers'])))
            a['samplers'].append(dict(input=add([(duration*i/(len(values)-1),) for i in range(len(values))]),output=add(values)))
        animations.append(a)
    def rx(a):return (math.sin(a/2),0,0,math.cos(a/2))
    if name in ['pistol','rifle']:
        r=node('weapon_root'); length=.54 if name=='pistol' else .86
        box(r,(0,0,length/2),(.14,.16,length),'566873');box(r,(0,-.12,.04),(.11,.24,.14),'202537')
        for label,z in [('muzzle',length),('grip_l',.3),('grip_r',0),('magazine_socket',.14)]:node(label,r,(0,0,z))
    elif name=='crate':
        r=node('root');box(r,(0,.38,0),(.9,.76,.9),'a76537')
        for y in [.08,.66]:box(r,(0,y,0),(.95,.09,.95),'e7b963')
    elif name=='skin':
        r=node('root');b=node('joint',r,(0,.5,0));box(r,(0,0,0),(.5,1,.4),'65ddeb',True)
        g['skins']=[dict(joints=[r,b],skeleton=r,inverseBindMatrices=add([(1,0,0,0,0,1,0,0,0,0,1,0,0,y,0,1) for y in [0,-.5]]))]
        clip('bend',[(b,'rotation',[rx(0),rx(1.4),rx(0)])])
    else:
        r=node('root');p=node('pelvis',r,(0,.84,0));s=node('spine',p,(0,.12,0));c=node('chest',s,(0,.28,0))
        box(p,(0,.03,0),(.49,.24,.31),'263244');box(s,(0,.23,0),(.53,.48,.32),'c74336')
        box(c,(0,.1,.17),(.33,.09,.04),'e6cf91')
        h=node('head',node('neck',c,(0,.21,0)),(0,.19,0))
        box(h,(0,0,0),(.39,.39,.39),'f3bd97');box(h,(0,.16,-.03),(.44,.16,.46),'242135')
        box(h,(0,-.01,-.16),(.44,.33,.2),'282138');box(h,(0,.02,.2),(.31,.065,.03),'231e29')
        legs=[]
        for side,x in [('r',-.16),('l',.16)]:
            thigh=node('thigh_'+side,p,(x,0,0));legs.append(thigh)
            shin=node('shin_'+side,thigh,(0,-.38,0));foot=node('foot_'+side,shin,(0,-.38,0))
            box(thigh,(0,-.18,0),(.21,.41,.26),'35475e');box(shin,(0,-.18,0),(.2,.37,.24),'202636');box(foot,(0,0,.06),(.23,.16,.36),'151827')
            arm=node('upper_arm_'+side,node('clavicle_'+side,c),(x*2,.07,0));box(arm,(0,-.06,.13),(.15,.21,.34),'ac352e')
            fore=node('forearm_'+side,arm,(0,-.09,.29));box(fore,(-x*.5,0,.13),(.2,.15,.3),'353743')
            hand=node('hand_'+side,fore,(-x,0,.28));box(hand,(0,0,0),(.16,.16,.17),'e7af8e')
            if side=='r':node('weapon_socket',hand,(0,.06,.04))
        for label,amp,sec in [('idle',.035,2),('walk',.45,1),('run',.75,.6),('aim',.01,1),('shoot',-.19,.18),('reload',.5,1),('melee',.55,.5),('hurt',-.45,.45),('death',1.45,1),('interact',.35,.8)]:
            tracks=[(s,'rotation',[rx(0),rx(amp if label not in ('walk','run') else .09),rx(amp if label=='death' else 0)])]
            if label in ('walk','run'):
                for j,k in enumerate(legs):
                    v=amp*(-1)**j;tracks.append((k,'rotation',[rx(-v),rx(v),rx(-v)]))
            clip(label,tracks,sec)
    if animations:g['animations']=animations
    g['buffers']=[dict(byteLength=len(data))]
    js=json.dumps(g,separators=(',',':')).encode();js+=b' '*(-len(js)%4);data.extend(bytes(-len(data)%4))
    (out/(name+'.glb')).write_bytes(struct.pack('<4sIII4s',b'glTF',2,28+len(js)+len(data),len(js),b'JSON')+js+struct.pack('<I4s',len(data),b'BIN\0')+data)
    if name=='crate':
        g['buffers'][0]['uri']='data:application/octet-stream;base64,'+base64.b64encode(data).decode()
        (out/'crate.gltf').write_text(json.dumps(g))
        g['images']=[dict(uri='not_found.png')]
        (out/'missing.gltf').write_text(json.dumps(g))
for name in ['agent','crate','skin','pistol','rifle']:generate(name)

~~~


## Реализация 2

Renderer::draw использует OpenGL совместимости и sf::Shader. Для вершин выбраны стандартные массивы, 3 канала текстурных координат передают UV, номера суставов и веса. CMake уже линкует OpenGL. Hybrid.StaticAndState проверяет цвет ящика, прозрачный угол и зелёный квадрат SFML. Чёрный кадр требует проверки GLSL и depth.

Создать `src/Model3D/Renderer.cpp`

~~~cpp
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

~~~

Создать `src/Model3D/Renderer.h`

~~~cpp
#pragma once
#include "Model.h"
#include <SFML/Graphics.hpp>
namespace model3d {
struct Style {
    unsigned resolution = 128;
    float scale = 32, pitch = 32, rotation = 0, ambient = 1;
    bool smooth = false, dither = false;
    sf::Vector2f offset{};
    sf::Vector2f project(vec3 p) const;
    sf::FloatRect bounds(sf::Vector2f anchor) const;
};
struct Pose {
    Asset asset;
    std::vector<mat4> global;
    explicit Pose(Asset source);
};
struct Draw {
    const Pose &pose;
    mat4 root{1};
};
class Renderer {
    struct Impl;
    std::unique_ptr<Impl> impl;

  public:
    Renderer();
    ~Renderer();
    size_t calls = 0;
    bool draw(sf::RenderTarget &target, sf::Vector2f anchor, const Style &style,
              const std::vector<Draw> &draws);
};
} // namespace model3d

~~~

Создать `tests/Integration/Model3DTests.cpp`

~~~cpp
#ifdef GAMELL_ENABLE_3D
#include <gtest/gtest.h>
#include "Model3D/Renderer.h"
#include <SFML/OpenGL.hpp>
TEST(Hybrid, StaticAndState) {
    sf::RenderTexture target;
    ASSERT_TRUE(target.create(160, 160));
    target.clear(sf::Color::Blue);
    model3d::Renderer renderer;
    model3d::Pose crate(model3d::load("Assets/Models/crate.glb"));
    std::cout << glGetString(GL_VERSION) << " " << glGetString(GL_RENDERER) << std::endl;
    ASSERT_TRUE(renderer.draw(target, {80, 90}, {}, {{crate}}));
    sf::RectangleShape square({8, 8});
    square.setFillColor(sf::Color::Green);
    target.draw(square);
    target.display();
    auto img = target.getTexture().copyToImage();
    EXPECT_GT(img.getPixel(80, 80).r, 70);
    EXPECT_EQ(img.getPixel(2, 2), sf::Color::Green);
    EXPECT_EQ(img.getPixel(45, 50), sf::Color::Blue);
    EXPECT_EQ(renderer.calls, 4u);
}
#endif

~~~


## Реализация 2.1

Первая проверка показала синий фон даже вместо контрольного квадрата. Деактивировать FBO и синхронизировать внутренний кэш SFML после popGLStates.

Изменить `src/Model3D/Renderer.cpp`

~~~diff
--- a/src/Model3D/Renderer.cpp
+++ b/src/Model3D/Renderer.cpp
@@ -56,6 +56,7 @@
     ~State() {
         target.setActive(true);
         target.popGLStates();
+        target.resetGLStates();
         gl.BindBuffer(arrayBuffer, vbo);
         gl.BindBuffer(indexBuffer, ibo);
         gl.UseProgram(program);
@@ -250,6 +251,7 @@
         p.gl.BindBuffer(indexBuffer, 0);
         sf::Shader::bind(nullptr);
         rt->display();
+        rt->setActive(false);
     }
     {
         MODEL_ZONE("Renderer3D::Composite");

~~~


## Реализация 3

Подключить DrawModel в S_Renderer, чтобы пользоваться одним renderer в игре и GUI. Подключение к конкретным ID выполняется после регистрации типа на шаге 4. Тест CameraAndOcclusion проверяет вид с переносом и двойным зумом, перекрытие стеной. При несовпадении убедитесь, что view принадлежит текущему target. Новых зависимостей нет.

Изменить `src/S_Renderer.cpp`

~~~diff
--- a/src/S_Renderer.cpp
+++ b/src/S_Renderer.cpp
@@ -242,3 +242,10 @@
     }
     i_target.draw(m_shadow, sf::BlendAlpha);
 }
+
+#ifdef GAMELL_ENABLE_3D
+bool S_Renderer::DrawModel(sf::RenderTarget &target, sf::Vector2f anchor, const model3d::Style &style,
+                           const std::vector<model3d::Draw> &parts) {
+    return m_models.draw(target, anchor, style, parts);
+}
+#endif

~~~

Изменить `src/S_Renderer.h`

~~~diff
--- a/src/S_Renderer.h
+++ b/src/S_Renderer.h
@@ -4,6 +4,10 @@
 #include "Directions.h"
 #include "C_SpriteSheet.h"

+
+#ifdef GAMELL_ENABLE_3D
+#include "Model3D/Renderer.h"
+#endif

 class S_Renderer : public S_Base {
 public:
@@ -40,7 +44,14 @@
     // Soft shadows under characters and items (on by default).
     void SetContactShadows(bool i_on) { m_contactShadows = i_on; }

+#ifdef GAMELL_ENABLE_3D
+    bool DrawModel(sf::RenderTarget &target, sf::Vector2f anchor, const model3d::Style &style,
+                   const std::vector<model3d::Draw> &parts);
+#endif
 private:
+#ifdef GAMELL_ENABLE_3D
+    model3d::Renderer m_models;
+#endif
     void DrawContactShadow(sf::RenderTarget &i_target, sf::Vector2f i_feet, float i_radiusX);

     bool m_contactShadows = true;

~~~

Изменить `tests/Integration/Model3DTests.cpp`

~~~diff
--- a/tests/Integration/Model3DTests.cpp
+++ b/tests/Integration/Model3DTests.cpp
@@ -21,3 +21,25 @@
     EXPECT_EQ(renderer.calls, 4u);
 }
 #endif
+#ifdef GAMELL_ENABLE_3D
+#include "S_Renderer.h"
+TEST(Hybrid, CameraAndOcclusion) {
+    SystemManager systems;
+    auto renderer = systems.GetSystem<S_Renderer>(System::Renderer);
+    sf::RenderTexture target;
+    ASSERT_TRUE(target.create(160, 160));
+    target.setView(sf::View({220.f, 130.f}, {80.f, 80.f}));
+    model3d::Pose crate(model3d::load("Assets/Models/crate.glb"));
+    target.clear(sf::Color::Blue);
+    ASSERT_TRUE(renderer->DrawModel(target, {220, 140}, {}, {{crate}}));
+    sf::RectangleShape wall({20, 20});
+    wall.setPosition(220, 120);
+    wall.setFillColor(sf::Color::Green);
+    target.draw(wall);
+    target.display();
+    auto img = target.getTexture().copyToImage();
+    EXPECT_GT(img.getPixel(70, 80).r, 70);
+    EXPECT_EQ(img.getPixel(90, 80), sf::Color::Green);
+    EXPECT_EQ(img.getPixel(35, 80), sf::Color::Blue);
+}
+#endif

~~~


## Реализация 4

Добавить ID после NPC и альтернативное требование к системе. EntityManagerNew открывает ресурс после разбора строки. Сохранить SheetAnimation для игрового персонажа, при отказе загрузки использовать его картинку. Скопируйте DEMO.map в HYBRID.map и замените строку Operative на четыре строки из примера. Проверить LifetimeCacheReload и запуск --map HYBRID. Если отсутствует ID, проверить маску Attributes. CMake собирает новые cpp автоматически.

Создать `Assets/Entities/Agent3D.entity`

~~~text
Name Agent3D
Attributes 162815
|Component|ID|Indidividual attributes
|Position|ID|x|y|elevation|
Component 0 0 0 2
|SpriteSheet|SheetName|
Component 1 Operative
|State|Enum0-5 state|
Component 2 0
|Movable|velocityMax|m_speed.x|m_speed.y|Enum dir|
Component 3 120 3000 3000 0
|Controller|
Component 4
|Collidable|m_AABB.width|m_AABB.height|m_offset.x|m_offset.y|Origin|
Component 5 38 64 5 5 1
|SoundEmitter|sound|
Component 6 Attack_Melee=MeleeSwing:1
|SoundListener
Component 7
|LightSource|radius|r|g|b|intensity|
Component 8 240 255 226 170 1.0
|Particles|rate|lifetime|speed|spreadDegrees|size|r|g|b|
Component 9 18 1.6 34 70 3 255 170 90
|Inventory for Now No Parameters|
Component 11
Component 12 0
Component 14
Component 17 agent.glb 37 0 33 0

~~~

Создать `Assets/Entities/Crate3D.entity`

~~~text
Name Crate3D
Attributes 131073
Component 0 0 0 3
Component 17 crate.glb 32 0 0 25

~~~

Создать `Assets/Entities/Guard3D.entity`

~~~text
Name Guard3D
Attributes 131073
Component 0 0 0 3
Component 17 agent.glb 32 0 0 25

~~~

Создать `Assets/Entities/Skin3D.entity`

~~~text
Name Skin3D
Attributes 131073
Component 0 0 0 3
Component 17 skin.glb 32 0 0 25

~~~

Создать `Assets/maps/HYBRID.map`

Воспроизведение данных описано в начале инструкции и в разделе 04.

Изменить `src/ECS_Types.h`

~~~diff
--- a/src/ECS_Types.h
+++ b/src/ECS_Types.h
@@ -1,13 +1,23 @@
 #pragma once
 using ComponentType = unsigned int;
+#ifdef GAMELL_ENABLE_3D
+#define N_COMPONENT_TYPES 18
+#else
 #define N_COMPONENT_TYPES 16
+#endif

 enum class Component {
     Position = 0, SpriteSheet, State, Movable, Controller, Collidable, SoundEmitter, SoundListener,
-    LightSource, Particles,/*made only for actors for now >*/ Interactable, Inventory, Type, HP, Weapon, NPC
+    LightSource, Particles,/*made only for actors for now >*/ Interactable, Inventory, Type, HP, Weapon, NPC,
+#ifdef GAMELL_ENABLE_3D
+    Model3D = 17
+#endif
 };

 enum class System {
     Renderer = 0, Movement, Collision, Control, State, SheetAnimation, Sound, Lighting, Particles,
-    Interaction, Health, Weapon, NPC
+    Interaction, Health, Weapon, NPC,
+#ifdef GAMELL_ENABLE_3D
+    Model3DAnimation
+#endif
 };

~~~

Изменить `src/EntityManagerNew.cpp`

~~~diff
--- a/src/EntityManagerNew.cpp
+++ b/src/EntityManagerNew.cpp
@@ -1,3 +1,6 @@
+#ifdef GAMELL_ENABLE_3D
+#include "Model3D/ECS.h"
+#endif
 #include "EntityManagerNew.h"
 #include "SystemManager.h"
 #include "C_SpriteSheet.h"
@@ -21,6 +24,9 @@
                                                                          m_textureManager(i_textureMgr),
                                                                          m_inventoryManager(i_inventoryMgr),
                                                                          m_idCounter(0) {
+#ifdef GAMELL_ENABLE_3D
+    AddComponentType<C_Model3D>(Component::Model3D);
+#endif
     AddComponentType<C_Position>(Component::Position);
     AddComponentType<C_SpriteSheet>(Component::SpriteSheet);
     AddComponentType<C_State>(Component::State);
@@ -87,6 +93,13 @@
             C_Base *component = GetComponent<C_Base>(entityId, (Component) c_id);
             if (!component) { continue; }
             keystream >> *component;
+#ifdef GAMELL_ENABLE_3D
+            if (auto *model = dynamic_cast<C_Model3D *>(component)) {
+                auto *system = m_systems->GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
+                model->open(system->models, model->file);
+            }
+#endif
+
             if (component->getComponentType() == Component::SpriteSheet) {
                 C_SpriteSheet *sheet = (C_SpriteSheet *) component;
                 sheet->Create(m_textureManager);

~~~

Создать `src/Model3D/ECS.cpp`

~~~cpp
#include "ECS.h"
#include "Utilitites.h"
#include <iostream>
#include <filesystem>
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
    if (!(style.scale > 0))
        style.scale = 32;
}
bool C_Model3D::open(model3d::Manager &manager, const std::string &name) {
    try {
        auto next = std::make_unique<model3d::Pose>(manager.get(name));
        file = name;
        pose = std::move(next);
        return true;
    } catch (const std::exception &e) {
        std::cerr << "Model3D " << name << ": " << e.what() << "\n";
        return false;
    }
}
std::vector<model3d::Draw> C_Model3D::draws() const {
    if (!pose || !enabled)
        return {};
    return {{*pose, glm::rotate(glm::mat4(1), glm::radians(style.rotation), glm::vec3(0, 1, 0))}};
}
S_Model3DAnimation::S_Model3DAnimation(SystemManager *m) : S_Base(System::Model3DAnimation, m) {
    Bitmask mask;
    mask.turnOnBit(unsigned(Component::Model3D));
    mask.turnOnBit(unsigned(Component::Position));
    m_requiredComponents.push_back(mask);
}
void S_Model3DAnimation::Update(float) {}

~~~

Создать `src/Model3D/ECS.h`

~~~cpp
#pragma once
#include "Renderer.h"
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
    std::unique_ptr<model3d::Pose> pose;
    std::string file;
    bool enabled = true;
    void ReadIn(std::stringstream &stream) override;
    bool open(model3d::Manager &manager, const std::string &name);
    std::vector<model3d::Draw> draws() const;
};
class S_Model3DAnimation final : public S_Base {
  public:
    model3d::Manager models;
    explicit S_Model3DAnimation(SystemManager *manager);
    void Update(float dt) override;
    void Notify(const Message &) override {}
    void HandleEvent(const EntityId &, const EntityEvent &) override {}
    void LoadMaterial(const std::string &) override {}
    void LoadMaterials() override {}
};

~~~

Изменить `src/S_Renderer.cpp`

~~~diff
--- a/src/S_Renderer.cpp
+++ b/src/S_Renderer.cpp
@@ -1,3 +1,6 @@
+#ifdef GAMELL_ENABLE_3D
+#include "Model3D/ECS.h"
+#endif
 #include "S_Renderer.h"
 #include <cmath>
 #include "C_Interactable.h"
@@ -12,6 +15,12 @@
     req.turnOnBit((unsigned int) Component::SpriteSheet);
     m_requiredComponents.push_back(req);
     req.Clear();
+#ifdef GAMELL_ENABLE_3D
+    req.turnOnBit(unsigned(Component::Position));
+    req.turnOnBit(unsigned(Component::Model3D));
+    m_requiredComponents.push_back(req);
+#endif
+
     m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Direction_Changed, this);
 }

@@ -91,44 +100,32 @@
         auto *component = entities->GetComponent<C_SpriteSheet>(
             entity, Component::SpriteSheet);

-        if (!position || !component) {
-            continue;
-        }
-
-        SpriteSheet *sheet = component->GetSpriteSheet();
-        if (!sheet) {
-            continue;
-        }
-
-        // Actual bounds include the sprite's origin, scale and rotation.
-        if (!visible.intersects(sheet->GetSprite()->getGlobalBounds())) {
-            continue;
-        }
-
+        if (!position) { continue; }
+        SpriteSheet *sheet = component ? component->GetSpriteSheet() : nullptr;
         bool useParts = true;
-
-        auto *interaction = entities->GetComponent<C_Interactable>(
-            entity, Component::Interactable);
-
-        if (interaction &&
-            interaction->GetType() == InteractionType::Door) {
-            useParts = !interaction->GetDoorOpened();
-        }
-        // A soft contact shadow under characters and items grounds them in the
-        // scene instead of letting them float over the floor.
-        if (m_contactShadows && position->getElevation() == layer &&
-            !(interaction && interaction->GetType() == InteractionType::Door)) {
-            if (auto *body = entities->GetComponent<C_Collidable>(entity, Component::Collidable)) {
-                const sf::FloatRect box = body->GetCollidable();
-                DrawContactShadow(target, {box.left + box.width * 0.5f, box.top + box.height - 1.f}, box.width * 0.62f);
+        bool rendered = false;
+#ifdef GAMELL_ENABLE_3D
+        auto *model = entities->GetComponent<C_Model3D>(entity, Component::Model3D);
+        if (model && model->enabled && model->pose) {
+            if (position->getElevation() != layer ||
+                !visible.intersects(model->style.bounds(position->GetPosition()))) { continue; }
+            rendered = DrawModel(target, position->GetPosition(), model->style, model->draws());
+        }
+#endif
+        if (!rendered) {
+            if (!sheet || !visible.intersects(sheet->GetSprite()->getGlobalBounds())) { continue; }
+            auto *interaction = entities->GetComponent<C_Interactable>(entity, Component::Interactable);
+            const bool door = interaction && interaction->GetType() == InteractionType::Door;
+            if (door) { useParts = !interaction->GetDoorOpened(); }
+            if (m_contactShadows && position->getElevation() == layer && !door) {
+                if (auto *body = entities->GetComponent<C_Collidable>(entity, Component::Collidable)) {
+                    const auto box = body->GetCollidable();
+                    DrawContactShadow(target, {box.left + box.width * 0.5f, box.top + box.height - 1.f},
+                                      box.width * 0.62f);
+                }
             }
-        }
-        sheet->DrawOnLayer(
-            target,
-            position->getElevation(),
-            layer,
-            useParts
-        );
+            sheet->DrawOnLayer(target, position->getElevation(), layer, useParts);
+        }
         auto *collidable = entities->GetComponent<C_Collidable>(entity, Component::Collidable);
         auto *health = entities->GetComponent<C_HP>(entity, Component::HP);
         //for rendering hitboxes

~~~

Изменить `src/SystemManager.cpp`

~~~diff
--- a/src/SystemManager.cpp
+++ b/src/SystemManager.cpp
@@ -1,3 +1,6 @@
+#ifdef GAMELL_ENABLE_3D
+#include "Model3D/ECS.h"
+#endif
 #include "SystemManager.h"
 #include "EntityManagerNew.h"
 #include "S_Base.h"
@@ -16,6 +19,9 @@
 #include "S_NPC.h"

 SystemManager::SystemManager() : m_entityManager(nullptr), m_context(nullptr) {
+#ifdef GAMELL_ENABLE_3D
+    m_systems[System::Model3DAnimation] = new S_Model3DAnimation(this);
+#endif
     m_systems[System::Control] = new S_Control(this);
     m_systems[System::Movement] = new S_Movement(this);
     m_systems[System::State] = new S_State(this);

~~~

Изменить `tests/Integration/Model3DTests.cpp`

~~~diff
--- a/tests/Integration/Model3DTests.cpp
+++ b/tests/Integration/Model3DTests.cpp
@@ -43,3 +43,29 @@
     EXPECT_EQ(img.getPixel(35, 80), sf::Color::Blue);
 }
 #endif
+#ifdef GAMELL_ENABLE_3D
+#include "Model3D/ECS.h"
+TEST(Hybrid, LifetimeCacheReload) {
+    SystemManager systems;
+    EntityManagerNew entities(&systems);
+    systems.SetEntityManager(&entities);
+    auto renderer = systems.GetSystem<S_Renderer>(System::Renderer);
+    auto get = [&](int id) { return entities.GetComponent<C_Model3D>(id, Component::Model3D); };
+    int a = entities.AddEntity("Guard3D"), b = entities.AddEntity("Guard3D");
+    ASSERT_NE(get(a), nullptr);
+    ASSERT_TRUE(get(a)->pose);
+    ASSERT_TRUE(get(b)->pose);
+    auto first = get(a)->pose->asset;
+    EXPECT_EQ(first, get(b)->pose->asset);
+    EXPECT_NE(get(a)->pose, get(b)->pose);
+    EXPECT_TRUE(renderer->HasEntity(a));
+    std::weak_ptr<const model3d::Resource> weak = first;
+    first.reset();
+    EXPECT_TRUE(entities.RemoveEntity(a));
+    EXPECT_FALSE(renderer->HasEntity(a));
+    EXPECT_FALSE(weak.expired());
+    EXPECT_TRUE(entities.RemoveEntity(b));
+    EXPECT_TRUE(weak.expired());
+    EXPECT_TRUE(get(entities.AddEntity("Guard3D"))->pose);
+}
+#endif

~~~


## Реализация 5

Реализовать Layer, Instance и выбор по C_State. Применять TRS родителей до детей и slerp для LINEAR. Для CUBICSPLINE касательные масштабировать длительностью сегмента. GLSL уже принимает globalJoint * inverseBind, не умножать повторно на матрицу mesh. Запустить Model3D.* и проверить середину поворота и остановку death. При неподвижном узле проверить clip.idle. CMake без изменений.

Изменить `Assets/Entities/Skin3D.entity`

~~~diff
--- a/Assets/Entities/Skin3D.entity
+++ b/Assets/Entities/Skin3D.entity
@@ -1,4 +1,4 @@
 Name Skin3D
 Attributes 131073
 Component 0 0 0 3
-Component 17 skin.glb 32 0 0 25
+Component 17 skin.glb 32 0 0 25 clip.idle=bend

~~~

Создать `src/Model3D/Animation.cpp`

~~~cpp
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
void Instance::update(float seconds) {
    MODEL_ZONE("Animation3D::Update");
    float dt = paused ? 0 : std::max(0.f, seconds * speed);
    base.update(*asset, dt);
    {
        MODEL_ZONE("Skeleton3D::UpdatePose");
        local = base.local;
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

~~~

Создать `src/Model3D/Animation.h`

~~~cpp
#pragma once
#include "Renderer.h"
namespace model3d {
using Locals = std::vector<TRS>;
vec4 sample(const Track &track, float time);
struct Layer {
    int clip = -1;
    float time = 0, fade = 0, elapsed = 0;
    bool loop = true;
    Locals from, local;
    void play(const Resource &resource, int next, bool repeat, float transition);
    void update(const Resource &resource, float dt);
};
struct Instance : Pose {
    explicit Instance(Asset resource);
    Layer base;
    float speed = 1;
    bool paused = false;
    Locals local;
    void update(float seconds);
    void matrices();
};
} // namespace model3d

~~~

Изменить `src/Model3D/ECS.cpp`

~~~diff
--- a/src/Model3D/ECS.cpp
+++ b/src/Model3D/ECS.cpp
@@ -17,12 +17,23 @@
 }
 void C_Model3D::ReadIn(std::stringstream &stream) {
     stream >> file >> style.scale >> style.offset.x >> style.offset.y >> style.rotation;
+    std::string token;
+    while (stream >> token) {
+        auto split = token.find('=');
+        if (split == std::string::npos)
+            continue;
+        auto key = token.substr(0, split), value = token.substr(split + 1);
+        if (key.rfind("clip.", 0) == 0)
+            clips[key.substr(5)] = value;
+        if (key.rfind("bone.", 0) == 0)
+            aliases[key.substr(5)] = value;
+    }
     if (!(style.scale > 0))
         style.scale = 32;
 }
 bool C_Model3D::open(model3d::Manager &manager, const std::string &name) {
     try {
-        auto next = std::make_unique<model3d::Pose>(manager.get(name));
+        auto next = std::make_unique<model3d::Instance>(manager.get(name));
         file = name;
         pose = std::move(next);
         return true;
@@ -42,4 +53,60 @@
     mask.turnOnBit(unsigned(Component::Position));
     m_requiredComponents.push_back(mask);
 }
-void S_Model3DAnimation::Update(float) {}
+
+int C_Model3D::node(const std::string &name) const {
+    return pose ? pose->asset->find(aliases.count(name) ? aliases.at(name) : name) : -1;
+}
+int C_Model3D::clip(const std::string &semantic) const {
+    return pose ? pose->asset->clip(clips.count(semantic) ? clips.at(semantic) : semantic) : -1;
+}
+namespace {
+std::string action(EntityState state) {
+    switch (state) {
+    case EntityState::Walking:
+        return "walk";
+    case EntityState::Run:
+    case EntityState::Run_Crouch:
+        return "run";
+    case EntityState::Targeting:
+    case EntityState::Targeting_Run:
+        return "aim";
+    case EntityState::Attack_Gun:
+    case EntityState::Attack_Crouch:
+        return "shoot";
+    case EntityState::Attack_Melee:
+        return "melee";
+    case EntityState::Reload:
+        return "reload";
+    case EntityState::Hurt:
+        return "hurt";
+    case EntityState::Dying:
+        return "death";
+    case EntityState::Interacted:
+        return "interact";
+    default:
+        return "idle";
+    }
+}
+} // namespace
+void S_Model3DAnimation::Update(float dt) {
+    auto *e = m_systemMgr->GetEntityManager();
+    for (auto id : m_entities) {
+        auto &c = *e->GetComponent<C_Model3D>(id, Component::Model3D);
+        if (!c.pose || !c.enabled)
+            continue;
+        auto &a = *c.pose;
+        auto *state = e->GetComponent<C_State>(id, Component::State);
+        auto name = state ? action(state->GetState()) : "idle";
+        bool loop = name == "idle" || name == "walk" || name == "run" || name == "aim";
+        int index = c.clip(name);
+        if (index < 0)
+            index = c.clip("idle");
+        if (!c.preview.empty()) {
+            index = a.asset->clip(c.preview);
+            loop = true;
+        }
+        a.base.play(*a.asset, index, loop, .12f);
+        a.update(dt);
+    }
+}

~~~

Изменить `src/Model3D/ECS.h`

~~~diff
--- a/src/Model3D/ECS.h
+++ b/src/Model3D/ECS.h
@@ -1,5 +1,5 @@
 #pragma once
-#include "Renderer.h"
+#include "Animation.h"
 #include "S_Base.h"
 namespace model3d {
 class Manager {
@@ -13,8 +13,12 @@
   public:
     C_Model3D() : C_Base(Component::Model3D) {}
     model3d::Style style;
-    std::unique_ptr<model3d::Pose> pose;
+    std::unique_ptr<model3d::Instance> pose;
     std::string file;
+    std::unordered_map<std::string, std::string> clips, aliases;
+    std::string preview;
+    int clip(const std::string &semantic) const;
+    int node(const std::string &name) const;
     bool enabled = true;
     void ReadIn(std::stringstream &stream) override;
     bool open(model3d::Manager &manager, const std::string &name);

~~~

Изменить `tests/Unit/Model3DTests.cpp`

~~~diff
--- a/tests/Unit/Model3DTests.cpp
+++ b/tests/Unit/Model3DTests.cpp
@@ -35,3 +35,50 @@
     EXPECT_EQ(a->parts[0].skin, 0);
 }
 #endif
+#ifdef GAMELL_ENABLE_3D
+#include "Model3D/Animation.h"
+TEST(Model3D, BindAndParent) {
+    auto r = load("Assets/Models/skin.glb");
+    Instance a(r);
+    auto j = r->find("joint");
+    EXPECT_FLOAT_EQ((a.global[j] * r->skins[0].inverseBind[1])[3].y, 0);
+    a.local[0].translation.x = 3;
+    a.matrices();
+    EXPECT_FLOAT_EQ(a.global[j][3].x, 3);
+    a.base.play(*r, 0, false, 0);
+    a.update(.5);
+    EXPECT_NEAR(a.global[j][1].z, std::sin(1.4f), 1e-5);
+}
+TEST(Model3D, QuaternionAndCurves) {
+    Track t{0, Path::Rotation, Mode::Linear, {0, 1}, {{0, 0, 0, 1}, {0, 1, 0, 0}}};
+    EXPECT_NEAR(sample(t, .5).y, .7071068, 1e-5);
+    t.mode = Mode::Step;
+    EXPECT_EQ(sample(t, .8).y, 0);
+    t.mode = Mode::Cubic;
+    t.path = Path::Translation;
+    t.values = {vec4(0), vec4(0), vec4(0), vec4(0), vec4(1), vec4(0)};
+    EXPECT_FLOAT_EQ(sample(t, .5).x, .5);
+}
+TEST(Model3D, LoopAndBlend) {
+    auto r = load("Assets/Models/agent.glb");
+    Instance a(r), b(r);
+    a.base.play(*r, r->clip("walk"), true, 0);
+    a.speed = 2;
+    a.update(.625);
+    EXPECT_FLOAT_EQ(a.base.time, .25);
+    EXPECT_EQ(b.base.time, 0);
+    int thigh = r->find("thigh_l");
+    a.update(.125);
+    float angle = glm::angle(a.local[thigh].rotation);
+    a.base.play(*r, r->clip("idle"), true, .4);
+    a.update(.1);
+    EXPECT_NEAR(glm::angle(a.local[thigh].rotation), angle * .5, 1e-5);
+    a.paused = true;
+    a.update(1);
+    EXPECT_FLOAT_EQ(a.base.time, .2);
+    a.paused = false;
+    a.base.play(*r, r->clip("death"), false, 0);
+    a.update(4);
+    EXPECT_EQ(a.base.time, 1);
+}
+#endif

~~~


## Реализация 6

Нижний слой продолжает шаг, пока маска верхнего слоя смешивает действие. Ограничиваем скручивание, остаток передаём тазу. Учитываем вертикальное сжатие sin(pitch). Проверка AimAndMask проецирует 32 направления и проверяет знак. При зеркальном движении проверить +Z. CMake без изменений.

Изменить `src/Model3D/Animation.cpp`

~~~diff
--- a/src/Model3D/Animation.cpp
+++ b/src/Model3D/Animation.cpp
@@ -74,6 +74,30 @@
     }
 }
 Instance::Instance(Asset r) : Pose(std::move(r)) { reset(*asset, local); }
+void Instance::setMask(int node) {
+    if (node == spine)
+        return;
+    spine = node;
+    mask.assign(asset->nodes.size(), false);
+    for (int i : asset->order) {
+        int p = asset->nodes[i].parent;
+        mask[i] = i == node || (p >= 0 && mask[p]);
+    }
+}
+void Instance::face(sf::Vector2f motion, sf::Vector2f aim, float pitch) {
+    auto heading = [pitch](sf::Vector2f d) { return std::atan2(d.x * std::sin(radians(pitch)), d.y); };
+    bool moving = motion.x * motion.x + motion.y * motion.y > 1.f;
+    if (moving)
+        yaw = heading(motion);
+    twist = 0;
+    if (aim != sf::Vector2f{}) {
+        float desired = heading(aim);
+        if (moving && spine >= 0) {
+            twist = std::clamp(std::remainder(desired - yaw, 6.2831853f), -1.25f, 1.25f);
+        }
+        yaw = desired - twist;
+    }
+}
 void Instance::update(float seconds) {
     MODEL_ZONE("Animation3D::Update");
     float dt = paused ? 0 : std::max(0.f, seconds * speed);
@@ -81,6 +105,23 @@
     {
         MODEL_ZONE("Skeleton3D::UpdatePose");
         local = base.local;
+    }
+    {
+        MODEL_ZONE("ProceduralAnimation3D::Update");
+        if (spine >= 0) {
+            weight = std::clamp(weight + (upper.clip < 0 ? -1.f : 1.f) * dt * 10.f, 0.f, 1.f);
+            if (upper.clip >= 0)
+                upper.update(*asset, dt);
+            if (weight > 0 && !upper.local.empty()) {
+                for (size_t i = 0; i < local.size(); ++i)
+                    if (mask[i])
+                        local[i] = blend(local[i], upper.local[i], weight);
+            }
+            auto &torso = local[spine];
+            torso.rotation =
+                angleAxis(twist, vec3(0, 1, 0)) * torso.rotation * angleAxis(-recoil, vec3(1, 0, 0));
+        }
+        recoil *= std::exp(-dt * 17.f);
     }
     matrices();
 }

~~~

Изменить `src/Model3D/Animation.h`

~~~diff
--- a/src/Model3D/Animation.h
+++ b/src/Model3D/Animation.h
@@ -13,7 +13,12 @@
 };
 struct Instance : Pose {
     explicit Instance(Asset resource);
-    Layer base;
+    Layer base, upper;
+    std::vector<bool> mask;
+    int spine = -1;
+    float weight = 0, yaw = 0, twist = 0, recoil = 0;
+    void setMask(int node);
+    void face(sf::Vector2f motion, sf::Vector2f aim, float pitch);
     float speed = 1;
     bool paused = false;
     Locals local;

~~~

Изменить `src/Model3D/ECS.cpp`

~~~diff
--- a/src/Model3D/ECS.cpp
+++ b/src/Model3D/ECS.cpp
@@ -1,5 +1,7 @@
 #include "ECS.h"
 #include "Utilitites.h"
+#include "C_Movable.h"
+#include "C_Weapon.h"
 #include <iostream>
 #include <filesystem>
 model3d::Asset model3d::Manager::get(const std::string &path) {
@@ -45,7 +47,7 @@
 std::vector<model3d::Draw> C_Model3D::draws() const {
     if (!pose || !enabled)
         return {};
-    return {{*pose, glm::rotate(glm::mat4(1), glm::radians(style.rotation), glm::vec3(0, 1, 0))}};
+    return {{*pose, glm::rotate(glm::mat4(1), pose->yaw + glm::radians(style.rotation), glm::vec3(0, 1, 0))}};
 }
 S_Model3DAnimation::S_Model3DAnimation(SystemManager *m) : S_Base(System::Model3DAnimation, m) {
     Bitmask mask;
@@ -98,6 +100,30 @@
         auto &a = *c.pose;
         auto *state = e->GetComponent<C_State>(id, Component::State);
         auto name = state ? action(state->GetState()) : "idle";
+        a.setMask(c.node("spine"));
+        auto *move = e->GetComponent<C_Movable>(id, Component::Movable);
+        auto *weapon = e->GetComponent<C_Weapon>(id, Component::Weapon);
+        sf::Vector2f motion = move ? move->GetVelocity() : sf::Vector2f{};
+        sf::Vector2f aim{};
+        int upper = -1;
+        if (c.preview.empty() &&
+            (name == "aim" || name == "shoot" || name == "reload" || name == "melee" || name == "interact")) {
+            if (weapon && (name == "aim" || name == "shoot" || name == "reload")) {
+                auto *reticle = weapon->GetAim();
+                aim = reticle->getTransform().transformPoint(reticle->getSize() * .5f) -
+                      e->GetComponent<C_Position>(id, Component::Position)->GetPosition();
+            }
+            if (a.spine >= 0 && c.clip(name) >= 0) {
+                upper = c.clip(name);
+                name = std::hypot(motion.x, motion.y) > 1.f
+                           ? (state && state->GetState() == EntityState::Targeting_Run ? "run" : "walk")
+                           : "idle";
+            }
+        }
+        if (move && motion == sf::Vector2f{} && aim == sf::Vector2f{} && c.preview.empty())
+            a.yaw = glm::radians(90.f - 45.f * int(move->GetDirection()));
+        a.face(motion, aim, c.style.pitch);
+        a.upper.play(*a.asset, upper, upper == c.clip("aim"), .08f);
         bool loop = name == "idle" || name == "walk" || name == "run" || name == "aim";
         int index = c.clip(name);
         if (index < 0)

~~~

Изменить `tests/Unit/Model3DTests.cpp`

~~~diff
--- a/tests/Unit/Model3DTests.cpp
+++ b/tests/Unit/Model3DTests.cpp
@@ -82,3 +82,24 @@
     EXPECT_EQ(a.base.time, 1);
 }
 #endif
+#ifdef GAMELL_ENABLE_3D
+TEST(Model3D, AimAndMask) {
+    auto r = load("Assets/Models/agent.glb");
+    Instance a(r);
+    a.setMask(r->find("spine"));
+    EXPECT_FALSE(a.mask[r->find("thigh_l")]);
+    EXPECT_TRUE(a.mask[r->find("weapon_socket")]);
+    Style s;
+    for (int k = 0; k < 32; ++k) {
+        float angle = k * glm::radians(11.25f);
+        sf::Vector2f aim(std::cos(angle), std::sin(angle));
+        a.face({30, 0}, aim, s.pitch);
+        auto dir = s.project({std::sin(a.yaw + a.twist), 0, std::cos(a.yaw + a.twist)});
+        EXPECT_NEAR(dir.x * aim.y - dir.y * aim.x, 0, 1e-4);
+        EXPECT_GT(dir.x * aim.x + dir.y * aim.y, 0);
+    }
+    a.recoil = .2f;
+    a.update(.1f);
+    EXPECT_LT(a.recoil, .05);
+}
+#endif

~~~


## Реализация 7

Подключить мировые координаты через S_Model3DAnimation и legacyAttachment. Смещение хранится в модели, но решение о попадании остаётся в TryFire. Для отсутствующих MP3 выбраны существующие WAV и .sound, убраны только устаревшие исключения из known_missing. Проверить ModelSocketsFollowAimAndInventory и все Content. При пропаже ствола проверить строковый ID из Items.cfg и точное имя сокета. CMake без изменений.

Изменить `Assets/Entities/Agent3D.entity`

~~~diff
--- a/Assets/Entities/Agent3D.entity
+++ b/Assets/Entities/Agent3D.entity
@@ -25,4 +25,4 @@
 Component 11
 Component 12 0
 Component 14
-Component 17 agent.glb 37 0 33 0
+Component 17 agent.glb 37 0 33 0 weapon.WeaponDefault=pistol.glb weapon.Shotgun=rifle.glb weapon.SMG=rifle.glb

~~~

Изменить `nav/Weapons.cfg`

~~~diff
--- a/nav/Weapons.cfg
+++ b/nav/Weapons.cfg
@@ -22,7 +22,7 @@
 |  damage=95            damage at the centre of the blast (hurts the player too)
 |  throw_range=260      furthest the grenade lands; it bounces and rolls on from there
 |  reload_sound=<name>  played when the pin is pulled; bounce_sound when it hits the floor or a wall
-WeaponDefault name=Пистолет fire=single damage=20 range=700 falloff_start=0.6 falloff_min=0.6 interval=0.28 pellets=1 spread=2.5 move_spread=2.0 magazine=12 reload=1.3 ammo=none tracer=255,214,150 recoil=0.16 flash=1.0 sound=WeaponDefaultSingleShot reload_sound=ReloadDefault dry_sound=DryFire
-Shotgun name=Дробовик fire=single damage=13 range=380 falloff_start=0.3 falloff_min=0.25 interval=0.85 pellets=7 spread=16 move_spread=1.4 magazine=6 reload=2.4 ammo=Shells tracer=255,190,120 recoil=0.45 flash=1.6 sound=ShotgunDefaultShot reload_sound=ShotgunDefaultReload dry_sound=DryFire
+WeaponDefault name=Пистолет fire=single damage=20 range=700 falloff_start=0.6 falloff_min=0.6 interval=0.28 pellets=1 spread=2.5 move_spread=2.0 magazine=12 reload=1.3 ammo=none tracer=255,214,150 recoil=0.16 flash=1.0 sound=PistolShot reload_sound=PistolReload dry_sound=DryFire
+Shotgun name=Дробовик fire=single damage=13 range=380 falloff_start=0.3 falloff_min=0.25 interval=0.85 pellets=7 spread=16 move_spread=1.4 magazine=6 reload=2.4 ammo=Shells tracer=255,190,120 recoil=0.45 flash=1.6 sound=ShotgunShot reload_sound=ShotgunReload dry_sound=DryFire
 SMG name=ПП fire=auto damage=9 range=620 falloff_start=0.5 falloff_min=0.5 interval=0.085 pellets=1 spread=5 move_spread=2.2 magazine=30 reload=1.8 ammo=Ammo9mm tracer=255,232,170 recoil=0.09 flash=0.8 sound=SMGShot reload_sound=PistolReload dry_sound=DryFire
 Grenade name=Граната fire=throw damage=95 fuse=2.2 blast_radius=110 throw_range=260 recoil=0.9 flash=2.5 sound=GrenadeExplosion reload_sound=GrenadePin bounce_sound=GrenadeBounce

~~~

Изменить `nav/audios.cfg`

~~~diff
--- a/nav/audios.cfg
+++ b/nav/audios.cfg
@@ -26,11 +26,11 @@
 DoorBunker1_Open Assets/Sounds/Interaction/Doors/doorbunkertest.mp3
 DoorBunker1_Close Assets/Sounds/Interaction/Doors/DoorBunker1_Close.mp3
 |Weapon
-WeaponDefaultSingleShot /Assets/Sounds/Interaction/Weapon/WeaponDefault/WeaponDefaultSingleShot.mp3
-ReloadDefault Assets/Sounds/Interaction/Weapon/WeaponDefault/ReloadDefault.mp3
+WeaponDefaultSingleShot /Assets/Sounds/Weapons/PistolShot1.wav
+ReloadDefault /Assets/Sounds/Weapons/PistolReload1.wav
 |Shotgun
-ShotgunDefaultReload Assets/Sounds/Interaction/Weapon/ShotgunDefault/ShotgunDefaultReload.mp3
-ShotgunDefaultShot /Assets/Sounds/Interaction/Weapon/ShotgunDefault/ShotgunDefaultShot.mp3
+ShotgunDefaultReload /Assets/Sounds/Weapons/ShotgunReload1.wav
+ShotgunDefaultShot /Assets/Sounds/Weapons/ShotgunShot1.wav
 |
 MeleeAttack Assets/Sounds/Interaction/Weapon/MeleeAttackDefault/MeleeAttack.mp3
 |Weapons and bullet impacts (generated placeholders, tools/generate_weapon_sounds.py)
@@ -50,12 +50,12 @@
 PistolShot2 /Assets/Sounds/Weapons/PistolShot2.wav
 PistolShot3 /Assets/Sounds/Weapons/PistolShot3.wav
 SMGShot1 /Assets/Sounds/Weapons/SMGShot1.wav
-SMGShot2 /Assets/Sounds/Interaction/Weapon/SMG/SMGShot.mp3
-SMGShot3 /Assets/Sounds/Interaction/Weapon/SMG/SMGShot1.mp3
+SMGShot2 /Assets/Sounds/Weapons/SMGShot2.wav
+SMGShot3 /Assets/Sounds/Weapons/SMGShot3.wav
 ShotgunReload1 /Assets/Sounds/Weapons/ShotgunReload1.wav
 ShotgunShot1 /Assets/Sounds/Weapons/ShotgunShot1.wav
 ShotgunShot2 /Assets/Sounds/Weapons/ShotgunShot2.wav
-GrenadeExplosion1 /Assets/Sounds/Interaction/Weapon/Grenades/Explosion.mp3
+GrenadeExplosion1 /Assets/Sounds/Weapons/GrenadeExplosion1.wav
 GrenadeExplosion2 /Assets/Sounds/Weapons/GrenadeExplosion2.wav
 GrenadeBounce1 /Assets/Sounds/Weapons/GrenadeBounce1.wav
 GrenadeBounce2 /Assets/Sounds/Weapons/GrenadeBounce2.wav

~~~

Изменить `src/Model3D/ECS.cpp`

~~~diff
--- a/src/Model3D/ECS.cpp
+++ b/src/Model3D/ECS.cpp
@@ -2,6 +2,8 @@
 #include "Utilitites.h"
 #include "C_Movable.h"
 #include "C_Weapon.h"
+#include "StateManager.h"
+#include "ItemManager.h"
 #include <iostream>
 #include <filesystem>
 model3d::Asset model3d::Manager::get(const std::string &path) {
@@ -25,6 +27,8 @@
         if (split == std::string::npos)
             continue;
         auto key = token.substr(0, split), value = token.substr(split + 1);
+        if (key.rfind("weapon.", 0) == 0)
+            weapons[key.substr(7)] = value;
         if (key.rfind("clip.", 0) == 0)
             clips[key.substr(5)] = value;
         if (key.rfind("bone.", 0) == 0)
@@ -38,6 +42,9 @@
         auto next = std::make_unique<model3d::Instance>(manager.get(name));
         file = name;
         pose = std::move(next);
+        preview.clear();
+        equipped.clear();
+        weaponPose.reset();
         return true;
     } catch (const std::exception &e) {
         std::cerr << "Model3D " << name << ": " << e.what() << "\n";
@@ -47,7 +54,65 @@
 std::vector<model3d::Draw> C_Model3D::draws() const {
     if (!pose || !enabled)
         return {};
-    return {{*pose, glm::rotate(glm::mat4(1), pose->yaw + glm::radians(style.rotation), glm::vec3(0, 1, 0))}};
+    glm::mat4 root = glm::rotate(glm::mat4(1), pose->yaw + glm::radians(style.rotation), glm::vec3(0, 1, 0));
+    std::vector<model3d::Draw> result{{*pose, root}};
+    int socket = node("weapon_socket");
+    if (weaponPose && socket >= 0)
+        result.push_back({*weaponPose, root * pose->global[socket]});
+    return result;
+}
+void C_Model3D::equip(model3d::Manager &manager, const std::string &item) {
+    if (equipped == item)
+        return;
+    equipped = item;
+    weaponPose.reset();
+    if (item.empty() || !weapons.count(item) || node("weapon_socket") < 0)
+        return;
+    try {
+        weaponPose = std::make_unique<model3d::Pose>(manager.get(weapons.at(item)));
+    } catch (const std::exception &e) {
+        std::cerr << "Weapon model " << item << ": " << e.what() << "\n";
+    }
+}
+bool C_Model3D::point(const std::string &name, sf::Vector2f &local) const {
+    const auto parts = draws();
+    for (auto it = parts.rbegin(); it != parts.rend(); ++it) {
+        int i = it->pose.asset->find(aliases.count(name) ? aliases.at(name) : name);
+        if (i < 0)
+            continue;
+        local = style.project(glm::vec3(it->root * it->pose.global[i][3]));
+        return true;
+    }
+    return false;
+}
+bool S_Model3DAnimation::TryGetAttachmentWorldPosition(EntityId id, const std::string &name,
+                                                       sf::Vector2f &out) const {
+    auto *e = m_systemMgr->GetEntityManager();
+    auto *pos = e->GetComponent<C_Position>(id, Component::Position);
+    if (!pos)
+        return false;
+    auto *c = e->GetComponent<C_Model3D>(id, Component::Model3D);
+    sf::Vector2f local;
+    if (c && c->point(name, local)) {
+        out = pos->GetPosition() + local;
+        return true;
+    }
+    return legacyAttachment && legacyAttachment(id, name, out);
+}
+void S_Model3DAnimation::prepareShot(EntityId id, const std::string &item, sf::Vector2f aim) {
+    auto *e = m_systemMgr->GetEntityManager();
+    auto *c = e->GetComponent<C_Model3D>(id, Component::Model3D);
+    if (!c || !c->enabled || !c->pose)
+        return;
+    c->equip(models, item);
+    auto &a = *c->pose;
+    auto *move = e->GetComponent<C_Movable>(id, Component::Movable);
+    a.setMask(c->node("spine"));
+    a.face(move ? move->GetVelocity() : sf::Vector2f{}, aim, c->style.pitch);
+    a.update(0);
+    a.recoil = .18f;
+    if (a.upper.clip == c->clip("shoot"))
+        a.upper.time = 0;
 }
 S_Model3DAnimation::S_Model3DAnimation(SystemManager *m) : S_Base(System::Model3DAnimation, m) {
     Bitmask mask;
@@ -103,6 +168,13 @@
         a.setMask(c.node("spine"));
         auto *move = e->GetComponent<C_Movable>(id, Component::Movable);
         auto *weapon = e->GetComponent<C_Weapon>(id, Component::Weapon);
+        auto *ctx = m_systemMgr->GetSharedContext();
+        if (weapon && ctx && ctx->m_itemManager) {
+            auto *item = weapon->GetWeaponEquiped()
+                             ? ctx->m_itemManager->GetItemDef(weapon->GetSelectedItem())
+                             : nullptr;
+            c.equip(models, item ? item->m_stringID : "");
+        }
         sf::Vector2f motion = move ? move->GetVelocity() : sf::Vector2f{};
         sf::Vector2f aim{};
         int upper = -1;

~~~

Изменить `src/Model3D/ECS.h`

~~~diff
--- a/src/Model3D/ECS.h
+++ b/src/Model3D/ECS.h
@@ -14,7 +14,11 @@
     C_Model3D() : C_Base(Component::Model3D) {}
     model3d::Style style;
     std::unique_ptr<model3d::Instance> pose;
-    std::string file;
+    std::string file, equipped;
+    std::unordered_map<std::string, std::string> weapons;
+    std::unique_ptr<model3d::Pose> weaponPose;
+    void equip(model3d::Manager &manager, const std::string &item);
+    bool point(const std::string &name, sf::Vector2f &local) const;
     std::unordered_map<std::string, std::string> clips, aliases;
     std::string preview;
     int clip(const std::string &semantic) const;
@@ -27,6 +31,9 @@
 class S_Model3DAnimation final : public S_Base {
   public:
     model3d::Manager models;
+    std::function<bool(EntityId, const std::string &, sf::Vector2f &)> legacyAttachment;
+    bool TryGetAttachmentWorldPosition(EntityId id, const std::string &name, sf::Vector2f &out) const;
+    void prepareShot(EntityId id, const std::string &item, sf::Vector2f aim);
     explicit S_Model3DAnimation(SystemManager *manager);
     void Update(float dt) override;
     void Notify(const Message &) override {}

~~~

Изменить `src/S_Weapon.cpp`

~~~diff
--- a/src/S_Weapon.cpp
+++ b/src/S_Weapon.cpp
@@ -3,6 +3,9 @@
 //

 #include "S_Weapon.h"
+#ifdef GAMELL_ENABLE_3D
+#include "Model3D/ECS.h"
+#endif

 #include "C_Collidable.h"
 #include "C_SpriteSheet.h"
@@ -276,7 +279,7 @@
     const sf::Vector2f toAim = aimPoint - body;
     if (toAim.x == 0.f && toAim.y == 0.f) { return false; }
     const float aimAngle = std::atan2(toAim.y, toAim.x);
-    const sf::Vector2f muzzle = body + weapon->MuzzleOffset(aimAngle);
+    sf::Vector2f muzzle = body + weapon->MuzzleOffset(aimAngle);

     // Everything that can stop a shot: solid tiles on any layer, like movement,
     // and closed doors.
@@ -297,6 +300,21 @@
             }
         }
     }
+#ifdef GAMELL_ENABLE_3D
+    if (auto *models = m_systemMgr->GetSystem<S_Model3DAnimation>(System::Model3DAnimation)) {
+        models->prepareShot(i_entity, def->m_item, toAim);
+        sf::Vector2f point;
+        if (models->TryGetAttachmentWorldPosition(i_entity, "muzzle", point)) {
+            // Clip visual effects to cover. The damage ray still starts at the body.
+            auto block = Ballistics::TraceTiles(body, point, float(Sheet::Tile_Size), solidTile);
+            for (const auto &door : doors) {
+                auto hit = Ballistics::SegmentVersusRect(body, point, door);
+                if (hit.m_hit && (!block.m_hit || hit.m_fraction < block.m_fraction)) { block = hit; }
+            }
+            muzzle = block.m_hit ? block.m_point : point;
+        }
+    }
+#endif
     auto *npcs = m_systemMgr->GetSystem<S_NPC>(System::NPC);

     const float spread = CurrentSpread(i_entity, *def) * 3.14159265f / 180.f;

~~~

Изменить `tests/Integration/WeaponFlowTests.cpp`

~~~diff
--- a/tests/Integration/WeaponFlowTests.cpp
+++ b/tests/Integration/WeaponFlowTests.cpp
@@ -306,3 +306,41 @@
     EXPECT_LT(m_entities.GetComponent<C_HP>(m_player, Component::HP)->GetHealth(), 100);
     EXPECT_GT(m_weapons->GetEffects().SmokeCount(), 0u); // the flash is over, the smoke lingers
 }
+
+#ifdef GAMELL_ENABLE_3D
+#include "Model3D/ECS.h"
+
+TEST_F(WeaponFlowTest, ModelSocketsFollowAimAndInventory) {
+    ASSERT_TRUE(m_entities.AddComponent(m_player, Component::Model3D));
+    auto *c = m_entities.GetComponent<C_Model3D>(m_player, Component::Model3D);
+    auto *system = m_systems.GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
+    std::stringstream config("agent.glb 32 0 32 0 weapon.WeaponDefault=pistol.glb weapon.Shotgun=rifle.glb");
+    c->ReadIn(config);
+    ASSERT_TRUE(c->open(system->models, c->file));
+    auto *state = m_entities.GetComponent<C_State>(m_player, Component::State);
+    state->SetState(EntityState::Targeting);
+    Equip("WeaponDefault");
+    system->Update(.15f);
+    sf::Vector2f gun, hand;
+    ASSERT_TRUE(system->TryGetAttachmentWorldPosition(m_player, "muzzle", gun));
+    ASSERT_TRUE(system->TryGetAttachmentWorldPosition(m_player, "weapon_socket", hand));
+    EXPECT_NEAR(gun.x - hand.x, .54f * 32, .1f);
+    EXPECT_TRUE(m_weapons->TryFire(m_player));
+    EXPECT_GT(c->pose->recoil, 0);
+    EXPECT_EQ(Rounds(), 11);
+    Equip("Shotgun");
+    system->Update(.1f);
+    sf::Vector2f other;
+    ASSERT_TRUE(system->TryGetAttachmentWorldPosition(m_player, "muzzle", other));
+    EXPECT_EQ(c->equipped, "Shotgun");
+    EXPECT_NE(gun, other);
+    c->enabled = false;
+    EXPECT_FALSE(system->TryGetAttachmentWorldPosition(m_player, "muzzle", other));
+    system->legacyAttachment = [](EntityId, const std::string &, sf::Vector2f &out) {
+        out = {9, 8};
+        return true;
+    };
+    ASSERT_TRUE(system->TryGetAttachmentWorldPosition(m_player, "muzzle", other));
+    EXPECT_EQ(other, sf::Vector2f(9, 8));
+}
+#endif

~~~

Изменить `tests/Integration/known_missing.txt`

~~~diff
--- a/tests/Integration/known_missing.txt
+++ b/tests/Integration/known_missing.txt
@@ -1,17 +1,9 @@
 # Known gaps checked by ContentTests.cpp. Each line is one broken reference.
 # These files are not in the repository (art, or configs that were never committed).
 # Remove a line once the file is added; the test fails until you do.
-entity: Note (MAP1.map)
-entity: Spanner (MAP1.map)
-entity: Zombie1 (MAP1.map)
-entity: Zombie2 (MAP1.map)
-entity: Zombie3 (MAP1.map)
-entity: Zombie4 (MAP1.map)
-entity: Zombie5 (MAP1.map)
 file in audios.cfg: Assets/Sounds/Interaction/Doors/DoorBunker1_Close.mp3
 file in audios.cfg: Assets/Sounds/Interaction/Doors/doorbunkertest.mp3
 file in audios.cfg: Assets/Sounds/Interaction/Weapon/MeleeAttackDefault/MeleeAttack.mp3
-file in audios.cfg: Assets/Sounds/Interaction/Weapon/WeaponDefault/SignleShotWeaponDefault.mp3
 file in audios.cfg: Assets/Sounds/NPC/Zombies/Die/ZombieDie.mp3
 file in audios.cfg: Assets/Sounds/NPC/Zombies/Hurt/ZombieHurt.mp3
 file in textures.cfg: /Assets/Hud/Icons/AidKit.png

~~~


## Реализация 7.1

Обновить список файлов командой python3 ../tools/sync_vcxproj.py из GameLL. Ручной vcxproj остаётся в режиме 2D. Включение 3D требует CMake, который подставляет зависимости.

Изменить `src/Model3D/Animation.cpp`

~~~diff
--- a/src/Model3D/Animation.cpp
+++ b/src/Model3D/Animation.cpp
@@ -1,3 +1,4 @@
+#ifdef GAMELL_ENABLE_3D
 #include "Animation.h"
 #include "Profile.h"
 #include <algorithm>
@@ -133,3 +134,4 @@
     }
 }
 } // namespace model3d
+#endif

~~~

Изменить `src/Model3D/ECS.cpp`

~~~diff
--- a/src/Model3D/ECS.cpp
+++ b/src/Model3D/ECS.cpp
@@ -1,3 +1,4 @@
+#ifdef GAMELL_ENABLE_3D
 #include "ECS.h"
 #include "Utilitites.h"
 #include "C_Movable.h"
@@ -208,3 +209,4 @@
         a.update(dt);
     }
 }
+#endif

~~~

Изменить `src/Model3D/Import.cpp`

~~~diff
--- a/src/Model3D/Import.cpp
+++ b/src/Model3D/Import.cpp
@@ -1,3 +1,4 @@
+#ifdef GAMELL_ENABLE_3D
 #include "Model.h"
 #include "Profile.h"
 #define CGLTF_IMPLEMENTATION
@@ -240,3 +241,4 @@
     return r;
 }
 } // namespace model3d
+#endif

~~~

Изменить `src/Model3D/Renderer.cpp`

~~~diff
--- a/src/Model3D/Renderer.cpp
+++ b/src/Model3D/Renderer.cpp
@@ -1,3 +1,4 @@
+#ifdef GAMELL_ENABLE_3D
 #include "Renderer.h"
 #include "Profile.h"
 #define GL_SILENCE_DEPRECATION
@@ -266,3 +267,4 @@
     return true;
 }
 } // namespace model3d
+#endif

~~~


## Реализация 8

В S_Renderer вывести тень под стопами, затем положить цвет на scene до Window::ApplyLightmap. Уровень ambient и фильтр задаются в Component 17. Проверить AmbientAndProjection и снимок прицела. Если модель в темноте белая, исключить вывод после UI. CMake без изменений.

Изменить `Assets/Entities/Agent3D.entity`

~~~diff
--- a/Assets/Entities/Agent3D.entity
+++ b/Assets/Entities/Agent3D.entity
@@ -25,4 +25,4 @@
 Component 11
 Component 12 0
 Component 14
-Component 17 agent.glb 37 0 33 0 weapon.WeaponDefault=pistol.glb weapon.Shotgun=rifle.glb weapon.SMG=rifle.glb
+Component 17 agent.glb 37 0 33 0 weapon.WeaponDefault=pistol.glb weapon.Shotgun=rifle.glb weapon.SMG=rifle.glb resolution=128 pitch=32 ambient=1.15 shadow=0.56 smooth=0 dither=0

~~~

Изменить `src/Model3D/ECS.cpp`

~~~diff
--- a/src/Model3D/ECS.cpp
+++ b/src/Model3D/ECS.cpp
@@ -28,6 +28,21 @@
         if (split == std::string::npos)
             continue;
         auto key = token.substr(0, split), value = token.substr(split + 1);
+        float number;
+        if (std::istringstream(value) >> number && std::isfinite(number)) {
+            if (key == "pitch")
+                style.pitch = std::clamp(number, 5.f, 85.f);
+            if (key == "resolution")
+                style.resolution = unsigned(std::clamp(number, 64.f, 512.f));
+            if (key == "ambient")
+                style.ambient = std::clamp(number, 0.f, 2.f);
+            if (key == "shadow")
+                shadow = std::clamp(number, 0.f, 2.f);
+            if (key == "smooth")
+                style.smooth = number != 0;
+            if (key == "dither")
+                style.dither = number != 0;
+        }
         if (key.rfind("weapon.", 0) == 0)
             weapons[key.substr(7)] = value;
         if (key.rfind("clip.", 0) == 0)

~~~

Изменить `src/Model3D/ECS.h`

~~~diff
--- a/src/Model3D/ECS.h
+++ b/src/Model3D/ECS.h
@@ -23,6 +23,7 @@
     std::string preview;
     int clip(const std::string &semantic) const;
     int node(const std::string &name) const;
+    float shadow = .52f;
     bool enabled = true;
     void ReadIn(std::stringstream &stream) override;
     bool open(model3d::Manager &manager, const std::string &name);

~~~

Изменить `src/S_Renderer.cpp`

~~~diff
--- a/src/S_Renderer.cpp
+++ b/src/S_Renderer.cpp
@@ -109,6 +109,10 @@
         if (model && model->enabled && model->pose) {
             if (position->getElevation() != layer ||
                 !visible.intersects(model->style.bounds(position->GetPosition()))) { continue; }
+            if (m_contactShadows && model->shadow > 0) {
+                DrawContactShadow(target, position->GetPosition() + model->style.offset,
+                                  model->style.scale * model->shadow);
+            }
             rendered = DrawModel(target, position->GetPosition(), model->style, model->draws());
         }
 #endif

~~~

Изменить `tests/Integration/Model3DTests.cpp`

~~~diff
--- a/tests/Integration/Model3DTests.cpp
+++ b/tests/Integration/Model3DTests.cpp
@@ -69,3 +69,24 @@
     EXPECT_TRUE(get(entities.AddEntity("Guard3D"))->pose);
 }
 #endif
+#ifdef GAMELL_ENABLE_3D
+TEST(Hybrid, AmbientAndProjection) {
+    sf::RenderTexture target;
+    ASSERT_TRUE(target.create(160, 160));
+    model3d::Renderer renderer;
+    model3d::Pose crate(model3d::load("Assets/Models/crate.glb"));
+    C_Model3D c;
+    std::stringstream params("crate.glb 32 0 0 0 pitch=30 resolution=64 shadow=0 ambient=0.25");
+    c.ReadIn(params);
+    EXPECT_NEAR(c.style.project({0, 0, 1}).y, 16, .001);
+    EXPECT_EQ(c.shadow, 0);
+    auto red = [&](float ambient) {
+        c.style.ambient = ambient;
+        target.clear(sf::Color::Blue);
+        EXPECT_TRUE(renderer.draw(target, {80, 90}, c.style, {{crate}}));
+        target.display();
+        return target.getTexture().copyToImage().getPixel(80, 80).r;
+    };
+    EXPECT_LT(red(.25), red(1));
+}
+#endif

~~~


## Реализация 9

В режиме Edit entities выбрать созданный ID по маркеру. Вывести клавиши F1–F10, постраничные узлы и debug-сегменты. Временный просмотр не затрагивает сохранённые ресурсы. EntityQuickPicker уже поддерживает элементы без листа. Для сравнения в HYBRID добавлены 2D-наблюдатель и лампа. При пустом списке проверьте Assets/Models. CMake без изменений.

Создать `Assets/Entities/Observer2D.entity`

~~~text
Name Observer2D
Attributes 7
Component 0 0 0 3
Component 1 Operative
Component 2 0

~~~

Изменить `Assets/maps/HYBRID.map`

Воспроизведение данных описано в начале инструкции и в разделе 04.

Изменить `src/GUI_Viewport.cpp`

~~~diff
--- a/src/GUI_Viewport.cpp
+++ b/src/GUI_Viewport.cpp
@@ -280,6 +280,9 @@
                 label.setOrigin(text.left + text.width * .5f, text.top + text.height * .5f);
                 label.setPosition(bounds.left + bounds.width * .5f, bounds.top + bounds.height * .5f);
                 i_target->draw(label);
+#ifdef GAMELL_ENABLE_3D
+                InspectModel(*i_target, *font, hint.getCharacterSize());
+#endif
             }
         }
     } else if (m_hoverTilePos.x != -1 && m_hoverTilePos.y != -1) {
@@ -527,3 +530,87 @@

     map->RemoveTile(x, y, layer);
 }
+
+#ifdef GAMELL_ENABLE_3D
+#include "Model3D/ECS.h"
+#include <filesystem>
+#include <iomanip>
+
+void GUI_Viewport::InspectModel(sf::RenderTarget &target, sf::Font &font, unsigned textSize) {
+    auto *entities = m_context->m_entityManager;
+    auto *c = entities->GetComponent<C_Model3D>(m_selectedEntity, Component::Model3D);
+    if (!c) { return; }
+    auto *system = m_context->m_systemManager->GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
+    namespace fs = std::filesystem;
+    unsigned now = 0;
+    if (GetWindow()->GetRenderWindow()->hasFocus()) {
+        for (int i = 0; i < 10; ++i) {
+            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key(sf::Keyboard::F1 + i))) { now |= 1u << i; }
+        }
+    }
+    const unsigned changed = now & ~m_inspectorKeys;
+    m_inspectorKeys = now;
+    auto pressed = [changed](int key) { return (changed & (1u << (key - 1))) != 0; };
+    if (pressed(1)) {
+        const auto dir = fs::path(Utils::GetWorkingDirectory()) / "Assets/Models";
+        std::error_code error;
+        std::vector<std::string> files;
+        for (fs::directory_iterator it(dir, error), end; !error && it != end; it.increment(error)) {
+            const auto &p = it->path();
+            if (p.extension() == ".glb" || p.extension() == ".gltf") { files.push_back(p.filename().string()); }
+        }
+        std::sort(files.begin(), files.end());
+        if (!files.empty()) {
+            auto next = std::upper_bound(files.begin(), files.end(), c->file);
+            c->open(system->models, next == files.end() ? files.front() : *next);
+            m_nodePage = 0;
+        }
+    }
+    if (pressed(2)) { c->style.scale = std::max(2.f, c->style.scale - 2); }
+    if (pressed(3)) { c->style.scale = std::min(256.f, c->style.scale + 2); }
+    if (pressed(4)) { c->style.rotation = std::fmod(c->style.rotation + 15.f, 360.f); }
+    if (pressed(8)) { c->debug = !c->debug; }
+    const bool hybrid = entities->HasComponent(m_selectedEntity, Component::SpriteSheet);
+    if (pressed(9) && hybrid) { c->enabled = !c->enabled; }
+    if (pressed(10)) { ++m_nodePage; }
+    std::ostringstream text;
+    text << std::fixed << std::setprecision(2) << "F1  " << c->file << "     " << (c->enabled ? "3D" : "2D")
+         << "\nF2/F3  Scale " << c->style.scale << "    F4  Yaw " << c->style.rotation;
+    if (c->pose) {
+        auto &pose = *c->pose;
+        const auto &clips = pose.asset->clips;
+        if (pressed(5)) {
+            int index = pose.asset->clip(c->preview) + 1;
+            c->preview = index < int(clips.size()) ? clips[index].name : "";
+            pose.paused = false;
+        }
+        if (pressed(6)) { pose.paused = !pose.paused; }
+        if (pressed(7)) { pose.speed = pose.speed >= 2 ? .25f : pose.speed * 2; }
+        text << "\nF5  " << (c->preview.empty() ? "Auto" : c->preview)
+             << "    F6  " << (pose.paused ? "Play" : "Pause") << "    F7  " << pose.speed << "x"
+             << "\nF8  Bones " << (c->debug ? "on" : "off") << (hybrid ? "    F9  2D / 3D" : "");
+        std::vector<std::string> names;
+        auto list = [&](const model3d::Pose &model, const std::string &prefix) {
+            for (auto &node : model.asset->nodes) {
+                if (!node.name.empty()) { names.push_back(prefix + node.name); }
+            }
+        };
+        list(pose, "");
+        if (c->weaponPose) { list(*c->weaponPose, "weapon / "); }
+        const unsigned pages = std::max(1u, (unsigned(names.size()) + 7) / 8);
+        m_nodePage %= pages;
+        text << "\nF10  Nodes & sockets   " << m_nodePage + 1 << "/" << pages;
+        for (unsigned i = m_nodePage * 8; i < names.size() && i < (m_nodePage + 1) * 8; ++i) {
+            text << "\n   " << names[i];
+        }
+    } else { text << "\nLoad failed. F1 selects the next file."; }
+    sf::Text label(text.str(), font, textSize);
+    const auto size = label.getLocalBounds();
+    sf::RectangleShape panel({size.width + 26, size.height + 28});
+    panel.setPosition(GetGlobalPosition() + sf::Vector2f(8, textSize * 2.4f));
+    panel.setFillColor(sf::Color(13, 19, 26, 228));
+    label.setPosition(panel.getPosition() + sf::Vector2f(12, 9));
+    target.draw(panel);
+    target.draw(label);
+}
+#endif

~~~

Изменить `src/GUI_Viewport.h`

~~~diff
--- a/src/GUI_Viewport.h
+++ b/src/GUI_Viewport.h
@@ -93,6 +93,11 @@

     void DeleteSelectedEntity(EventDetails *);

+#ifdef GAMELL_ENABLE_3D
+    unsigned m_inspectorKeys = 0;
+    unsigned m_nodePage = 0;
+    void InspectModel(sf::RenderTarget &target, sf::Font &font, unsigned textSize);
+#endif
     bool m_editEntities = false;
     bool m_dragging = false;
     int m_selectedEntity = -1;

~~~

Изменить `src/Model3D/ECS.cpp`

~~~diff
--- a/src/Model3D/ECS.cpp
+++ b/src/Model3D/ECS.cpp
@@ -224,4 +224,26 @@
         a.update(dt);
     }
 }
+void C_Model3D::debugDraw(sf::RenderTarget &target, sf::Vector2f anchor) const {
+    sf::VertexArray lines(sf::Lines);
+    for (auto &d : draws()) {
+        auto pointAt = [&](int i) { return anchor + style.project(glm::vec3(d.root * d.pose.global[i][3])); };
+        for (int i : d.pose.asset->order) {
+            int p = d.pose.asset->nodes[i].parent;
+            if (p < 0)
+                continue;
+            lines.append({pointAt(p), sf::Color::Cyan});
+            lines.append({pointAt(i), sf::Color::Yellow});
+        }
+    }
+    target.draw(lines);
+    sf::Vector2f local;
+    if (point("muzzle", local)) {
+        sf::CircleShape dot(2);
+        dot.setOrigin(2, 2);
+        dot.setFillColor(sf::Color::Red);
+        dot.setPosition(anchor + local);
+        target.draw(dot);
+    }
+}
 #endif

~~~

Изменить `src/Model3D/ECS.h`

~~~diff
--- a/src/Model3D/ECS.h
+++ b/src/Model3D/ECS.h
@@ -24,6 +24,8 @@
     int clip(const std::string &semantic) const;
     int node(const std::string &name) const;
     float shadow = .52f;
+    bool debug = false;
+    void debugDraw(sf::RenderTarget &target, sf::Vector2f anchor) const;
     bool enabled = true;
     void ReadIn(std::stringstream &stream) override;
     bool open(model3d::Manager &manager, const std::string &name);

~~~

Изменить `src/S_Renderer.cpp`

~~~diff
--- a/src/S_Renderer.cpp
+++ b/src/S_Renderer.cpp
@@ -114,6 +114,7 @@
                                   model->style.scale * model->shadow);
             }
             rendered = DrawModel(target, position->GetPosition(), model->style, model->draws());
+            if (rendered && model->debug) { model->debugDraw(target, position->GetPosition()); }
         }
 #endif
         if (!rendered) {

~~~


## Реализация 10

Добавить цель GameLL3DBench и запустить из каталога данных. Измерять 100 кадров после 15 разогревочных. Времена CPU до glFinish и с ожиданием разделены. Тест GPU сверяет изображения двух поз, интеграционный тест отслеживает две Entity и сортировку. При падении TileBatch проверить наличие дисплея.

Изменить `CMakeLists.txt`

~~~diff
--- a/CMakeLists.txt
+++ b/CMakeLists.txt
@@ -180,3 +180,8 @@
         target_compile_options(GameLLIntegrationTests PRIVATE /MP)
     endif()
 endif()
+
+if(GAMELL_ENABLE_3D AND GAMELL_BUILD_TESTS)
+    add_executable(GameLL3DBench probes/Model3DBench.cpp)
+    target_link_libraries(GameLL3DBench PRIVATE GameLLCore)
+endif()

~~~

Создать `probes/Model3DBench.cpp`

~~~cpp
#include "Model3D/ECS.h"
#define GL_SILENCE_DEPRECATION
#include <SFML/OpenGL.hpp>
#include <chrono>
#include <iostream>
#include <iomanip>
#if defined(__APPLE__)
#include <mach/mach.h>
#elif defined(__linux__)
#include <unistd.h>
#include <fstream>
#endif
namespace {
using Clock = std::chrono::steady_clock;
double ms(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double, std::milli>(b - a).count();
}
double rss() {
#if defined(__APPLE__)
    mach_task_basic_info_data_t info{};
    mach_msg_type_number_t n = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, reinterpret_cast<task_info_t>(&info), &n) ==
        KERN_SUCCESS)
        return info.resident_size / 1048576.;
#elif defined(__linux__)
    size_t pages, resident;
    if (std::ifstream("/proc/self/statm") >> pages >> resident)
        return resident * double(sysconf(_SC_PAGESIZE)) / 1048576.;
#endif
    return -1;
}
} // namespace
int main() {
    sf::RenderTexture target;
    if (!target.create(960, 540))
        return 1;
    target.setActive(true);
    std::cout << glGetString(GL_VERSION) << " | " << glGetString(GL_RENDERER)
              << " | ARB_timer_query=" << sf::Context::isExtensionAvailable("GL_ARB_timer_query")
              << ", EXT_timer_query=" << sf::Context::isExtensionAvailable("GL_EXT_timer_query") << "\n";
    model3d::Manager manager;
    auto start = Clock::now();
    auto asset = manager.get("agent.glb");
    auto loaded = Clock::now();
    auto cached = manager.get("agent.glb");
    auto end = Clock::now();
    std::cout << std::fixed << std::setprecision(5) << "load_ms=" << ms(start, loaded)
              << " cache_ms=" << ms(loaded, end) << "\n";
    std::cout
        << "count,cpu_submit_ms,animation_ms,render_submit_ms,frame_with_finish_ms,draw_calls,rss_MiB\n";
    model3d::Renderer renderer;
    for (int n : {1, 5, 10, 25, 50}) {
        std::vector<model3d::Instance> actors;
        for (int i = 0; i < n; ++i) {
            auto &a = actors.emplace_back(asset);
            a.base.play(*asset, asset->clip("walk"), true, 0);
            a.base.time = i * .01f;
            a.setMask(asset->find("spine"));
            a.upper.play(*asset, asset->clip("aim"), true, 0);
        }
        constexpr int frames = 100;
        double anim = 0, render = 0, total = 0;
        for (int frame = -15; frame < frames; ++frame) {
            renderer.calls = 0;
            auto t = Clock::now();
            for (auto &actor : actors)
                actor.update(1.f / 60);
            auto u = Clock::now();
            target.clear(sf::Color::Black);
            for (int i = 0; i < n; ++i) {
                if (!renderer.draw(target, {48.f + 96 * (i % 10), 90.f + 104 * (i / 10)}, {}, {{actors[i]}}))
                    return 2;
            }
            target.display();
            auto v = Clock::now();
            glFinish();
            auto w = Clock::now();
            if (frame >= 0) {
                anim += ms(t, u);
                render += ms(u, v);
                total += ms(t, w);
            }
        }
        std::cout << n << "," << (anim + render) / frames << "," << anim / frames << "," << render / frames
                  << "," << total / frames << "," << renderer.calls << "," << rss() << std::endl;
    }
}

~~~

Изменить `tests/Integration/Model3DTests.cpp`

~~~diff
--- a/tests/Integration/Model3DTests.cpp
+++ b/tests/Integration/Model3DTests.cpp
@@ -90,3 +90,72 @@
     EXPECT_LT(red(.25), red(1));
 }
 #endif
+#ifdef GAMELL_ENABLE_3D
+TEST(Hybrid, MovingAndChangingStateAlongsideSprites) {
+    TextureManager textures;
+    SystemManager systems;
+    EntityManagerNew entities(&systems, &textures);
+    systems.SetEntityManager(&entities);
+    auto renderer = systems.GetSystem<S_Renderer>(System::Renderer);
+    auto animation = systems.GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
+    int actor = entities.AddEntity("Guard3D"), sprite = entities.AddEntity("Observer2D");
+    ASSERT_TRUE(renderer->HasEntity(sprite));
+    ASSERT_TRUE(renderer->HasEntity(actor));
+    ASSERT_TRUE(entities.AddComponent(actor, Component::State));
+    auto *state = entities.GetComponent<C_State>(actor, Component::State);
+    auto *pos = entities.GetComponent<C_Position>(actor, Component::Position);
+    auto *model = entities.GetComponent<C_Model3D>(actor, Component::Model3D);
+    auto *other = entities.GetComponent<C_Position>(sprite, Component::Position);
+    other->SetPosition(120, 80);
+    pos->SetPosition(100, 70);
+    state->SetState(EntityState::Walking);
+    animation->Update(.3);
+    ASSERT_EQ(model->pose->base.clip, model->clip("walk"));
+    sf::Vector2f before, after;
+    ASSERT_TRUE(animation->TryGetAttachmentWorldPosition(actor, "weapon_socket", before));
+    renderer->SortDrawables();
+    EXPECT_EQ(renderer->GetEntities().front(), actor);
+    pos->MoveBy(17, 21);
+    renderer->SortDrawables();
+    EXPECT_EQ(renderer->GetEntities().front(), sprite);
+    EXPECT_TRUE(animation->TryGetAttachmentWorldPosition(actor, "weapon_socket", after));
+    EXPECT_NEAR(after.x - before.x, 17, .0001);
+    EXPECT_NEAR(after.y - before.y, 21, .0001);
+    state->SetState(EntityState::Dying);
+    animation->Update(.2);
+    EXPECT_EQ(model->pose->base.clip, model->clip("death"));
+    renderer->Update(0);
+    sf::RenderTexture frame;
+    ASSERT_TRUE(frame.create(220, 180));
+    frame.clear();
+    renderer->Render(frame, frame.getView(), 3);
+    frame.display();
+    EXPECT_TRUE(entities.RemoveComponent(actor, Component::Model3D));
+    EXPECT_FALSE(renderer->HasEntity(actor));
+    EXPECT_TRUE(renderer->HasEntity(sprite));
+}
+TEST(Hybrid, GpuSkinDeforms) {
+    sf::RenderTexture target;
+    ASSERT_TRUE(target.create(128, 128));
+    model3d::Instance pose(model3d::load("Assets/Models/skin.glb"));
+    model3d::Renderer renderer;
+    pose.base.play(*pose.asset, 0, false, 0);
+    auto capture = [&]() {
+        target.clear(sf::Color::Transparent);
+        EXPECT_TRUE(renderer.draw(target, {64, 80}, {}, {{pose}}));
+        target.display();
+        return target.getTexture().copyToImage();
+    };
+    auto first = capture();
+    pose.update(.5);
+    auto second = capture();
+    unsigned changed = 0, filled = 0;
+    for (unsigned y = 0; y < 128; ++y)
+        for (unsigned x = 0; x < 128; ++x) {
+            filled += first.getPixel(x, y).a > 0;
+            changed += first.getPixel(x, y) != second.getPixel(x, y);
+        }
+    EXPECT_GT(filled, 100u);
+    EXPECT_GT(changed, 50u);
+}
+#endif

~~~

Изменить `tests/Unit/Model3DTests.cpp`

~~~diff
--- a/tests/Unit/Model3DTests.cpp
+++ b/tests/Unit/Model3DTests.cpp
@@ -103,3 +103,23 @@
     EXPECT_LT(a.recoil, .05);
 }
 #endif
+#ifdef GAMELL_ENABLE_3D
+#include "Model3D/ECS.h"
+TEST(Model3D, AliasAndAttachment) {
+    model3d::Manager manager;
+    C_Model3D c;
+    std::stringstream settings("agent.glb 30 3 6 0 bone.grip=hand_r clip.stand=idle");
+    c.ReadIn(settings);
+    ASSERT_TRUE(c.open(manager, c.file));
+    ASSERT_EQ(c.node("grip"), c.node("hand_r"));
+    ASSERT_EQ(c.clip("stand"), c.clip("idle"));
+    sf::Vector2f a, b;
+    ASSERT_TRUE(c.point("grip", a));
+    ASSERT_TRUE(c.point("hand_r", b));
+    EXPECT_EQ(a, b);
+    ASSERT_TRUE(c.point("root", a));
+    EXPECT_EQ(a, sf::Vector2f(3, 6));
+    ASSERT_FALSE(c.open(manager, "invalid_file.glb"));
+    EXPECT_EQ(c.file, "agent.glb");
+}
+#endif

~~~


## Реализация 10.1

Первая серия показала поддержку EXT_timer_query. Измерить GL_TIME_ELAPSED отдельно от CPU, отрицательное значение обозначает отсутствие корректного результата. CMake без изменений.

Изменить `probes/Model3DBench.cpp`

~~~diff
--- a/probes/Model3DBench.cpp
+++ b/probes/Model3DBench.cpp
@@ -10,7 +10,44 @@
 #include <unistd.h>
 #include <fstream>
 #endif
+#ifndef APIENTRY
+#define APIENTRY
+#endif
 namespace {
+struct Timer {
+    static constexpr GLenum elapsed = 0x88BF;
+    using Gen = void(APIENTRY *)(GLsizei, GLuint *);
+    using Delete = void(APIENTRY *)(GLsizei, const GLuint *);
+    using Begin = void(APIENTRY *)(GLenum, GLuint);
+    using End = void(APIENTRY *)(GLenum);
+    using Read = void(APIENTRY *)(GLuint, GLenum, std::uint64_t *);
+    Gen gen = reinterpret_cast<Gen>(sf::Context::getFunction("glGenQueries"));
+    Delete release = reinterpret_cast<Delete>(sf::Context::getFunction("glDeleteQueries"));
+    Begin begin = reinterpret_cast<Begin>(sf::Context::getFunction("glBeginQuery"));
+    End end = reinterpret_cast<End>(sf::Context::getFunction("glEndQuery"));
+    Read read = reinterpret_cast<Read>(sf::Context::getFunction(
+        sf::Context::isExtensionAvailable("GL_ARB_timer_query") ? "glGetQueryObjectui64v"
+                                                                : "glGetQueryObjectui64vEXT"));
+    GLuint id = 0;
+    Timer() {
+        if (gen && release && begin && end && read &&
+            (sf::Context::isExtensionAvailable("GL_ARB_timer_query") ||
+             sf::Context::isExtensionAvailable("GL_EXT_timer_query")))
+            gen(1, &id);
+    }
+    ~Timer() {
+        if (id)
+            release(1, &id);
+    }
+    double result() {
+        if (!id)
+            return -1;
+        std::uint64_t ns = 0;
+        read(id, 0x8866, &ns);
+        return glGetError() == GL_NO_ERROR && ns ? double(ns) * 1.e-6 : -1;
+    }
+};
+
 using Clock = std::chrono::steady_clock;
 double ms(Clock::time_point a, Clock::time_point b) {
     return std::chrono::duration<double, std::milli>(b - a).count();
@@ -46,8 +83,9 @@
     auto end = Clock::now();
     std::cout << std::fixed << std::setprecision(5) << "load_ms=" << ms(start, loaded)
               << " cache_ms=" << ms(loaded, end) << "\n";
-    std::cout
-        << "count,cpu_submit_ms,animation_ms,render_submit_ms,frame_with_finish_ms,draw_calls,rss_MiB\n";
+    std::cout << "count,cpu_submit_ms,animation_ms,render_submit_ms,frame_with_finish_ms,draw_calls,rss_MiB,"
+                 "gpu_ms\n";
+    Timer timer;
     model3d::Renderer renderer;
     for (int n : {1, 5, 10, 25, 50}) {
         std::vector<model3d::Instance> actors;
@@ -59,29 +97,36 @@
             a.upper.play(*asset, asset->clip("aim"), true, 0);
         }
         constexpr int frames = 100;
-        double anim = 0, render = 0, total = 0;
+        double anim = 0, render = 0, total = 0, gpu = 0;
         for (int frame = -15; frame < frames; ++frame) {
             renderer.calls = 0;
             auto t = Clock::now();
             for (auto &actor : actors)
                 actor.update(1.f / 60);
             auto u = Clock::now();
+            if (timer.id)
+                timer.begin(Timer::elapsed, timer.id);
             target.clear(sf::Color::Black);
             for (int i = 0; i < n; ++i) {
                 if (!renderer.draw(target, {48.f + 96 * (i % 10), 90.f + 104 * (i / 10)}, {}, {{actors[i]}}))
                     return 2;
             }
             target.display();
+            if (timer.id)
+                timer.end(Timer::elapsed);
             auto v = Clock::now();
             glFinish();
             auto w = Clock::now();
+            double measured = timer.result();
             if (frame >= 0) {
+                gpu = measured < 0 || gpu < 0 ? -1 : gpu + measured;
                 anim += ms(t, u);
                 render += ms(u, v);
                 total += ms(t, w);
             }
         }
         std::cout << n << "," << (anim + render) / frames << "," << anim / frames << "," << render / frames
-                  << "," << total / frames << "," << renderer.calls << "," << rss() << std::endl;
+                  << "," << total / frames << "," << renderer.calls << "," << rss() << ","
+                  << (gpu < 0 ? -1 : gpu / frames) << std::endl;
     }
 }

~~~


## Реализация 10.2

Запустить низкоуровневый экспортёр Blockbench 5.2.4 на тестовой сцене Node. Скрипту передать путь клона Blockbench, переменная NODE_PATH указывает на node_modules с three@0.129.0. Файл exporter.glb поставляется готовым, JS для игры не требуется. Проверить BlockbenchExporter и валидатор Khronos. Устранены предупреждения о весах и родительском узле skinned mesh. Для таймера считать число ненулевых результатов.

Создать `Assets/Models/exporter.glb`

Воспроизведение данных описано в начале инструкции и в разделе 04.

Изменить `Assets/Models/skin.glb`

Воспроизведение данных описано в начале инструкции и в разделе 04.

Изменить `probes/Model3DBench.cpp`

~~~diff
--- a/probes/Model3DBench.cpp
+++ b/probes/Model3DBench.cpp
@@ -84,7 +84,7 @@
     std::cout << std::fixed << std::setprecision(5) << "load_ms=" << ms(start, loaded)
               << " cache_ms=" << ms(loaded, end) << "\n";
     std::cout << "count,cpu_submit_ms,animation_ms,render_submit_ms,frame_with_finish_ms,draw_calls,rss_MiB,"
-                 "gpu_ms\n";
+                 "gpu_ms,gpu_samples\n";
     Timer timer;
     model3d::Renderer renderer;
     for (int n : {1, 5, 10, 25, 50}) {
@@ -97,6 +97,7 @@
             a.upper.play(*asset, asset->clip("aim"), true, 0);
         }
         constexpr int frames = 100;
+        int samples = 0;
         double anim = 0, render = 0, total = 0, gpu = 0;
         for (int frame = -15; frame < frames; ++frame) {
             renderer.calls = 0;
@@ -119,7 +120,10 @@
             auto w = Clock::now();
             double measured = timer.result();
             if (frame >= 0) {
-                gpu = measured < 0 || gpu < 0 ? -1 : gpu + measured;
+                if (measured > 0) {
+                    gpu += measured;
+                    ++samples;
+                }
                 anim += ms(t, u);
                 render += ms(u, v);
                 total += ms(t, w);
@@ -127,6 +131,6 @@
         }
         std::cout << n << "," << (anim + render) / frames << "," << anim / frames << "," << render / frames
                   << "," << total / frames << "," << renderer.calls << "," << rss() << ","
-                  << (gpu < 0 ? -1 : gpu / frames) << std::endl;
+                  << (samples ? gpu / samples : -1) << "," << samples << std::endl;
     }
 }

~~~

Изменить `tests/Unit/Model3DTests.cpp`

~~~diff
--- a/tests/Unit/Model3DTests.cpp
+++ b/tests/Unit/Model3DTests.cpp
@@ -123,3 +123,17 @@
     EXPECT_EQ(c.file, "agent.glb");
 }
 #endif
+#ifdef GAMELL_ENABLE_3D
+TEST(Model3D, BlockbenchExporter) {
+    auto r = load("Assets/Models/exporter.glb");
+    ASSERT_EQ(r->parts.size(), 1u);
+    EXPECT_EQ(r->meshes.at(0).indices.size(), 36u);
+    EXPECT_EQ(r->images.at(0).getSize().y, 4u);
+    ASSERT_EQ(r->clips.at(0).name, "idle");
+    ASSERT_EQ(r->nodes.at(1).parent, 2);
+    Instance a(r);
+    a.base.play(*r, 0, true, 0);
+    a.update(.5);
+    EXPECT_NEAR(a.global[0][3].x, -.375f * std::sin(.8f), 1.e-5);
+}
+#endif

~~~

Создать `tools/exporter_probe.cjs`

~~~text
const fs=require('fs'),path=require('path');
const base=path.resolve(process.argv[2]);
global.THREE=require('three');
global.appVersion=JSON.parse(fs.readFileSync(path.join(base,'package.json'))).version;
global.Canvas={};global.Texture={all:[]};global.OutlinerNode={uuids:{}};
global.Image=class{};global.window=global;
global.FileReader=class{async readAsArrayBuffer(blob){this.result=await blob.arrayBuffer();this.onloadend?.({target:this});}};
const fixture=fs.readFileSync('Assets/Models/crate.glb');
const jsonSize=fixture.readUint32LE(12),g=JSON.parse(fixture.subarray(20,20+jsonSize)),source=g.bufferViews[0];
const png=fixture.subarray(28+jsonSize,28+jsonSize+source.byteLength);
global.document={createElement:()=>({getContext:()=>({drawImage(){}}),toBlob:cb=>cb(new Blob([png],{type:'image/png'}))})};
require(path.join(base,'js/lib/GLTFExporter.js'));
const scene=new THREE.Scene(),root=new THREE.Group(),arm=new THREE.Group();
root.name='root';arm.name='spine';arm.position.set(0,8,0);
const texture=new THREE.Texture({width:4,height:4});texture.flipY=false;
const mesh=new THREE.Mesh(new THREE.BoxGeometry(6,12,4),new THREE.MeshBasicMaterial({map:texture,color:0x68b0a4}));
mesh.position.set(0,6,0);arm.add(mesh);root.add(arm);scene.add(root);scene.updateMatrixWorld(true);
const track=new THREE.QuaternionKeyframeTrack(arm.uuid+'.quaternion',[0,.5,1],[0,0,0,1,0,0,Math.sin(.4),Math.cos(.4),0,0,0,1]);
new THREE.GLTFExporter().parse(scene,bytes=>fs.writeFileSync('Assets/Models/exporter.glb',Buffer.from(bytes)),{
 animations:[new THREE.AnimationClip('idle',1,[track])],onlyVisible:false,trs:true,binary:true,truncateDrawRange:false,forcePowerOfTwoTextures:true,scale_factor:1/16,embedImages:true,exportFaceColors:false});

~~~

Изменить `tools/make_models.py`

~~~diff
--- a/tools/make_models.py
+++ b/tools/make_models.py
@@ -31,7 +31,7 @@
         vs=[verts[k] for f in faces for k in f]
         attrs=dict(POSITION=add(vs),TEXCOORD_0=add([(0,1),(1,1),(1,0),(0,0)]*6))
         if skin:
-            attrs.update(JOINTS_0=add([(0,1,0,0)]*24,'H'),WEIGHTS_0=add([(1-y,y,0,0) for x,y,z in vs]))
+            attrs.update(JOINTS_0=add([(0,int(y),0,0) for x,y,z in vs],'H'),WEIGHTS_0=add([(1-.9*y,.9*y,0,0) for x,y,z in vs]))
             nodes[i]['skin']=0
         nodes[i]['mesh']=len(meshes)
         meshes.append(dict(primitives=[dict(attributes=attrs,indices=add([(k*4+j,) for k in range(6) for j in [0,1,2,0,2,3]],'H'),material=len(mats))]))
@@ -51,7 +51,8 @@
         r=node('root');box(r,(0,.38,0),(.9,.76,.9),'a76537')
         for y in [.08,.66]:box(r,(0,y,0),(.95,.09,.95),'e7b963')
     elif name=='skin':
-        r=node('root');b=node('joint',r,(0,.5,0));box(r,(0,0,0),(.5,1,.4),'65ddeb',True)
+        r=node('root');b=node('joint',r,(0,.5,0));box(None,(0,0,0),(.5,1,.4),'65ddeb',True)
+        g['scenes'][0]['nodes'].append(2)
         g['skins']=[dict(joints=[r,b],skeleton=r,inverseBindMatrices=add([(1,0,0,0,0,1,0,0,0,0,1,0,0,y,0,1) for y in [0,-.5]]))]
         clip('bend',[(b,'rotation',[rx(0),rx(1.4),rx(0)])])
     else:

~~~


## Реализация 10.3

Проверка преграды ставит дверь между телом и стволом. Ожидается вспышка на грани двери и урон только после открытия. AlphaAndDepth проверяет смешивание поверх синего фона и перекрытие второй модели ближней. CMake без изменений.

Изменить `tests/Integration/Model3DTests.cpp`

~~~diff
--- a/tests/Integration/Model3DTests.cpp
+++ b/tests/Integration/Model3DTests.cpp
@@ -159,3 +159,37 @@
     EXPECT_GT(changed, 50u);
 }
 #endif
+#ifdef GAMELL_ENABLE_3D
+TEST(Hybrid, AlphaAndDepth) {
+    auto asset = std::make_shared<model3d::Resource>(*model3d::load("Assets/Models/crate.glb"));
+    asset->parts.resize(1);
+    auto &m = asset->meshes.front().material;
+    m.image = -1;
+    m.color = {1, 0, 0, .5};
+    m.blend = true;
+    model3d::Pose pose(asset);
+    model3d::Renderer renderer;
+    sf::RenderTexture target;
+    ASSERT_TRUE(target.create(128, 128));
+    target.clear(sf::Color::Blue);
+    ASSERT_TRUE(renderer.draw(target, {64, 80}, {}, {{pose}}));
+    target.display();
+    auto color = target.getTexture().copyToImage().getPixel(64, 68);
+    EXPECT_NEAR(color.r, 128, 2);
+    EXPECT_NEAR(color.b, 128, 2);
+    auto back = std::make_shared<model3d::Resource>(*asset);
+    auto &dark = back->meshes.front().material;
+    dark.blend = false;
+    dark.color = {0, 1, 0, 1};
+    model3d::Pose rear(back);
+    auto front = std::make_shared<model3d::Resource>(*asset);
+    auto &red = front->meshes.front().material;
+    red.blend = false;
+    model3d::Pose nearPose(front);
+    target.clear(sf::Color::Blue);
+    ASSERT_TRUE(renderer.draw(target, {64, 80}, {},
+                              {{nearPose}, {rear, glm::translate(glm::mat4(1), {0, -.1f, -.2f})}}));
+    target.display();
+    EXPECT_EQ(target.getTexture().copyToImage().getPixel(64, 68), sf::Color::Red);
+}
+#endif

~~~

Изменить `tests/Integration/WeaponFlowTests.cpp`

~~~diff
--- a/tests/Integration/WeaponFlowTests.cpp
+++ b/tests/Integration/WeaponFlowTests.cpp
@@ -344,3 +344,37 @@
     EXPECT_EQ(other, sf::Vector2f(9, 8));
 }
 #endif
+
+#ifdef GAMELL_ENABLE_3D
+#include "C_Interactable.h"
+TEST_F(WeaponFlowTest, ModelMuzzleBeyondClosedDoorDoesNotBypassCover) {
+    Equip("WeaponDefault");
+    auto *system = m_systems.GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
+    ASSERT_TRUE(m_entities.AddComponent(m_player, Component::Model3D));
+    auto *model = m_entities.GetComponent<C_Model3D>(m_player, Component::Model3D);
+    std::stringstream config("agent.glb 32 0 32 0 weapon.WeaponDefault=pistol.glb");
+    model->ReadIn(config);
+    ASSERT_TRUE(model->open(system->models, model->file));
+    auto victim = SpawnZombie(m_entities, {100, 0});
+    Bitmask mask;
+    for (auto component : {Component::Type, Component::Position, Component::Collidable, Component::Interactable}) {
+        mask.turnOnBit(unsigned(component));
+    }
+    auto door = m_entities.AddEntity(mask);
+    m_entities.GetComponent<C_Type>(door, Component::Type)->SetType(EntityType::Door);
+    m_entities.GetComponent<C_Collidable>(door, Component::Collidable)->SetCollidable({10, -70, 5, 140});
+    ASSERT_TRUE(m_weapons->TryFire(m_player));
+    sf::Vector2f muzzle;
+    ASSERT_TRUE(system->TryGetAttachmentWorldPosition(m_player, "muzzle", muzzle));
+    EXPECT_GT(muzzle.x, 15);
+    std::vector<CombatEffects::Light> lights;
+    m_weapons->GetEffects().CollectLights(lights);
+    ASSERT_FALSE(lights.empty());
+    EXPECT_NEAR(lights.front().m_position.x, 10.f, .001f);
+    EXPECT_EQ(m_entities.GetComponent<C_HP>(victim, Component::HP)->GetHealth(), 100);
+    Run(.4f);
+    m_entities.GetComponent<C_Interactable>(door, Component::Interactable)->SetDoorOpened(true);
+    ASSERT_TRUE(m_weapons->TryFire(m_player));
+    EXPECT_EQ(m_entities.GetComponent<C_HP>(victim, Component::HP)->GetHealth(), 80);
+}
+#endif

~~~


## Реализация 10.4

UBSan обнаружил чтение значения 99 в старом тесте ItemCategory.UnknownValuePrintsUnknown. Указать фиксированный тип перечисления, сохраняя значения и обработку Unknown. Для Tracy добавить маркер кадра и ограниченное ожидание подключения к стенду до загрузки. Проверить ctest и отчёт tracy-csvexport.

Изменить `CMakeLists.txt`

~~~diff
--- a/CMakeLists.txt
+++ b/CMakeLists.txt
@@ -184,4 +184,8 @@
 if(GAMELL_ENABLE_3D AND GAMELL_BUILD_TESTS)
     add_executable(GameLL3DBench probes/Model3DBench.cpp)
     target_link_libraries(GameLL3DBench PRIVATE GameLLCore)
+    if(GAMELL_TRACY)
+        target_compile_definitions(GameLL3DBench PRIVATE GAMELL_TRACY)
+        target_link_libraries(GameLL3DBench PRIVATE Tracy::TracyClient)
+    endif()
 endif()

~~~

Изменить `probes/Model3DBench.cpp`

~~~diff
--- a/probes/Model3DBench.cpp
+++ b/probes/Model3DBench.cpp
@@ -2,6 +2,10 @@
 #define GL_SILENCE_DEPRECATION
 #include <SFML/OpenGL.hpp>
 #include <chrono>
+#include <thread>
+#ifdef GAMELL_TRACY
+#include <tracy/Tracy.hpp>
+#endif
 #include <iostream>
 #include <iomanip>
 #if defined(__APPLE__)
@@ -68,6 +72,11 @@
 }
 } // namespace
 int main() {
+#ifdef GAMELL_TRACY
+    // Allow a local capture client to attach before the first load.
+    for (int i = 0; i < 100 && !TracyIsConnected; ++i)
+        std::this_thread::sleep_for(std::chrono::milliseconds(50));
+#endif
     sf::RenderTexture target;
     if (!target.create(960, 540))
         return 1;
@@ -93,8 +102,11 @@
             auto &a = actors.emplace_back(asset);
             a.base.play(*asset, asset->clip("walk"), true, 0);
             a.base.time = i * .01f;
+            a.update(0);
+            a.upper.play(*asset, asset->clip("idle"), true, 0);
+            a.upper.update(*asset, 0);
             a.setMask(asset->find("spine"));
-            a.upper.play(*asset, asset->clip("aim"), true, 0);
+            a.upper.play(*asset, asset->clip("aim"), true, .12f);
         }
         constexpr int frames = 100;
         int samples = 0;
@@ -118,6 +130,9 @@
             auto v = Clock::now();
             glFinish();
             auto w = Clock::now();
+#ifdef GAMELL_TRACY
+            FrameMark;
+#endif
             double measured = timer.result();
             if (frame >= 0) {
                 if (measured > 0) {

~~~

Изменить `src/Items.h`

~~~diff
--- a/src/Items.h
+++ b/src/Items.h
@@ -7,7 +7,8 @@

     constexpr ItemId INVALID_ITEM_ID = 0;

-    enum ItemCategory {
+    // A fixed underlying type also represents unknown IDs from item data.
+    enum ItemCategory : std::uint32_t {
         Consumable,
         Ammo,
         Weapon,

~~~

## Реализация 11

Проверьте, что заголовки Model3D попали в GameLL.vcxproj и .filters, а в режиме OFF компилируется существующий движок. Повторите ON и OFF по [инструкции](04_Testing_Guide.md). Сравните результаты с таблицей, проверьте скриншот, сохраните результаты проверок и новые ограничения в 05. На этом этапе C++ и CMake не меняются. Текстовые листинги и накопленные изменения сверены с 33 файлами реализации. Двоичные модели, карта и автоматически генерируемые списки Visual Studio восстанавливаются отдельно.

### Если получена ветка с OpenBone

1. Сначала найдите настоящее определение C_Skeleton и код вычисления его экранного положения. Проверьте, свободен ли бит 16. При конфликте перенесите Model3D в конец перечисления и пересчитайте маски новых .entity, не меняя старые номера.
2. Сохраните все ветви старого рендера, подключите вызов DrawModel перед fallback. Выбор должен определяться данными конкретной Entity. Скрытый OpenBone может продолжать обновлять события, если от них зависит игровой код.
3. Передайте действующую функцию поиска точки в legacyAttachment (пример адаптера в 06). Контракт возвращает мировые координаты. Не применяйте матрицу камеры ещё раз.
4. Создайте сцену с тремя типами и проверьте одновременное попадание, смещение при зуме и отсутствие двойного выстрела. Реализация адаптера зависит от отсутствующих заголовков.
