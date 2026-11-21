#pragma once

#include "Screen.h"
#include "Renderer.h"
#include "ScoreSystem.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <string>

// ---------------------------------------------------------------------------
// PlaceholderScreen - simple "Coming soon" screen for menu entries that do
// not have a real screen yet. Back button and Esc return to the main menu.
// ---------------------------------------------------------------------------

class PlaceholderScreen : public Screen {
public:
    PlaceholderScreen(const std::string& title);
    ~PlaceholderScreen() override;

    PlaceholderScreen(const PlaceholderScreen&) = delete;
    PlaceholderScreen& operator=(const PlaceholderScreen&) = delete;

    bool loadFont(const std::string& fontPath = "");

    void update(float dt) override;
    void draw(sf::RenderWindow& window) override;
    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;

    int  getNextScreen() const override;
    void resetNextScreen() override;
    void onEnter() override;

    void setNotImplemented(int actId, const std::string& label);

private:
    void updateLayout(float windowWidth, float windowHeight);
    void rebuildButton();
    void goBack();
    void destroyTexts();
    bool isSettingsMode() const;
    bool isLeaderboardMode() const;
    void drawSettingsContent(sf::RenderWindow& window);
    void drawLeaderboardContent(sf::RenderWindow& window);
    void initEmbers();
    void getLeaderboardViewport(float& clipX, float& clipY, float& clipW, float& clipH) const;
    float getLeaderboardMaxScroll() const;
    bool loadBackground(const std::string& texturePath);
    void updateBackgroundCover();

private:
    static const int EMBER_COUNT = 26;
    struct Ember {
        float x, y;
        float vy, vx;
        float radius;
        float phase;
        bool  gold;
    };

    std::string m_title;
    sf::Vector2f m_windowSize;
    sf::Vector2f m_mousePos;

    sf::RectangleShape m_solidBackground;
    sf::Texture m_bgTexture;
    sf::Sprite* m_bgSprite;
    bool m_hasBgTexture;
    sf::Font m_font;
    bool m_fontLoaded;

    float m_panelX, m_panelY, m_panelW, m_panelH, m_panelR;
    sf::VertexArray m_panelBodyVA;
    sf::VertexArray m_panelOutlineVA;

    float m_btnX, m_btnY, m_btnW, m_btnH;
    sf::VertexArray m_btnBodyVA;
    sf::VertexArray m_btnOutlineVA;
    bool m_btnHovered;
    bool m_btnPressed;

    int m_nextScreen;

    sf::Text* m_titleText;
    sf::Text* m_comingText;
    sf::Text* m_bodyText;
    sf::Text* m_btnText;

    bool        m_notImplementedMode;
    int         m_pendingActId;
    std::string m_pendingLabel;
    Renderer    m_renderer;

    // Leaderboard showcase state (top 10 + smooth scrolling animation)
    LeaderboardEntry m_lbEntries[MAX_LEADERBOARD_ENTRIES];
    int              m_lbCount;
    float            m_lbAnimTime;
    float            m_lbScrollY;
    float            m_lbTargetScrollY;
    float            m_lbAutoPhase;
    float            m_lbManualCooldown;
    bool             m_lbDraggingBar;
    Ember            m_embers[EMBER_COUNT];
};
