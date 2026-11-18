#include "ScreenManager.h"
#include "StartupScreen.h"
#include "MainMenuScreen.h"
#include "PlaceholderScreen.h"
#include "CampaignScreen.h"
#include "SandboxScreen.h"
#include "GameplayScreen.h"
#include "ResultScreen.h"
#include "FailureScreen.h"
#include "GameFonts.h"
#include <SFML/Graphics.hpp>
#include <iostream>

using namespace std;

int main() {
    // SFML 2: ContextSettings uses antialiasingLevel
    sf::ContextSettings settings;
    settings.antialiasingLevel = 8;

    // SFML 2: VideoMode(width, height)
    sf::RenderWindow window(
        sf::VideoMode(GameFonts::UI_WINDOW_WIDTH, GameFonts::UI_WINDOW_HEIGHT),
        "VAULT HEIST - Tactical Data Structures",
        sf::Style::Titlebar | sf::Style::Close,
        settings
    );
    window.setFramerateLimit(60);

    ScreenManager screenManager;

    CampaignScreen*    campaignScreen = new CampaignScreen();
    GameplayScreen*    gameplayScreen = new GameplayScreen(false);
    GameplayScreen*    endlessScreen  = new GameplayScreen(true);
    ResultScreen*      resultScreen   = new ResultScreen();
    FailureScreen*     failureScreen  = new FailureScreen();
    PlaceholderScreen* notImplScreen  = new PlaceholderScreen("NOT IMPLEMENTED");

    campaignScreen->setGameplayScreen(gameplayScreen);
    campaignScreen->setNotImplementedScreen(notImplScreen);
    gameplayScreen->bindScreens(campaignScreen, resultScreen);
    endlessScreen->bindScreens(campaignScreen, resultScreen);
    resultScreen->setGameplayScreen(gameplayScreen);

    // Register screens (takes ownership and deletes them cleanly on exit).
    // The first registered screen (STARTUP) automatically becomes the initial screen.
    screenManager.registerScreen(ScreenID::STARTUP, new StartupScreen(), true);
    screenManager.registerScreen(ScreenID::MAIN_MENU, new MainMenuScreen(), true);
    screenManager.registerScreen(ScreenID::CAMPAIGN_MAP, campaignScreen, true);
    screenManager.registerScreen(ScreenID::GAMEPLAY, gameplayScreen, true);
    screenManager.registerScreen(ScreenID::RESULT, resultScreen, true);
    screenManager.registerScreen(ScreenID::FAILURE, failureScreen, true);
    screenManager.registerScreen(ScreenID::SANDBOX, new SandboxScreen(), true);
    screenManager.registerScreen(ScreenID::ENDLESS, endlessScreen, true);
    screenManager.registerScreen(ScreenID::LEADERBOARD, new PlaceholderScreen("LEADERBOARD"), true);
    screenManager.registerScreen(ScreenID::SETTINGS, new PlaceholderScreen("SETTINGS"), true);
    screenManager.registerScreen(ScreenID::NOT_IMPLEMENTED, notImplScreen, true);

    sf::Clock clock;

    cout << "====================================================" << endl;
    cout << "  VAULT HEIST - SFML 2 Event Loop Running" << endl;
    cout << "  - Frosted Glassmorphism UI Active" << endl;
    cout << "  - Type-safe Event Routing & Fancy Transitions" << endl;
    cout << "====================================================" << endl;

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();

        // Dragging the title bar pauses the loop; avoid one huge time step afterwards.
        if (dt > 0.1f) dt = 0.1f;

        // SFML 2: window.pollEvent(event)
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                continue;
            }

            screenManager.handleEvent(event, window);
        }

        // A screen (e.g. ESC on the startup screen) can ask the application to quit.
        if (screenManager.isQuitRequested()) {
            window.close();
            break;
        }

        screenManager.update(dt);

        window.clear(sf::Color(10, 13, 28));
        screenManager.draw(window);
        window.display();
    }

    return 0;
}
