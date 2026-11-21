#pragma once
// FROZEN — do not modify layout. See instruction manual Part 1A.

#include "Screen.h"
#include "LevelManager.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <iostream>
#include <cmath>
#include <fstream>
#include <string>

class GameplayScreen;
class PlaceholderScreen;

// FROZEN — do not modify layout. See instruction manual Part 1A.
static const int MAX_NODES     = 24;
static const int MAX_PARTICLES = 80;
static const int MAX_PATHS     = MAX_NODES * 2;
static const float MAP_HEIGHT  = 2400.0f;

// FROZEN — do not modify layout. See instruction manual Part 1A.
struct MapNode {
    int   id;
    float x, y;
    int   act;
    int   levelId;         // matches LevelDefinition::levelId, or -1 if not implemented
    const char* label;     // from CAMPAIGN[]
    bool  implemented;     // false for Act 1, 2, 4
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

    void setGameplayScreen(GameplayScreen* gpScreen);
    void setNotImplementedScreen(PlaceholderScreen* niScreen);
    void recordLevelCompletion(int levelId, int stars, int score);
    int  getSelectedLevel() const;

private:
    static const int NUM_ACTS      = 4;
    static const int NODE_TEX_CNT  = 5;

    enum NodeTexKind {
        NTEX_DEFAULT     = 0,
        NTEX_COMPLETED   = 1,
        NTEX_BOSS        = 2,
        NTEX_ENDLESS     = 3,
        NTEX_PLACEHOLDER = 4
    };

    struct PathCurve {
        sf::Vector2f p0;
        sf::Vector2f p1;
        sf::Vector2f p2;
        int          fromNode;
        int          toNode;
        int          act;
        bool         isGold;
        bool         isAct3;
    };

    void initMap();
    void loadProgress();
    void initParticles();
    void initBackdrop();
    void buildRegions();
    void buildHeaderDecor(float winW);
    void rebuildBackButton();
    void buildPaths();
    void buildBezierStrip(sf::VertexArray& va, sf::Vector2f p0, sf::Vector2f p1, sf::Vector2f p2,
                          float thickness, sf::Color color);
    void buildDashedBezier(sf::VertexArray& va, sf::Vector2f p0, sf::Vector2f p1, sf::Vector2f p2,
                           float thickness, float dashLen, float gapLen, sf::Color color);
    void appendChevron(sf::VertexArray& va, sf::Vector2f pos, sf::Vector2f dir,
                       float size, sf::Color color);

    void drawRegions(sf::RenderWindow& window);
    void drawPaths(sf::RenderWindow& window);
    void drawNodes(sf::RenderWindow& window);
    void drawKeyIcon(sf::RenderWindow& window, float cx, float cy, float scale, sf::Color col);
    void drawSkullIcon(sf::RenderWindow& window, float cx, float cy, float scale);
    void drawInfinityIcon(sf::RenderWindow& window, float cx, float cy, float scale, sf::Color col);
    void drawQuestionIcon(sf::RenderWindow& window, float cx, float cy, float scale, sf::Color col);
    void drawThief(sf::RenderWindow& window, float x, float y);
    void drawStar(sf::RenderWindow& window, float cx, float cy, float R, bool filled);
    void drawParticles(sf::RenderWindow& window);
    void prepareTooltipCache(int nodeIdx);
    void drawTooltip(sf::RenderWindow& window, int nodeIdx, sf::Vector2f screenPos);
    void drawBackButton(sf::RenderWindow& window);
    std::string getNodeObjective(int levelId) const;
    std::string getNodeShortLabel(const MapNode& nd) const;
    void destroyTexts();
    void updateLayout(float winW, float winH);

    // Window / state
    sf::Vector2f m_windowSize;
    float        m_animTime;
    bool         m_returnToMenu;
    int          m_nextScreen;
    int          m_selectedLevel;

    // Screen pointers
    GameplayScreen*    m_gameplayScreen;
    PlaceholderScreen* m_notImplScreen;

    // Font / optional background texture
    sf::Font     m_font;
    bool         m_fontLoaded;
    sf::Texture  m_bgTexture;
    sf::Sprite*  m_bgSprite;
    bool         m_hasBgTexture;

    // Cached vault-schematic backdrop, vignette & radial-gradient node disc textures
    sf::VertexArray m_bgGradVA;
    sf::Texture     m_blueprintTexture;
    sf::Sprite      m_blueprintSprite;
    sf::Texture     m_vignetteTexture;
    sf::Sprite      m_vignetteSprite;
    sf::Texture     m_nodeGradTex[NODE_TEX_CNT];
    sf::Sprite      m_nodeGradSprite;

    // Map data (FROZEN)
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
    int          m_hoveredNode;     // -1 = none
    int          m_selectedNodeIdx; // last-clicked node index (-1 = none)
    int          m_thiefNodeIdx;    // index of thief's node
    sf::Vector2f m_mouseScreenPos;
    float        m_nodeHoverScale[MAX_NODES];

    // Pre-built glass region panels (world coords, 1 per Act)
    sf::VertexArray    m_regionBodyVA[NUM_ACTS];
    sf::VertexArray    m_regionGlowVA[NUM_ACTS];
    sf::VertexArray    m_regionBorderVA[NUM_ACTS];
    sf::RectangleShape m_regionTopHighlight[NUM_ACTS];
    sf::Text*          m_regionActLabelText[NUM_ACTS]; // "A C T  1" in Text muted
    sf::Text*          m_regionNameText[NUM_ACTS];     // Act name in Text primary

    // Pre-built path VAs (world coords)
    PathCurve       m_pathCurves[MAX_PATHS];
    sf::VertexArray m_pathVA[MAX_PATHS];
    sf::VertexArray m_pathGlowVA[MAX_PATHS];
    sf::VertexArray m_act3ChevronsVA;
    int             m_pathCount;

    // Reusable shapes (cached once, zero per-frame allocations)
    sf::CircleShape    m_circleShape;
    sf::CircleShape    m_glowShape;
    sf::ConvexShape    m_convexShape;
    sf::ConvexShape    m_tokenHexShape;
    sf::RectangleShape m_rectShape;
    sf::RectangleShape m_mapTint;

    // Screen-space header & divider decor
    sf::VertexArray m_headerBgVA;
    sf::VertexArray m_dividerVA;
    sf::ConvexShape m_dividerDiamond;

    // Back button (screen coords, cached rounded pill VAs)
    float           m_backBtnX, m_backBtnY, m_backBtnW, m_backBtnH;
    bool            m_backBtnHovered;
    sf::VertexArray m_backBtnGlowVA;
    sf::VertexArray m_backBtnBodyVA;
    sf::VertexArray m_backBtnOutlineVA;

    // Cached tooltip geometry (rebuilt only when hovered node changes)
    int             m_cachedTooltipNode;
    float           m_cachedTooltipW;
    float           m_cachedTooltipH;
    sf::VertexArray m_tooltipShadowVA;
    sf::VertexArray m_tooltipBodyVA;
    sf::VertexArray m_tooltipOutlineVA;

    // Texts (allocated once in loadFont)
    sf::Text* m_titleShadowText;
    sf::Text* m_titleText;
    sf::Text* m_subtitleText;
    sf::Text* m_instructionText;
    sf::Text* m_backBtnText;
    sf::Text* m_tooltipTitle;
    sf::Text* m_tooltipSub;
    sf::Text* m_tooltipObjective;
    sf::Text* m_tooltipClickText;
    sf::Text* m_nodeIconText;
    sf::Text* m_nodeLabelText;
    sf::Text* m_trailBadgeText;
};
