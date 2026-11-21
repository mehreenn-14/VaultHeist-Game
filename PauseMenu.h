#pragma once

/*
 * PauseMenu — modal overlay drawn on top of the active level screen.
 *
 * Integration:
 *   The level screen owns a PauseMenu instance.
 *   Call pause.onEnter()      when the game is paused (resets animation state).
 *   Forward every sf::Event   via pause.handleEvent(event, window).
 *   Call pause.draw(window)   AFTER drawing the level, so the overlay sits on top.
 *   Each frame, poll:
 *     pause.isCloseRequested()  — true once the player has made a choice.
 *     pause.getAction()         — which choice was made (Resume / Restart / QuitToMap).
 *   Then dismiss the menu and act accordingly.
 */

// Add to Screen.h ScreenID namespace: static const int PAUSE = 5;

#include "Screen.h"
#include "StartupScreen.h"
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

    // 3 buttons
    static const int   BTN_COUNT = 3;
    static const float m_btnW;   // 300
    static const float m_btnH;   // 52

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
