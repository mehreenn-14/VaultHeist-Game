#pragma once

#include "Screen.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <string>

// ---------------------------------------------------------------------------
// MainMenuScreen - shown right after the startup screen.
//
// Buttons (in order): Campaign Map, Sandbox, Settings, Quit, Endless,
// Leaderboard. Mouse hover / click and Up / Down + Enter are supported.
// Background: result_screen.jpg (cover-scaled).
// ---------------------------------------------------------------------------

class MainMenuScreen : public Screen {
public:
    static const int BUTTON_COUNT = 6;

    MainMenuScreen();
    ~MainMenuScreen() override;

    MainMenuScreen(const MainMenuScreen&) = delete;
    MainMenuScreen& operator=(const MainMenuScreen&) = delete;

    bool loadFont(const std::string& fontPath = "");
    bool loadBackground(const std::string& texturePath);

    void update(float dt) override;
    void draw(sf::RenderWindow& window) override;
    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;

    int  getNextScreen() const override;
    void resetNextScreen() override;
    void onEnter() override;

private:
    void updateLayout(float windowWidth, float windowHeight);
    void updateBackgroundCover();
    void rebuildButton(int index);
    int  hitTest(float px, float py) const;
    void activate(int index);
    void destroyTexts();

private:
    sf::Vector2f m_windowSize;
    float m_animTime;

    sf::RectangleShape m_solidBackground;
    sf::Texture m_bgTexture;
    sf::Sprite* m_bgSprite;
    bool m_hasBgTexture;

    sf::Font m_font;
    bool m_fontLoaded;

    float m_panelX, m_panelY, m_panelW, m_panelH, m_panelR;
    sf::VertexArray m_panelBodyVA;
    sf::VertexArray m_panelOutlineVA;

    float m_btnX[BUTTON_COUNT];
    float m_btnY[BUTTON_COUNT];
    float m_btnW, m_btnH;
    float m_hoverProgress[BUTTON_COUNT];
    sf::VertexArray m_btnBodyVA[BUTTON_COUNT];
    sf::VertexArray m_btnOutlineVA[BUTTON_COUNT];
    sf::VertexArray m_btnGlowVA[BUTTON_COUNT];

    int m_selected;
    int m_pressedIndex;
    int m_nextScreen;

    // Gold caret next to the focused button (non-colour focus signal).
    sf::ConvexShape m_caret;

    sf::Text* m_titleText;
    sf::Text* m_subtitleText;
    sf::Text* m_taglineText;
    sf::Text* m_footerText;
    sf::Text* m_btnText[BUTTON_COUNT];
};
