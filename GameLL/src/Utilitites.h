#pragma once
#include <iostream>
#include <string>
#include <sstream>
#include <algorithm>
#include <random>
#include <ctime>

namespace Utils {
    // Absolute path of the game's data folder (the one holding nav/ and Assets/),
    // always ending in '/'. Found by walking up from the executable, then from the
    // current directory; the GAMELL_ROOT environment variable overrides both.
    // Forward slashes work on every platform, including Windows.
    std::string GetWorkingDirectory();

    // Thread-safe localtime on every platform.
    std::tm LocalTime(std::time_t i_time);

    inline void ReadQuotedString(std::stringstream &i_stream, std::string &i_string) {
        i_stream >> i_string;
        if (i_string.empty()) { return; }
        if (i_string.front() == '"') {
            while ((i_string.size() < 2 || i_string.back() != '"') && !i_stream.eof()) {
                std::string str;
                i_stream >> str;
                if (str.empty()) { break; }
                i_string.append(" " + str);
            }
        }
        i_string.erase(std::remove(i_string.begin(), i_string.end(), '"'), i_string.end());
    }

    inline float RandomRange(float min, float max) {
        static thread_local std::mt19937 rng{std::random_device{}()};
        std::uniform_real_distribution<float> dist(min, max);
        return dist(rng);
    }

    inline size_t RandomIndex(size_t count) {
        if (count == 0) { return 0; }
        static thread_local std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<size_t> dist(0, count - 1);
        return dist(rng);
    }
}
