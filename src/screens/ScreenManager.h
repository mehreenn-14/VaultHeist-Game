#pragma once

#include "screens/Screen.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>

// Transition Phase Constants
namespace FadePhase {
    static const int IDLE = 0;
    static const int FADE_OUT = 1;
    static const int FADE_IN = 2;
}

class ScreenManager {
public:
    static const int MAX_SCREENS = 16;

    ScreenManager();
    ~ScreenManager();

    ScreenManager(const ScreenManager&) = delete;
    ScreenManager& operator=(const ScreenManager&) = delete;

    void registerScreen(int screenId, Screen* screen, bool takeOwnership = true);
    Screen* getScreen(int screenId);
    void setInitialScreen(int screenId);

    // Returns true if the change (or transition) was actually started.
    bool changeScreen(int targetScreenId, float fadeDuration = 0.45f);

    bool isTransitioning() const { return m_fadePhase != FadePhase::IDLE; }
    int getCurrentScreenId() const { return m_currentScreenId; }

    // True if the active screen has asked the application to quit.
    bool isQuitRequested() const;

    void update(float dt);
    void draw(sf::RenderWindow& window);

    void handleEvent(const sf::Event& event, const sf::RenderWindow& window);

    void setFadeColor(const sf::Color& color);

private:
    float evaluateEase(float t) const;

private:
    Screen* m_screens[MAX_SCREENS];
    bool    m_ownsScreen[MAX_SCREENS];

    int     m_currentScreenId;
    int     m_targetScreenId;

    int     m_fadePhase;
    float   m_defaultFadeDuration;
    float   m_fadeDuration;
    float   m_fadeTimer;
    float   m_fadeAlpha;

    sf::RectangleShape m_fadeOverlay;
    sf::RectangleShape m_neonAccentLine;
    sf::Color          m_fadeColor;
};