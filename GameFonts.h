#pragma once

#include <SFML/Graphics.hpp>
#include <iostream>
#include <fstream>
#include <string>

// ---------------------------------------------------------------------------
// GameFonts.h
//
// Fonts in assets/Fonts, alphabetical (.ttf files only):
//   1. SuperShiny-0v0rG.ttf          -> titles, buttons, HUD
//   2. WormholeTypewriter-q2P3d.ttf  -> explanation / simple paragraph text
//
// The second font is loaded once, lazily, and shared by every screen.
// ---------------------------------------------------------------------------

namespace GameFonts {

    inline bool fileExists(const std::string& path)
    {
        std::ifstream f(path.c_str());
        return f.good();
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
}
