#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <vector>

namespace ExamineText {
    // Include glyph bearings on either side of the text origin.
    inline sf::Vector2f Extent(const sf::Text &text) {
        const auto b = text.getLocalBounds();
        return {
            std::max(0.f, b.left + b.width) - std::min(0.f, b.left),
            std::max(0.f, b.top + b.height) - std::min(0.f, b.top)
        };
    }

    // Measures Unicode text with the same font/size as the GUI label. Long words
    // are split too, so a note cannot run outside its reading area.
    inline std::vector<sf::String> Paginate(const sf::String &text, const sf::Font &font,
                                            unsigned size, float width, unsigned linesPerPage) {
        std::vector<sf::String> lines;
        sf::String line;
        sf::Text measure("", font, size);
        auto tooWide = [&](const sf::String &value) {
            measure.setString(value);
            return Extent(measure).x > width;
        };
        for (sf::Uint32 character: text) {
            if (character == '\r') { continue; }
            if (character == '\n') {
                lines.push_back(line);
                line.clear();
                continue;
            }
            line += character;
            if (line.getSize() > 1 && tooWide(line)) {
                std::size_t space = sf::String::InvalidPos;
                for (std::size_t i = 1; i < line.getSize(); ++i) {
                    if (line[i] == ' ') { space = i; }
                }
                if (space != sf::String::InvalidPos) {
                    lines.push_back(line.substring(0, space));
                    line = line.substring(space + 1);
                } else {
                    lines.push_back(line.substring(0, line.getSize() - 1));
                    line = sf::String(character);
                }
            }
        }
        lines.push_back(line);
        std::vector<sf::String> pages;
        linesPerPage = std::max(1u, linesPerPage);
        for (std::size_t i = 0; i < lines.size(); i += linesPerPage) {
            sf::String page;
            for (std::size_t j = i; j < std::min(lines.size(), i + linesPerPage); ++j) {
                if (j != i) { page += '\n'; }
                page += lines[j];
            }
            pages.push_back(page);
        }
        return pages;
    }

    inline std::vector<sf::String> DocumentPages(const sf::String &text,
                                                 const sf::Font &font, unsigned size, float width, float height) {
        // Wrap first, then measure each candidate page using the label's font.
        const auto lines = Paginate(text, font, size, width, 1);
        const float spacing = font.getLineSpacing(size);
        sf::Text measure("", font, size);
        std::vector<sf::String> pages;
        sf::String page;
        unsigned count = 0;
        for (const auto &line: lines) {
            sf::String candidate = page;
            if (count) { candidate += '\n'; }
            candidate += line;
            measure.setString(candidate);
            if (count && (Extent(measure).y > height ||
                          count * spacing + size > height)) {
                pages.push_back(page);
                page = line;
                count = 1;
            } else {
                page = candidate;
                ++count;
            }
        }
        pages.push_back(page);
        return pages;
    }

    inline sf::String Utf8(const std::string &text) {
        return sf::String::fromUtf8(text.begin(), text.end());
    }
}
