#pragma once

#include <SFML/Graphics.hpp>
#include <iostream>
#include <fstream>
#include <string>

// ---------------------------------------------------------------------------
// GameFonts.h
//
// Main headings use SuperShiny; other interface text uses Wormhole Typewriter.
//
// The second font is loaded once, lazily, and shared by every screen.
// ---------------------------------------------------------------------------

namespace GameFonts {

    constexpr unsigned int UI_WINDOW_WIDTH  = 1600u;
    constexpr unsigned int UI_WINDOW_HEIGHT = 900u;
    constexpr float        UI_FONT_SCALE    = 1.25f;

    inline unsigned int scaleFont(unsigned int baseSize)
    {
        unsigned int scaled = static_cast<unsigned int>(static_cast<float>(baseSize) * UI_FONT_SCALE + 0.5f);
        return scaled > 0u ? scaled : 1u;
    }

    inline bool fileExists(const std::string& path)
    {
        std::ifstream f(path.c_str());
        return f.good();
    }

    inline const sf::Font* titleFont()
    {
        static sf::Font s_titleFont;
        static bool s_tried = false;
        static bool s_loaded = false;

        if (!s_tried) {
            s_tried = true;
            const char* candidates[] = {
                "assets/Fonts/SuperShiny-0v0rG.ttf",
                "SuperShiny-0v0rG.ttf",
                "../assets/Fonts/SuperShiny-0v0rG.ttf",
                "../../assets/Fonts/SuperShiny-0v0rG.ttf",
                "C:/Windows/Fonts/segoeui.ttf"
            };
            for (const char* path : candidates) {
                if (fileExists(path) && s_titleFont.loadFromFile(path)) {
                    s_loaded = true;
                    std::cout << "[GameFonts] Title font (SuperShiny): " << path << std::endl;
                    break;
                }
            }
        }
        return s_loaded ? &s_titleFont : nullptr;
    }

    inline const sf::Font* explanationFont()
    {
        static sf::Font s_font;
        static bool s_tried = false;
        static bool s_loaded = false;

        if (!s_tried) {
            s_tried = true;

            const char* candidates[] = {
                "assets/Fonts/WormholeTypewriter-q2P3d.ttf",
                "WormholeTypewriter-q2P3d.ttf",
                "../assets/Fonts/WormholeTypewriter-q2P3d.ttf",
                "../../assets/Fonts/WormholeTypewriter-q2P3d.ttf",
                "assets/Fonts/SuperShiny-0v0rG.ttf",
                "SuperShiny-0v0rG.ttf",
                "C:/Windows/Fonts/segoeui.ttf"
            };

            for (const char* path : candidates) {
                if (fileExists(path) && s_font.loadFromFile(path)) {
                    s_loaded = true;
                    std::cout << "[GameFonts] Explanation font: " << path << std::endl;
                    break;
                }
            }

            if (!s_loaded) {
                std::cerr << "[GameFonts] Warning: explanation font could not be loaded." << std::endl;
            }
        }

        return s_loaded ? &s_font : nullptr;
    }

    inline const sf::Font* manlineSlabsFont()
    {
        static sf::Font s_font;
        static bool s_tried = false;
        static bool s_loaded = false;

        if (!s_tried) {
            s_tried = true;
            const char* candidates[] = {
                "assets/Fonts/ManlineSlabs-xRWVj.ttf",
                "ManlineSlabs-xRWVj.ttf",
                "../assets/Fonts/ManlineSlabs-xRWVj.ttf",
                "../../assets/Fonts/ManlineSlabs-xRWVj.ttf"
            };
            for (const char* path : candidates) {
                if (fileExists(path) && s_font.loadFromFile(path)) {
                    s_loaded = true;
                    std::cout << "[GameFonts] Node and panel font (ManlineSlabs): " << path << std::endl;
                    break;
                }
            }
            if (!s_loaded) {
                std::cerr << "[GameFonts] Warning: ManlineSlabs font could not be loaded." << std::endl;
            }
        }

        return s_loaded ? &s_font : nullptr;
    }

    inline const sf::Font* gartuxGridFont()
    {
        static sf::Font s_font;
        static bool s_tried = false;
        static bool s_loaded = false;

        if (!s_tried) {
            s_tried = true;
            const char* candidates[] = {
                "assets/Fonts/Gartux Grid Trial.ttf",
                "Gartux Grid Trial.ttf",
                "../assets/Fonts/Gartux Grid Trial.ttf",
                "../../assets/Fonts/Gartux Grid Trial.ttf"
            };
            for (const char* path : candidates) {
                if (fileExists(path) && s_font.loadFromFile(path)) {
                    s_loaded = true;
                    std::cout << "[GameFonts] Small UI font (GartuxGrid): " << path << std::endl;
                    break;
                }
            }
            if (!s_loaded) {
                std::cerr << "[GameFonts] Warning: Gartux Grid Trial font could not be loaded." << std::endl;
            }
        }

        return s_loaded ? &s_font : nullptr;
    }

    // Gartux Grid Trial.ttf only includes A-Z, a-z, space, and a few symbols;
    // digits and punctuation contain trial placeholder blobs. Use Gartux Grid
    // for every supported letter run and seamlessly fall back for digits/symbols.
    inline bool isGartuxSupportedChar(char c)
    {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == ' ';
    }

