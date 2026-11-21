#pragma once

#include "Screen.h"
#include "StartupScreen.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <cmath>
#include <iostream>
#include <fstream>
#include <string>

// Add to Screen.h ScreenID namespace: static const int SANDBOX = 4; static const int PAUSE = 5;

class GameplayScreen;

class ResultScreen : public Screen {
public:
    ResultScreen();
    ~ResultScreen() override;

    ResultScreen(const ResultScreen&) = delete;
    ResultScreen& operator=(const ResultScreen&) = delete;

    bool loadFont(const std::string& fontPath = "");
    bool loadBackground(const std::string& texturePath);

    void update(float dt) override;
    void draw(sf::RenderWindow& window) override;
    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;

    int  getNextScreen() const override;
    void resetNextScreen() override;
    void onEnter() override;

    void setGameplayScreen(GameplayScreen* gpScreen);
    bool isAlarmScreen() const { return !m_isWin; }

    // Set result data before transitioning to this screen (supports both win & fail states)
    void setResult(int score, int steps, int optimal, int stars, const char* levelName,
                   int penalties = 0, bool isWin = true, int currentLevelId = 10,
                   int nextLevelId = -1, bool isEndless = false,
                   GameplayScreen* sourceGameplay = nullptr,
                   const char* sortedArrayText = "",
                   const char* achievementBadge = "");

private:
    enum ButtonAction {
        BTN_NONE = 0,
        BTN_NEXT_LEVEL = 1,
        BTN_RETRY = 2,
        BTN_BACK_TO_MAP = 3
    };

    void updateLayout(float windowWidth, float windowHeight);
    void updateButtonVisuals(int btnIndex);
    void destroyTexts();
    void updateStatsTexts();
    void configureButtons();
    void activateButtonAction(int action);
    bool loadFailBackground(const std::string& texturePath);

private:
    sf::Vector2f       m_windowSize;

    // Background (win + fail/intruder)
    sf::RectangleShape m_solidBackground;
    sf::RectangleShape m_tintRect;
    sf::RectangleShape m_failTintRect;
    sf::Texture        m_bgTexture;
    sf::Sprite*        m_bgSprite;
    bool               m_hasBgTexture;
    sf::Texture        m_failBgTexture;
    sf::Sprite*        m_failBgSprite;
    bool               m_hasFailBgTexture;

    // Font
    sf::Font           m_font;
    bool               m_fontLoaded;

    // Card geometry
    float              m_cardX, m_cardY, m_cardW, m_cardH;

    // Card vertex arrays
    sf::VertexArray    m_cardGlowVA;
    sf::VertexArray    m_cardBodyVA;
    sf::VertexArray    m_cardOutlineVA;

    // Button vertex arrays (3 buttons: Retry, Next Level, Main Menu)
    sf::VertexArray    m_btnBodyVA[3];
    sf::VertexArray    m_btnOutlineVA[3];
    sf::VertexArray    m_btnGlowVA[3];

    // Button geometry (active count is 1 or 2)
    int                m_activeBtnCount;
    int                m_btnActions[3];
    float              m_btnX[3];
    float              m_btnY;
    float              m_btnW;
    float              m_btnH;

    // Hover / press state
    float              m_hoverProgress[3];
    bool               m_isHovered[3];
    bool               m_isPressed[3];

    // Stars (5-pointed, 10 vertices)
    sf::ConvexShape    m_stars[3];
    sf::CircleShape    m_starGlows[3];
    float              m_starAnimTimer;
    static constexpr float m_starPopDuration = 0.35f;

    // Result data
    int                m_score;
    int                m_steps;
    int                m_optimal;
    int                m_penalties;
    int                m_starsEarned;
    std::string        m_levelName;
    std::string        m_sortedArrayText;
    std::string        m_achievementBadge;
    bool               m_isWin;
    int                m_currentLevelId;
    int                m_nextLevelId;
    bool               m_isEndless;
    GameplayScreen*    m_gameplayScreen;
    GameplayScreen*    m_sourceGameplayScreen;

    // Navigation
    int                m_nextScreen;

    // Divider bar
    sf::RectangleShape m_divider;

    // Texts (heap-allocated to avoid sf::Text default-ctor issues)
    sf::Text*          m_levelNameText;
    sf::Text*          m_titleShadowText;
    sf::Text*          m_titleText;
    sf::Text*          m_subtitleText;
    sf::Text*          m_scoreText;
    sf::Text*          m_stepsText;
    sf::Text*          m_optimalText;
    sf::Text*          m_btnText[3];
};
