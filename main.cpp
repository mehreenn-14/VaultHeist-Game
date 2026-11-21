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
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <iostream>

using namespace std;

static bool loadFirst10SecondsAudio(sf::SoundBuffer& outBuffer) {
    const char* candidates[] = {
        "assets/Audio/gameaudio.wav",
        "../assets/Audio/gameaudio.wav",
        "../../assets/Audio/gameaudio.wav",
        "gameaudio.wav"
    };

    sf::SoundBuffer fullBuffer;
    bool loaded = false;
    for (const char* path : candidates) {
        if (fullBuffer.loadFromFile(path)) {
            cout << "[Audio] Loaded background audio: " << path << endl;
            loaded = true;
            break;
        }
    }
    if (!loaded) {
        cerr << "[Audio] Warning: gameaudio.wav could not be loaded." << endl;
        return false;
    }

    unsigned int channels = fullBuffer.getChannelCount();
    unsigned int sampleRate = fullBuffer.getSampleRate();
    sf::Uint64 totalSamples = fullBuffer.getSampleCount();
    if (channels == 0u || sampleRate == 0u || totalSamples == 0u) {
        return false;
    }

    // Slice strictly the first 10 seconds so only the first 10s ever plays
    sf::Uint64 maxSamples = static_cast<sf::Uint64>(10u) * sampleRate * channels;
    sf::Uint64 sliceSamples = (totalSamples < maxSamples) ? totalSamples : maxSamples;

    const sf::Int16* raw = fullBuffer.getSamples();
    sf::Int16* clipped = new sf::Int16[static_cast<size_t>(sliceSamples)];
    for (sf::Uint64 i = 0; i < sliceSamples; ++i) {
        clipped[i] = raw[i];
    }

    // Subtle 25ms micro-fade at the loop seam to prevent any click on loop wrap
    sf::Uint64 fadeFrames = sampleRate / 40u; // 25ms
    sf::Uint64 totalFrames = sliceSamples / channels;
    if (fadeFrames > totalFrames / 4u) fadeFrames = totalFrames / 4u;
    for (sf::Uint64 f = 0; f < fadeFrames; ++f) {
        float gainOut = static_cast<float>(fadeFrames - 1u - f) / static_cast<float>(fadeFrames);
        float gainIn  = static_cast<float>(f) / static_cast<float>(fadeFrames);
        sf::Uint64 outFrame = totalFrames - fadeFrames + f;
        for (unsigned int c = 0; c < channels; ++c) {
            clipped[outFrame * channels + c] = static_cast<sf::Int16>(
                static_cast<float>(clipped[outFrame * channels + c]) * gainOut);
            clipped[f * channels + c] = static_cast<sf::Int16>(
                static_cast<float>(clipped[f * channels + c]) * gainIn);
        }
    }

    bool ok = outBuffer.loadFromSamples(clipped, sliceSamples, channels, sampleRate);
    delete[] clipped;
    return ok;
}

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

    // Background game audio: loops only the first 10 seconds throughout the game,
    // pauses on the alarm screen, and resumes when exiting the alarm screen.
    sf::SoundBuffer gameAudioBuffer;
    sf::Sound gameAudio;
    bool gameAudioLoaded = loadFirst10SecondsAudio(gameAudioBuffer);
    if (gameAudioLoaded) {
        gameAudio.setBuffer(gameAudioBuffer);
        gameAudio.setLoop(true);
        gameAudio.setVolume(50.0f);
        gameAudio.play();
    }
    bool wasOnAlarmScreen = false;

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

        // Stop/pause background audio on alarm screen and resume when exiting it
        int curScreenId = screenManager.getCurrentScreenId();
        bool onAlarmScreen =
            (curScreenId == ScreenID::FAILURE) ||
            (curScreenId == ScreenID::RESULT && resultScreen->isAlarmScreen()) ||
            (curScreenId == ScreenID::GAMEPLAY && gameplayScreen->isAlarmActive()) ||
            (curScreenId == ScreenID::ENDLESS && endlessScreen->isAlarmActive());

        if (wasOnAlarmScreen && !onAlarmScreen) {
            gameplayScreen->stopAlarmSound();
            endlessScreen->stopAlarmSound();
        }
        wasOnAlarmScreen = onAlarmScreen;

        if (gameAudioLoaded) {
            if (onAlarmScreen) {
                if (gameAudio.getStatus() == sf::Sound::Playing) {
                    gameAudio.pause();
                }
            }
            else {
                if (gameAudio.getStatus() != sf::Sound::Playing) {
                    gameAudio.play();
                }
            }
        }

        window.clear(sf::Color(10, 13, 28));
        screenManager.draw(window);
        window.display();
    }

    return 0;
}