    inline sf::Vector2f measureGartuxText(const std::string& str, unsigned int charSize,
        sf::Uint32 style, const sf::Font& fallbackFont, float letterSpacing = 1.0f)
    {
        const sf::Font* gFont = gartuxGridFont();
        const sf::Font& primary = (gFont != nullptr) ? *gFont : fallbackFont;
        const sf::Font* fbPtr = manlineSlabsFont();
        const sf::Font& fb = (fbPtr != nullptr) ? *fbPtr : fallbackFont;

        if (gFont == nullptr) {
            sf::Text t(str, fb, charSize);
            t.setStyle(style);
            t.setLetterSpacing(letterSpacing);
            sf::FloatRect b = t.getLocalBounds();
            return sf::Vector2f(b.width, b.height);
        }

        sf::Text runText;
        runText.setOrigin(0.0f, 0.0f);
        runText.setPosition(0.0f, 0.0f);
        runText.setStyle(style);
        runText.setLetterSpacing(letterSpacing);

        unsigned int fbSize = static_cast<unsigned int>(charSize * 0.92f + 0.5f);
        if (fbSize < 8u) fbSize = 8u;

        float totalW = 0.0f;
        float maxH = static_cast<float>(charSize) * 0.78f;
        size_t i = 0;
        while (i < str.size()) {
            bool useG = isGartuxSupportedChar(str[i]);
            size_t j = i + 1;
            while (j < str.size() && isGartuxSupportedChar(str[j]) == useG) ++j;

            runText.setFont(useG ? primary : fb);
            runText.setCharacterSize(useG ? charSize : fbSize);
            runText.setString(str.substr(i, j - i));
            sf::FloatRect rb = runText.getLocalBounds();
            totalW += runText.findCharacterPos(j - i).x;
            if (rb.height > maxH) maxH = rb.height;
            i = j;
        }
        return sf::Vector2f(totalW, maxH);
    }

    inline void drawGartuxText(sf::RenderWindow& window, const std::string& str,
        float x, float y, unsigned int charSize, sf::Color fillColor,
        sf::Uint32 style, const sf::Font& fallbackFont,
        bool centeredX = false, bool centeredY = false,
        float outlineThickness = 0.0f, sf::Color outlineColor = sf::Color::Transparent,
        float letterSpacing = 1.0f)
    {
        if (str.empty()) return;

        // Support multi-line strings cleanly by drawing each line sequentially
        size_t nl = str.find('\n');
        if (nl != std::string::npos) {
            float lineStep = static_cast<float>(charSize) * 1.32f;
            int lineCount = 1;
            for (size_t k = 0; k < str.size(); ++k) {
                if (str[k] == '\n') ++lineCount;
            }
            float curY = centeredY
                ? (y - static_cast<float>(lineCount - 1) * lineStep * 0.5f)
                : y;
            size_t start = 0;
            while (start <= str.size()) {
                size_t end = str.find('\n', start);
                std::string line = (end == std::string::npos) ? str.substr(start) : str.substr(start, end - start);
                if (!line.empty()) {
                    drawGartuxText(window, line, x, curY, charSize, fillColor, style,
                        fallbackFont, centeredX, centeredY, outlineThickness, outlineColor, letterSpacing);
                }
                if (end == std::string::npos) break;
                curY += lineStep;
                start = end + 1;
            }
            return;
        }

        const sf::Font* gFont = gartuxGridFont();
        const sf::Font& primary = (gFont != nullptr) ? *gFont : fallbackFont;
        const sf::Font* fbPtr = manlineSlabsFont();
        const sf::Font& fb = (fbPtr != nullptr) ? *fbPtr : fallbackFont;

        sf::Text runText;
        runText.setStyle(style);
        runText.setFillColor(fillColor);
        runText.setOutlineThickness(outlineThickness);
        runText.setOutlineColor(outlineColor);
        runText.setLetterSpacing(letterSpacing);

        if (gFont == nullptr) {
            runText.setFont(fb);
            runText.setCharacterSize(charSize);
            runText.setString(str);
            sf::FloatRect b = runText.getLocalBounds();
            float ox = centeredX ? (b.left + b.width * 0.5f) : 0.0f;
            float oy = centeredY ? (b.top + b.height * 0.5f) : 0.0f;
            runText.setOrigin(ox, oy);
            runText.setPosition(x, y);
            window.draw(runText);
            return;
        }

        sf::Vector2f totalSz = measureGartuxText(str, charSize, style, fallbackFont, letterSpacing);
        float startX = centeredX ? (x - totalSz.x * 0.5f) : x;
        // Measure baseline top of capital 'A' in Gartux to vertically center cleanly
        runText.setFont(primary);
        runText.setCharacterSize(charSize);
        runText.setString("A");
        sf::FloatRect refB = runText.getLocalBounds();
        float startY = centeredY ? (y - (refB.top + refB.height * 0.5f)) : y;

        unsigned int fbSize = static_cast<unsigned int>(charSize * 0.92f + 0.5f);
        if (fbSize < 8u) fbSize = 8u;
        runText.setFont(fb);
        runText.setCharacterSize(fbSize);
        runText.setString("0");
        sf::FloatRect fbRefB = runText.getLocalBounds();
        // Align digit/punctuation baseline to match Gartux letter baseline
        float fbOffsetY = (refB.top + refB.height) - (fbRefB.top + fbRefB.height);

        runText.setOrigin(0.0f, 0.0f);
        float curX = startX;
        size_t i = 0;
        while (i < str.size()) {
            bool useG = isGartuxSupportedChar(str[i]);
            size_t j = i + 1;
            while (j < str.size() && isGartuxSupportedChar(str[j]) == useG) ++j;

            runText.setFont(useG ? primary : fb);
            runText.setCharacterSize(useG ? charSize : fbSize);
            runText.setString(str.substr(i, j - i));
            runText.setPosition(curX, useG ? startY : (startY + fbOffsetY));
            window.draw(runText);
            // findCharacterPos returns transformed (world-space) coordinates,
            // which already include runText's curX position.
            curX = runText.findCharacterPos(j - i).x;
            i = j;
        }
    }
}
