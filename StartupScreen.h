#pragma once

#include "Screen.h"
#include <SFML/Graphics.hpp>
#include <string>

namespace UIProcedural {
    void buildRoundedRectangle(sf::VertexArray& va, float x, float y, float width, float height, float radius, sf::Color colorLeft, sf::Color colorRight, int pointsPerCorner = 12);
    void buildRoundedRectangleOutline(sf::VertexArray& va, float x, float y, float width, float height, float radius, float thickness, sf::Color colorLeft, sf::Color colorRight, int pointsPerCorner = 12);
    bool isPointInPill(float px, float py, float x, float y, float w, float h, float r);
    sf::Color lerpColor(const sf::Color& c1, const sf::Color& c2, float t);
}

class StartupScreen : public Screen {
public:
    StartupScreen();
    ~StartupScreen() override;

    // Owns raw pointers: copying would cause double deletes.
    StartupScreen(const StartupScreen&) = delete;
    StartupScreen& operator=(const StartupScreen&) = delete;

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
    void updateButtonVisuals();
    void setMousePosition(const sf::Vector2f& mousePos);
    void destroyTexts();

private:
    sf::Vector2f m_windowSize;
    sf::RectangleShape m_solidBackground;
    sf::Texture m_bgTexture;
    sf::Sprite* m_bgSprite;
    bool m_hasBgTexture;

    float m_cardX, m_cardY, m_cardWidth, m_cardHeight, m_cardRadius;
    sf::VertexArray m_cardGlowVA, m_cardBodyVA, m_cardSheenVA, m_cardOutlineVA;

    float m_btnX, m_btnY, m_btnWidth, m_btnHeight, m_btnRadius;
    sf::VertexArray m_btnGlowVA, m_btnBodyVA, m_btnOutlineVA;

    sf::Font m_font;
    bool m_fontLoaded;
    sf::Text* m_badgeText;
    sf::Text* m_titleShadowText;
    sf::Text* m_titleText;
    sf::Text* m_subtitleText;
    sf::Text* m_descText1;
    sf::Text* m_descText2;
    sf::Text* m_startButtonText;
    sf::Text* m_footerText;

    bool m_isHovered, m_isPressed, m_transitionTriggered;
    float m_hoverProgress, m_animTime;

    // Horizontal gradient tint overlay (replaces flat m_tintRect)
    sf::VertexArray m_tintVA;

    // Reused every frame instead of being rebuilt inside draw()
    sf::RectangleShape m_divider;
};
