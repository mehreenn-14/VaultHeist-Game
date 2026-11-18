#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>

// Screen Identifier Constants
namespace ScreenID {
    static const int NONE = -1;
    static const int STARTUP = 0;
    static const int CAMPAIGN_MAP = 1;
    static const int GAMEPLAY = 2;
    static const int RESULT = 3;
    static const int SANDBOX = 4;  // SandboxScreen
    static const int PAUSE   = 5;  // PauseMenu (modal — owner decides transition)
    static const int MAIN_MENU   = 6;
    static const int ENDLESS     = 7;
    static const int LEADERBOARD = 8;
    static const int SETTINGS        = 9;
    static const int FAILURE         = 10;
    static const int NOT_IMPLEMENTED = 11;
}

class Screen {
public:
    virtual ~Screen() {}

    virtual void update(float dt) = 0;
    virtual void draw(sf::RenderWindow& window) = 0;

    // We force the window parameter so we can always use mapPixelToCoords
    virtual void handleEvent(const sf::Event& event, const sf::RenderWindow& window) = 0;

    virtual int getNextScreen() const { return ScreenID::NONE; }
    virtual void resetNextScreen() {}
    virtual void onEnter() {}
    virtual void onExit() {}

    bool isQuitRequested() const { return m_quitRequested; }
    void resetQuitRequest() { m_quitRequested = false; }

protected:
    bool m_quitRequested = false;
};