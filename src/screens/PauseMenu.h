#pragma once


#include "screens/Screen.h"
#include "screens/StartupScreen.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <cmath>
#include <iostream>
#include <fstream>
#include <string>

namespace PauseAction {
    static const int None = 0;
    static const int Resume = 1;
    static const int Restart = 2;
    static const int QuitToMap = 3;
    static const int SaveGame = 4;
    static const int Settings = 5;
}

class PauseMenu : public Screen {
public:
    PauseMenu();
    ~PauseMenu() override;

    PauseMenu(const PauseMenu&) = delete;
    PauseMenu& operator=(const PauseMenu&) = delete;

    bool loadFont(const std::string& fontPath = "");

    void update(float dt) override;
    void draw(sf::RenderWindow& window) override;
    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;

    int  getNextScreen() const override;
    void resetNextScreen() override;
    void onEnter() override;

    bool isCloseRequested() const;
    int  getAction() const;

private:
    void updateLayout(float winW, float winH);
    void updateButtonVisuals(int i);
    void destroyTexts();
    void rebuildCard();

private:
    // Window / overlay
    sf::Vector2f       m_windowSize;
    sf::RectangleShape m_overlay;
    float              m_overlayAlpha;
    float              m_openTimer;
    bool               m_cardAnimDone;
    bool               m_closeRequested;
    int                m_action;

    // Font
    sf::Font m_font;
    bool     m_fontLoaded;

    // Card geometry
    float m_cardX, m_cardY;
    static const float m_cardW;   // 420
    static const float m_cardH;   // 360

    // Card vertex arrays
    sf::VertexArray m_cardGlowVA;
    sf::VertexArray m_cardBodyVA;
    sf::VertexArray m_cardOutlineVA;

    // Title glow circle
    sf::CircleShape m_titleGlow;

    // Divider
    sf::RectangleShape m_divider;

    // 5 buttons (Resume, Restart Level, Save Game, Settings, Quit to Map)
    static const int   BTN_COUNT = 5;
    static const float m_btnW;
    static const float m_btnH;

    float m_btnX;
    float m_btnY[BTN_COUNT];

    sf::VertexArray m_btnBodyVA[BTN_COUNT];
    sf::VertexArray m_btnOutlineVA[BTN_COUNT];
    sf::VertexArray m_btnGlowVA[BTN_COUNT];

    // Hover / press state
    float m_hoverProgress[BTN_COUNT];
    bool  m_isHovered[BTN_COUNT];
    bool  m_isPressed[BTN_COUNT];

    // Texts (heap-allocated to avoid default-constructing sf::Text without a font)
    sf::Text* m_titleText;
    sf::Text* m_hintText;
    sf::Text* m_btnText[BTN_COUNT];
};
