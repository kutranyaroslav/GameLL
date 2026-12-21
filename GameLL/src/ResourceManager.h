#pragma once
#include "dev/Profiler.h"
#include<string>
#include<sstream>
#include<fstream>
#include<unordered_map>
#include "Utilitites.h"

template<typename Derived, typename T>
class ResourceManager {
public:
    ResourceManager(const std::string &i_pathsFile) {
        LoadPaths(i_pathsFile);
    }

    virtual ~ResourceManager() { PurgeResources(); }
    //The way to get certain resource that was require before
    T *GetResource(const std::string &i_id) {
        auto res = Find(i_id);
        return res ? res->first : nullptr;
    }

    std::string GetPath(const std::string &i_id) {
        auto path = m_paths.find(i_id);
        return (path != m_paths.end() ? path->second : "");
    }

    bool RequireResource(const std::string &i_id) {
        if (i_id == "WeaponDefaultSingleShot") {
            printf("debug");
        }

        auto res = Find(i_id);
        if (res) {
            ++res->second;
            return true;
        }
        auto path = m_paths.find(i_id);
        if (path == m_paths.end()) { return false; }
        // Cache hits return above. Only synchronous loads carry a resource id.
        GAMELL_PROFILE_SCOPE_TEXT("Resource / cache miss", i_id);
        T *resource = Load(path->second);
        if (!resource) { return false; }
        m_resources.emplace(i_id, std::make_pair(resource, 1));
        GAMELL_PROFILE_ALLOC(resource, sizeof(T));
        GAMELL_PROFILE_COUNT(loads, 1);
        return true;
    }

    bool ReleaseResource(const std::string &i_id) {
        auto res = Find(i_id);
        if (!res) { return false; }
        --res->second;
        if (!res->second) { Unload(i_id); }
        return true;
    }

    void PurgeResources() {
        GAMELL_PROFILE_SCOPE_VALUE("Resource / purge", m_resources.size());
        GAMELL_PROFILE_COUNT(unloads, m_resources.size());
        while (m_resources.begin() != m_resources.end()) {
            GAMELL_PROFILE_FREE(m_resources.begin()->second.first);
            delete m_resources.begin()->second.first;
            m_resources.erase(m_resources.begin());
        }
    }

    T *Load(const std::string &i_path) {
        return static_cast<Derived *>(this)->Load(i_path);
    }

    bool Unload(const std::string &i_id) {
        auto itr = m_resources.find(i_id);
        if (itr == m_resources.end()) { return false; }
        GAMELL_PROFILE_SCOPE_TEXT("Resource / unload", i_id);
        GAMELL_PROFILE_FREE(itr->second.first);
        GAMELL_PROFILE_COUNT(unloads, 1);
        delete itr->second.first;
        m_resources.erase(itr);
        return true;
    }

    void LoadPaths(const std::string &i_pathFile) {
        GAMELL_PROFILE_SCOPE_TEXT("Resource / read paths", i_pathFile);
        std::ifstream paths;
        std::string directory = Utils::GetWorkingDirectory();
        std::string fullway = directory + "nav//" + i_pathFile;
        paths.open(fullway);
        if (paths.is_open()) {
            std::string line;
            while (std::getline(paths, line)) {
                if (!line.empty() && line.back() == '\r') { line.pop_back(); }
                if (line.empty()) { continue; }
                if (line[0] == '|') { continue; }
                std::stringstream keystream(line);
                std::string pathName;
                std::string path;
                if (!(keystream >> pathName)) { continue; }
                if (!std::getline(keystream >> std::ws, path) || path.empty()) { continue; }
                m_paths.emplace(pathName, path);
            }
            paths.close();
            return;
        }
        std::cerr << "Error can not open the file from this path " << i_pathFile << "\n";
    }

private:
    std::unordered_map<std::string, std::pair<T *, unsigned int> > m_resources;
    std::unordered_map<std::string, std::string> m_paths;

    std::pair<T *, unsigned int> *Find(const std::string &i_id) {
        if (i_id == "") { return nullptr; }
        auto itr = m_resources.find(i_id);
        return itr != m_resources.end() ? &itr->second : nullptr;
    }
};
