#pragma once

#include "Screen.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <iostream>
#include <cmath>
#include <cstring>
#include <fstream>
#include <string>

// Add to ScreenID (extend here; also add in Screen.h if needed):
//   static const int SANDBOX = 4;
//   static const int PAUSE   = 5;

static const int MAX_NODES     = 16;
static const int MAX_PARTICLES = 80;
static const int MAX_PATHS     = MAX_NODES * 2;
static const float MAP_HEIGHT  = 2400.0f;

struct MapNode {
    int   id;
    float x, y;
    int   act;
    bool  isUnlocked;
    bool  isCompleted;
    bool  isBoss;
    int   bestStars;
    int   connectsTo[2];   // 0-based indices into m_nodes[], -1 = none
};

class CampaignScreen : public Screen {
public:
    CampaignScreen();
    ~CampaignScreen() override;

    CampaignScreen(const CampaignScreen&) = delete;
    CampaignScreen& operator=(const CampaignScreen&) = delete;

    bool loadFont(const std::string& fontPath = "");
    bool loadBackground(const std::string& texturePath);

    void update(float dt) override;
    void draw(sf::RenderWindow& window) override;
    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;
    int  getNextScreen() const override;
    void resetNextScreen() override;
    void onEnter() override;

private:
    void initMap();
    void initParticles();
    void buildPaths();
    void buildBezierStrip(sf::VertexArray& va, sf::Vector2f p0, sf::Vector2f p2,
                          float ctrlOffset, float thickness, sf::Color color);
    void drawNodes(sf::RenderWindow& window);
    void drawThief(sf::RenderWindow& window, float x, float y);
    void drawPadlock(sf::RenderWindow& window, float cx, float cy);
    void drawStar(sf::RenderWindow& window, float cx, float cy, float R, bool filled);
    void drawParticles(sf::RenderWindow& window);
    void drawTooltip(sf::RenderWindow& window, int nodeIdx, sf::Vector2f screenPos);
    void drawBackButton(sf::RenderWindow& window);
    void destroyTexts();
    void updateLayout(float winW, float winH);

    // Window / state
    sf::Vector2f m_windowSize;
    float        m_animTime;
    bool         m_returnToMenu;
    int          m_selectedLevel;

    // Font / background
    sf::Font     m_font;
    bool         m_fontLoaded;
    sf::Texture  m_bgTexture;
    sf::Sprite*  m_bgSprite;
    bool         m_hasBgTexture;

    // Map data
    MapNode m_nodes[MAX_NODES];
    int     m_nodeCount;

    // Camera
    sf::View     m_mapView;
    bool         m_isDragging;
    sf::Vector2i m_dragStart;
    sf::Vector2f m_viewCenterAtDragStart;
    bool         m_dragMoved;

    // Particles (screen space)
    float m_partX[MAX_PARTICLES];
    float m_partY[MAX_PARTICLES];
    float m_partSpeedY[MAX_PARTICLES];
    float m_partSwaySpeed[MAX_PARTICLES];
    float m_partRadius[MAX_PARTICLES];
    float m_partAlpha[MAX_PARTICLES];

    // Hover / selection
    int m_hoveredNode;   // -1 = none
    int m_thiefNodeIdx;  // index of thief's node

    // Pre-built path VAs (world coords)
    sf::VertexArray m_pathVA[MAX_PATHS];
    sf::VertexArray m_pathGlowVA[MAX_PATHS];
    int             m_pathCount;

    // Reusable shapes
    sf::CircleShape    m_circleShape;
    sf::CircleShape    m_glowShape;
    sf::ConvexShape    m_convexShape;
    sf::RectangleShape m_rectShape;

    // World-space overlays
    sf::RectangleShape m_mapTint;

    // Screen-space overlays
    sf::RectangleShape m_solidBackground;
    sf::RectangleShape m_dimOverlay;

    // Back button (screen coords)
    float m_backBtnX, m_backBtnY, m_backBtnW, m_backBtnH;
    bool  m_backBtnHovered;

    // Texts
    sf::Text* m_titleText;
    sf::Text* m_subtitleText;
    sf::Text* m_instructionText;
    sf::Text* m_backBtnText;
    sf::Text* m_tooltipTitle;
    sf::Text* m_tooltipSub;
    sf::Text* m_tooltipClickText;
};
