#pragma once

#include "Screen.h"
#include "StartupScreen.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <iostream>
#include <fstream>

class FailureScreen : public Screen {
public:
    FailureScreen();
    ~FailureScreen() override;

    FailureScreen(const FailureScreen&) = delete;
    FailureScreen& operator=(const FailureScreen&) = delete;

    bool loadFont(const std::string& fontPath = "");
    bool loadBackground(const std::string& texturePath);

    void update(float dt) override;
    void draw(sf::RenderWindow& window) override;
    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;

    int getNextScreen() const override;
    void resetNextScreen() override;
    void onEnter() override;

private:
    void updateLayout(float windowWidth, float windowHeight);
    void updateButtonVisuals(int i);
    void destroyTexts();

private:
    sf::Vector2f m_windowSize;

    sf::RectangleShape m_solidBackground;
    sf::RectangleShape m_redTintRect;
    sf::RectangleShape m_vignetteRect;

    sf::Texture m_bgTexture;
    sf::Sprite* m_bgSprite;
    bool m_hasBgTexture;

    sf::Font m_font;
    bool m_fontLoaded;

    // Card geometry
    float m_cardX, m_cardY;
    float m_cardW, m_cardH;

    sf::VertexArray m_cardGlowVA;
    sf::VertexArray m_cardBodyVA;
    sf::VertexArray m_cardOutlineVA;

    // Red divider
    sf::RectangleShape m_divider;

    // Button VAs (2 buttons: 0=Retry, 1=Main Menu)
    sf::VertexArray m_btnBodyVA[2];
    sf::VertexArray m_btnOutlineVA[2];
    sf::VertexArray m_btnGlowVA[2];

    // Button geometry
    float m_btnX[2];
    float m_btnY;
    float m_btnW;
    float m_btnH;

    // Hover / press state
    float m_hoverProgress[2];
    bool  m_isHovered[2];
    bool  m_isPressed[2];

    float m_animTime;
    int   m_nextScreen;

    // Text pointers
    sf::Text* m_titleShadowText;
    sf::Text* m_titleText;
    sf::Text* m_subtitleText;
    sf::Text* m_bodyText1;
    sf::Text* m_bodyText2;
    sf::Text* m_btnText[2];
};
