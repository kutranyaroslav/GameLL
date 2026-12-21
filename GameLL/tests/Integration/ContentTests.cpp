// Checks that every reference between the game's data files points at something
// that exists: resource tables -> files, maps -> entities, entities -> sprite
// sheets and sounds, sheets -> textures, sounds -> audio, items -> icons,
// recipes -> items, interfaces -> styles.
//
// Known gaps (art and files that are not in the repository yet) are listed in
// known_missing.txt next to this file. A test fails on any problem that is not
// listed, and also when a listed problem is gone, so the list stays accurate.

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "Utilitites.h"
#include "EventManager.h"
#include "WeaponCatalog.h"

namespace fs = std::filesystem;

namespace {
    const std::string &Root() {
        static const std::string root = Utils::GetWorkingDirectory();
        return root;
    }

    // Lines of a data file without '\r', blank lines and '|' comment lines.
    std::vector<std::string> DataLines(const fs::path &i_file) {
        std::vector<std::string> lines;
        std::ifstream in(i_file);
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') { line.pop_back(); }
            const auto first = line.find_first_not_of(" \t");
            if (first == std::string::npos || line[first] == '|') { continue; }
            lines.push_back(line.substr(first));
        }
        return lines;
    }

    std::vector<std::string> Tokens(const std::string &i_line) {
        std::vector<std::string> tokens;
        std::istringstream stream(i_line);
        std::string token;
        while (stream >> token) { tokens.push_back(token); }
        return tokens;
    }

    // "Name /path/with spaces.png" tables (textures.cfg, fonts.cfg, ...).
    std::map<std::string, std::string> ResourceTable(const std::string &i_cfg) {
        std::map<std::string, std::string> table;
        for (const std::string &line: DataLines(Root() + "nav/" + i_cfg)) {
            const auto space = line.find_first_of(" \t");
            if (space == std::string::npos) { continue; }
            std::string path = line.substr(line.find_first_not_of(" \t", space));
            while (!path.empty() && (path.back() == ' ' || path.back() == '\t')) { path.pop_back(); }
            table[line.substr(0, space)] = path;
        }
        return table;
    }

    bool Exists(const std::string &i_relative) {
        std::string relative = i_relative;
        while (!relative.empty() && (relative.front() == '/' || relative.front() == '\\')) { relative.erase(0, 1); }
        std::error_code error;
        return fs::exists(fs::path(Root()) / relative, error);
    }

    std::vector<fs::path> FilesWithExtension(const std::string &i_folder, const std::string &i_extension) {
        std::vector<fs::path> files;
        std::error_code error;
        for (fs::directory_iterator it(Root() + i_folder, error), end; !error && it != end; it.increment(error)) {
            if (it->path().extension() == i_extension) { files.push_back(it->path()); }
        }
        std::sort(files.begin(), files.end());
        return files;
    }

    std::set<std::string> KnownMissing() {
        std::set<std::string> known;
        const fs::path list = fs::path(Root()) / "tests/Integration/known_missing.txt";
        std::ifstream in(list);
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') { line.pop_back(); }
            if (line.empty() || line[0] == '#') { continue; }
            known.insert(line);
        }
        return known;
    }

    // Compares the problems one test found (all starting with i_kind) with the
    // known_missing.txt entries of that kind.
    void ExpectOnlyKnownProblems(const std::string &i_kind, const std::set<std::string> &i_problems) {
        std::set<std::string> known;
        for (const std::string &entry: KnownMissing()) {
            if (entry.rfind(i_kind + ": ", 0) == 0) { known.insert(entry); }
        }
        std::string unexpected, resolved;
        for (const std::string &problem: i_problems) {
            if (!known.count(problem)) { unexpected += "\n  " + problem; }
        }
        for (const std::string &entry: known) {
            if (!i_problems.count(entry)) { resolved += "\n  " + entry; }
        }
        EXPECT_TRUE(unexpected.empty()) << "Broken references (fix them, or add them to known_missing.txt):"
                                        << unexpected;
        EXPECT_TRUE(resolved.empty()) << "Fixed, remove these lines from known_missing.txt:" << resolved;
    }
}

TEST(Content, GameDataFolderIsFound) {
    EXPECT_TRUE(Exists("nav/textures.cfg")) << "Data folder: " << Root();
}

