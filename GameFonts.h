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
}