TEST(Content, ResourceTablesPointAtExistingFiles) {
    for (const std::string cfg: {"textures.cfg", "fonts.cfg", "shaders.cfg", "audios.cfg"}) {
        const std::string kind = "file in " + cfg;
        std::set<std::string> problems;
        for (const auto &[name, path]: ResourceTable(cfg)) {
            if (!Exists(path)) { problems.insert(kind + ": " + path); }
        }
        ExpectOnlyKnownProblems(kind, problems);
    }
}

TEST(Content, MapsReferenceExistingEntitiesAndMaps) {
    std::set<std::string> entities, maps;
    for (const fs::path &map: FilesWithExtension("Assets/maps", ".map")) {
        for (const std::string &line: DataLines(map)) {
            const auto tokens = Tokens(line);
            if (tokens.size() >= 2 && tokens[0] == "ENTITY" && !Exists("Assets/Entities/" + tokens[1] + ".entity")) {
                entities.insert("entity: " + tokens[1] + " (" + map.filename().string() + ")");
            }
            if (tokens.size() >= 2 && tokens[0] == "NEXTMAP" && !Exists("Assets/maps/" + tokens[1])) {
                maps.insert("map: " + tokens[1] + " (" + map.filename().string() + ")");
            }
        }
    }
    ExpectOnlyKnownProblems("entity", entities);
    ExpectOnlyKnownProblems("map", maps);
}

TEST(Content, EntitiesReferenceExistingSheetsAndSounds) {
    std::set<std::string> sheets, sounds;
    for (const fs::path &entity: FilesWithExtension("Assets/Entities", ".entity")) {
        for (const std::string &line: DataLines(entity)) {
            const auto tokens = Tokens(line);
            if (tokens.size() < 3 || tokens[0] != "Component") { continue; }
            if (tokens[1] == "1" && !Exists("Assets/SpriteSheets/" + tokens[2] + ".sheet")) {
                sheets.insert("sheet: " + tokens[2] + " (" + entity.filename().string() + ")");
            }
            if (tokens[1] == "6") { // SoundEmitter: Event=Sound:frames ...
                for (std::size_t i = 2; i < tokens.size(); ++i) {
                    const auto equals = tokens[i].find('=');
                    if (equals == std::string::npos) { continue; }
                    const std::string sound = tokens[i].substr(equals + 1, tokens[i].find(':') - equals - 1);
                    if (!Exists("Assets/SoundsFiles/" + sound + ".sound")) {
                        sounds.insert("sound: " + sound + " (" + entity.filename().string() + ")");
                    }
                }
            }
        }
    }
    ExpectOnlyKnownProblems("sheet", sheets);
    ExpectOnlyKnownProblems("sound", sounds);
}

TEST(Content, SheetsReferenceKnownTextures) {
    const auto textures = ResourceTable("textures.cfg");
    std::set<std::string> problems;
    for (const fs::path &sheet: FilesWithExtension("Assets/SpriteSheets", ".sheet")) {
        for (const std::string &line: DataLines(sheet)) {
            const auto tokens = Tokens(line);
            if (tokens.size() == 3 && tokens[0] == "0" && !textures.count(tokens[2])) {
                problems.insert("texture name: " + tokens[2] + " (" + sheet.filename().string() + ")");
            }
        }
    }
    ExpectOnlyKnownProblems("texture name", problems);
}

TEST(Content, SoundsReferenceKnownAudio) {
    const auto audio = ResourceTable("audios.cfg");
    std::set<std::string> problems;
    for (const fs::path &sound: FilesWithExtension("Assets/SoundsFiles", ".sound")) {
        for (const std::string &line: DataLines(sound)) {
            const auto tokens = Tokens(line);
            if (tokens.size() >= 2 && tokens[0] == "Audio" && !audio.count(tokens[1])) {
                problems.insert("audio name: " + tokens[1] + " (" + sound.filename().string() + ")");
            }
        }
    }
    ExpectOnlyKnownProblems("audio name", problems);
}

TEST(Content, ItemsAndRecipesAreConsistent) {
    const auto textures = ResourceTable("textures.cfg");
    std::set<std::string> items, icons, recipes;
    for (const std::string &line: DataLines(Root() + "nav/Items.cfg")) {
        const auto tokens = Tokens(line);
        if (tokens.empty()) { continue; }
        items.insert(tokens[0]);
        // Icon is the first token after the quoted display name.
        const auto closing = line.find('"', line.find('"') + 1);
        if (closing == std::string::npos) { continue; }
        const auto rest = Tokens(line.substr(closing + 1));
        if (!rest.empty() && !textures.count(rest[0])) { icons.insert("item icon: " + rest[0] + " (" + tokens[0] + ")"); }
    }
    for (const std::string &line: DataLines(Root() + "nav/Recepies.cfg")) {
        const auto tokens = Tokens(line);
        for (std::size_t i = 1; i < tokens.size() && i < 4; ++i) {
            if (!items.count(tokens[i])) { recipes.insert("recipe item: " + tokens[i] + " (" + tokens[0] + ")"); }
        }
    }
    ExpectOnlyKnownProblems("item icon", icons);
    ExpectOnlyKnownProblems("recipe item", recipes);
}

TEST(Content, InterfacesReferenceExistingStyles) {
    std::set<std::string> problems;
    for (const fs::path &ui: FilesWithExtension("Assets/GUI/Interfaces", ".interface")) {
        for (const std::string &line: DataLines(ui)) {
            for (const std::string &token: Tokens(line)) {
                if (token.size() > 6 && token.compare(token.size() - 6, 6, ".style") == 0 &&
                    !Exists("Assets/GUI/Styles/" + token)) {
                    problems.insert("style: " + token + " (" + ui.filename().string() + ")");
                }
            }
        }
    }
    ExpectOnlyKnownProblems("style", problems);
}

// Building from GameLL.sln needs every source in GameLL.vcxproj; it fell 21 files
// behind before. Add new files there too (CMake picks them up on its own).
TEST(Content, VisualStudioProjectListsEverySource) {
    std::ifstream project(Root() + "GameLL.vcxproj");
    ASSERT_TRUE(project) << "GameLL.vcxproj not found in " << Root();
    const std::string text((std::istreambuf_iterator<char>(project)), std::istreambuf_iterator<char>());
    std::string missing;
    std::error_code error;
    for (fs::recursive_directory_iterator it(Root() + "src", error), end; !error && it != end; it.increment(error)) {
        const auto extension = it->path().extension();
        if (extension != ".cpp" && extension != ".h") { continue; }
        // Shared macOS volumes can store AppleDouble metadata next to a
        // source. Verify the signature so a real source can never be hidden.
        if (it->path().filename().string().rfind("._", 0) == 0) {
            std::ifstream sidecar(it->path(), std::ios::binary);
            char signature[4]{};
            if (sidecar.read(signature, 4) && signature[0] == 0 && signature[1] == 5 &&
                signature[2] == 0x16 && signature[3] == 7) { continue; }
        }
        std::string relative = fs::relative(it->path(), Root()).generic_string();
        std::replace(relative.begin(), relative.end(), '/', '\\');
        if (text.find("Include=\"" + relative + "\"") == std::string::npos) { missing += "\n  " + relative; }
    }
    EXPECT_TRUE(missing.empty()) << "Not in GameLL.vcxproj; run python3 tools/sync_vcxproj.py:" << missing;
}

// A typo in binding_config.cfg used to crash the game at start.
TEST(Content, EveryBindingParses) {
    std::ifstream file(Root() + "nav/binding_config.cfg");
    ASSERT_TRUE(file);
    std::string line, problems;
    while (std::getline(file, line)) {
        std::string error;
        delete EventManager::ParseBinding(line, error);
        if (!error.empty()) { problems += "\n  " + error; }
    }
    EXPECT_TRUE(problems.empty()) << problems;
}

TEST(Content, WeaponsUseRealItems) {
    WeaponCatalog catalog;
    ASSERT_TRUE(catalog.Load());
    std::set<std::string> items;
    for (const std::string &line: DataLines(Root() + "nav/Items.cfg")) {
        const auto tokens = Tokens(line);
        if (!tokens.empty()) { items.insert(tokens[0]); }
    }
    std::string problems;
    for (const std::string &line: DataLines(Root() + "nav/Weapons.cfg")) {
        const auto tokens = Tokens(line);
        if (tokens.empty()) { continue; }
        if (!items.count(tokens[0])) { problems += "\n  weapon " + tokens[0] + " is not in Items.cfg"; }
        const WeaponDef *def = catalog.Find(tokens[0]);
        if (def && !def->m_ammo.empty() && !items.count(def->m_ammo)) {
            problems += "\n  ammunition " + def->m_ammo + " is not in Items.cfg";
        }
        for (const std::string *sound: {&def->m_fireSound, &def->m_reloadSound, &def->m_dryFireSound,
                                        &def->m_bounceSound}) {
            if (def && !sound->empty() && !Exists("Assets/SoundsFiles/" + *sound + ".sound")) {
                problems += "\n  sound " + *sound + " (" + tokens[0] + ") has no .sound file";
            }
        }
    }
    EXPECT_TRUE(problems.empty()) << problems;
}
