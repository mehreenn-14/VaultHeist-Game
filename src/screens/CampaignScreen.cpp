#include "screens/CampaignScreen.h"
#include "screens/GameplayScreen.h"
#include "screens/PlaceholderScreen.h"
#include "screens/StartupScreen.h"
#include "engine/Renderer.h"
#include "engine/SaveManager.h"
#include "engine/GameFonts.h"
#include "engine/GameSettings.h"
#include <iostream>
#include <fstream>
#include <cmath>
#include <string>

using namespace std;

namespace {
    inline float numMin(float a, float b) { return (a < b) ? a : b; }
    inline float numMax(float a, float b) { return (a > b) ? a : b; }
    inline float numAbs(float a)          { return (a < 0.0f) ? -a : a; }
    inline float numClampF(float v, float lo, float hi) {
        if (v < lo) return lo;
        if (v > hi) return hi;
        return v;
    }
    inline bool fileExists(const std::string& path) {
        std::ifstream f(path.c_str());
        return f.good();
    }
    static unsigned int s_lcg = 1234567u;
    inline unsigned int lcgNext()                { s_lcg = s_lcg * 1664525u + 1013904223u; return s_lcg; }
    inline float        lcgF(float lo, float hi) { return lo + (lcgNext() % 10000) / 10000.0f * (hi - lo); }

    const float PI = 3.14159265358979323846f;

    // Rest-of-game theme colours (matches StartupScreen, MainMenuScreen, GameplayScreen & Renderer)
    const sf::Color COL_INDIGO_BASE   (10,  13,  28);
    const sf::Color COL_NEON_PINK     (250, 156, 223);
    const sf::Color COL_MAGENTA_L     (140, 66,  157);
    const sf::Color COL_MAGENTA_R     (211, 100, 197);
    const sf::Color COL_LANTERN_GOLD  (245, 200, 90);
    const sf::Color COL_AVL_EMERALD   (75,  225, 135);
    const sf::Color COL_AVL_CRIMSON   (245, 85,  105);
    const sf::Color COL_CRYSTAL_BLUE  (140, 185, 250);
    const sf::Color COL_TEXT_LIGHT    (242, 240, 252);
    const sf::Color COL_TEXT_LAVENDER (188, 196, 232);

    inline sf::Vector2f evalQuadBezier(sf::Vector2f p0, sf::Vector2f p1, sf::Vector2f p2, float t) {
        float u = 1.0f - t;
        return sf::Vector2f(
            u * u * p0.x + 2.0f * u * t * p1.x + t * t * p2.x,
            u * u * p0.y + 2.0f * u * t * p1.y + t * t * p2.y
        );
    }

    inline sf::Vector2f evalQuadBezierTangent(sf::Vector2f p0, sf::Vector2f p1, sf::Vector2f p2, float t) {
        float u = 1.0f - t;
        return sf::Vector2f(
            2.0f * u * (p1.x - p0.x) + 2.0f * t * (p2.x - p1.x),
            2.0f * u * (p1.y - p0.y) + 2.0f * t * (p2.y - p1.y)
        );
    }

    inline sf::Color actAccentColor(int act) {
        switch (act) {
            case ACT_1: return COL_CRYSTAL_BLUE;  // Crystal indigo-blue
            case ACT_2: return COL_LANTERN_GOLD;  // Lantern gold
            case ACT_3: return COL_AVL_EMERALD;   // Playable AVL emerald
            case ACT_4: return COL_NEON_PINK;     // Living Vault arcane pink-crimson
            default:    return COL_NEON_PINK;
        }
    }
}

CampaignScreen::CampaignScreen()
    : m_windowSize(static_cast<float>(GameFonts::UI_WINDOW_WIDTH), static_cast<float>(GameFonts::UI_WINDOW_HEIGHT))
    , m_animTime(0.0f)
    , m_returnToMenu(false)
    , m_nextScreen(ScreenID::NONE)
    , m_selectedLevel(-1)
    , m_gameplayScreen(nullptr)
    , m_notImplScreen(nullptr)
    , m_fontLoaded(false)
    , m_bgSprite(nullptr)
    , m_hasBgTexture(false)
    , m_nodeCount(0)
    , m_isDragging(false)
    , m_dragStart(0, 0)
    , m_viewCenterAtDragStart(0.0f, 0.0f)
    , m_dragMoved(false)
    , m_hoveredNode(-1)
    , m_selectedNodeIdx(-1)
    , m_thiefNodeIdx(9)
    , m_mouseScreenPos(0.0f, 0.0f)
    , m_pathCount(0)
    , m_backBtnX(0.0f), m_backBtnY(0.0f), m_backBtnW(165.0f), m_backBtnH(44.0f)
    , m_backBtnHovered(false)
    , m_cachedTooltipNode(-2)
    , m_cachedTooltipW(320.0f)
    , m_cachedTooltipH(130.0f)
    , m_titleShadowText(nullptr)
    , m_titleText(nullptr), m_subtitleText(nullptr), m_instructionText(nullptr)
    , m_backBtnText(nullptr)
    , m_tooltipTitle(nullptr), m_tooltipSub(nullptr), m_tooltipObjective(nullptr), m_tooltipClickText(nullptr)
    , m_nodeIconText(nullptr), m_nodeLabelText(nullptr), m_trailBadgeText(nullptr)
{
    for (int i = 0; i < MAX_NODES; ++i) {
        m_nodeHoverScale[i] = 1.0f;
    }
    for (int i = 0; i < NUM_ACTS; ++i) {
        m_regionActLabelText[i] = nullptr;
        m_regionNameText[i]     = nullptr;
    }

    m_circleShape.setPointCount(40);
    m_glowShape.setPointCount(40);
    m_dividerDiamond.setPointCount(4);

    // Pre-build unit regular hexagon for vault-token outer ring (cached once)
    m_tokenHexShape.setPointCount(6);
    for (int k = 0; k < 6; ++k) {
        float ang = -PI * 0.5f + static_cast<float>(k) * (PI / 3.0f);
        m_tokenHexShape.setPoint(k, sf::Vector2f(std::cos(ang), std::sin(ang)));
    }

    // Light indigo scrim over campaignmap_bg.jpeg so the art shines through while nodes pop
    m_mapTint.setFillColor(sf::Color(10, 13, 28, 70));
    m_mapTint.setSize(sf::Vector2f(1280.0f, MAP_HEIGHT));
    m_mapTint.setPosition(0.0f, 0.0f);

    initBackdrop();
    initMap();
    loadProgress();
    initParticles();
    loadFont("");
    loadBackground("campaignmap.jpg");
    buildRegions();
    updateLayout(m_windowSize.x, m_windowSize.y);
    buildPaths();
}

CampaignScreen::~CampaignScreen() {
    destroyTexts();
    delete m_bgSprite;
}

void CampaignScreen::setGameplayScreen(GameplayScreen* gpScreen) {
    m_gameplayScreen = gpScreen;
    m_cachedTooltipNode = -2;
}

void CampaignScreen::setNotImplementedScreen(PlaceholderScreen* niScreen) {
    m_notImplScreen = niScreen;
}

int CampaignScreen::getSelectedLevel() const {
    return m_selectedLevel;
}

void CampaignScreen::destroyTexts() {
    delete m_titleShadowText;  m_titleShadowText  = nullptr;
    delete m_titleText;        m_titleText        = nullptr;
    delete m_subtitleText;     m_subtitleText     = nullptr;
    delete m_instructionText;  m_instructionText  = nullptr;
    delete m_backBtnText;      m_backBtnText      = nullptr;
    delete m_tooltipTitle;     m_tooltipTitle     = nullptr;
    delete m_tooltipSub;       m_tooltipSub       = nullptr;
    delete m_tooltipObjective; m_tooltipObjective = nullptr;
    delete m_tooltipClickText; m_tooltipClickText = nullptr;
    delete m_nodeIconText;     m_nodeIconText     = nullptr;
    delete m_nodeLabelText;    m_nodeLabelText    = nullptr;
    delete m_trailBadgeText;   m_trailBadgeText   = nullptr;
    for (int i = 0; i < NUM_ACTS; ++i) {
        delete m_regionActLabelText[i]; m_regionActLabelText[i] = nullptr;
        delete m_regionNameText[i];     m_regionNameText[i]     = nullptr;
    }
}

// ---------------------------------------------------------------------------
// initBackdrop — soft radial vignette & radial-gradient node discs
//                (cached once, zero per-frame allocations)
// ---------------------------------------------------------------------------
void CampaignScreen::initBackdrop() {
    VaultBackdrop::buildVignetteTexture(m_vignetteTexture);
    m_vignetteSprite.setTexture(m_vignetteTexture);
    m_vignetteSprite.setColor(sf::Color(255, 255, 255, 175));

    // Pre-bake 5 radial-gradient node discs harmonized with the game's dark indigo/orchid/gold/AVL theme
    // Default / Act 3 playable: emerald AVL vault fill
    VaultBackdrop::buildNodeGradientTexture(
        m_nodeGradTex[NTEX_DEFAULT],     sf::Color(58, 145, 108), sf::Color(16, 44, 38));
    // Completed Act 3: warm lantern gold
    VaultBackdrop::buildNodeGradientTexture(
        m_nodeGradTex[NTEX_COMPLETED],   sf::Color(145, 112, 34), sf::Color(52, 38, 16));
    // Boss (3.5): crimson-orchid danger
    VaultBackdrop::buildNodeGradientTexture(
        m_nodeGradTex[NTEX_BOSS],        sf::Color(152, 42, 76),  sf::Color(56, 16, 36));
    // Endless (99): arcane orchid-violet
    VaultBackdrop::buildNodeGradientTexture(
        m_nodeGradTex[NTEX_ENDLESS],     sf::Color(138, 68, 168), sf::Color(46, 22, 76));
    // Act 1/2/4 placeholders: deep mystic indigo-plum
    VaultBackdrop::buildNodeGradientTexture(
        m_nodeGradTex[NTEX_PLACEHOLDER], sf::Color(68, 56, 118),  sf::Color(26, 24, 56));

    m_nodeGradSprite.setTexture(m_nodeGradTex[NTEX_DEFAULT], true);
    m_nodeGradSprite.setOrigin(64.0f, 64.0f);
}

// ---------------------------------------------------------------------------
// FROZEN — do not modify layout. See instruction manual Part 1A.
// initMap — 15 original hardcoded nodes + Endless (Act 3) + Act 4
// All nodes are forced unlocked (no padlocks, no greyed-out nodes).
// ---------------------------------------------------------------------------
void CampaignScreen::initMap() {
    // Act 1 — The Blueprint Wing (5 levels: 1.1 through 1.5)
    m_nodes[0]  = {1,  640, 2200, ACT_1, CAMPAIGN[0].levelId, CAMPAIGN[0].label, true, true, false, false, 0, {1,  2}};
    m_nodes[1]  = {2,  370, 1990, ACT_1, CAMPAIGN[1].levelId, CAMPAIGN[1].label, true, true, false, false, 0, {3, -1}};
    m_nodes[2]  = {3,  830, 1950, ACT_1, CAMPAIGN[2].levelId, CAMPAIGN[2].label, true, true, false, false, 0, {3, -1}};
    m_nodes[3]  = {4,  575, 1780, ACT_1, CAMPAIGN[3].levelId, CAMPAIGN[3].label, true, true, false, false, 0, {4, -1}};
    m_nodes[4]  = {5,  640, 1610, ACT_1, CAMPAIGN[4].levelId, CAMPAIGN[4].label, true, true, false, false, 0, {5,  6}};

    // Act 2 — The Sorted Wing / BST (5 levels: 2.1 through 2.5 Boss)
    m_nodes[5]  = {6,  340, 1420, ACT_2, CAMPAIGN[5].levelId, CAMPAIGN[5].label, true, true, false, false, 0, {7, -1}};
    m_nodes[6]  = {7,  760, 1395, ACT_2, CAMPAIGN[6].levelId, CAMPAIGN[6].label, true, true, false, false, 0, {8, -1}};
    m_nodes[7]  = {8,  420, 1235, ACT_2, CAMPAIGN[7].levelId, CAMPAIGN[7].label, true, true, false, false, 0, {9, -1}};
    m_nodes[8]  = {9,  790, 1200, ACT_2, CAMPAIGN[8].levelId, CAMPAIGN[8].label, true, true, false, false, 0, {9, -1}};
    m_nodes[9]  = {17, 640, 1040, ACT_2, CAMPAIGN[9].levelId, CAMPAIGN[9].label, true, true, false, true,  0, {10, 11}};

    // Act 3 — 7 levels in exact order: 3.1, 3.2, 3.3, 3.4, 3.4B, 3.5, ENDLESS (unchanged coords)
    m_nodes[10] = {10, 355,  855, ACT_3, CAMPAIGN[10].levelId, CAMPAIGN[10].label, true, true, false, false, 0, {12, -1}};
    m_nodes[11] = {11, 760,  815, ACT_3, CAMPAIGN[11].levelId, CAMPAIGN[11].label, true, true, false, false, 0, {12, -1}};
    m_nodes[12] = {12, 540,  660, ACT_3, CAMPAIGN[12].levelId, CAMPAIGN[12].label, true, true, false, false, 0, {13, 14}};
    m_nodes[13] = {13, 335,  495, ACT_3, CAMPAIGN[13].levelId, CAMPAIGN[13].label, true, true, false, false, 0, {15, -1}};
    m_nodes[14] = {14, 760,  475, ACT_3, CAMPAIGN[14].levelId, CAMPAIGN[14].label, true, true, false, false, 0, {15, -1}};
    m_nodes[15] = {15, 640,  285, ACT_3, CAMPAIGN[15].levelId, CAMPAIGN[15].label, true, true, false, true,  0, {16, -1}};
    m_nodes[16] = {99, 390,  185, ACT_3, CAMPAIGN[16].levelId, CAMPAIGN[16].label, true, true, false, false, 0, {17, -1}};

    // Act 4 — The Heap Fortress (5 levels: 4.1 through 4.5 Boss, unchanged coords)
    m_nodes[17] = {20,  910,  815, ACT_4, CAMPAIGN[17].levelId, CAMPAIGN[17].label, true, true, false, false, 0, {18, -1}};
    m_nodes[18] = {21, 1085,  665, ACT_4, CAMPAIGN[18].levelId, CAMPAIGN[18].label, true, true, false, false, 0, {19, -1}};
    m_nodes[19] = {22,  910,  515, ACT_4, CAMPAIGN[19].levelId, CAMPAIGN[19].label, true, true, false, false, 0, {20, -1}};
    m_nodes[20] = {23, 1085,  365, ACT_4, CAMPAIGN[20].levelId, CAMPAIGN[20].label, true, true, false, false, 0, {21, -1}};
    m_nodes[21] = {24, 1000,  210, ACT_4, CAMPAIGN[21].levelId, CAMPAIGN[21].label, true, true, false, true,  0, {-1, -1}};

    m_nodeCount = 22;

    // Place thief on the first uncompleted node (1.1 initially)
    m_thiefNodeIdx = 0;
}

void CampaignScreen::reloadSaveProgress() {
    loadProgress();
    m_cachedTooltipNode = -2;
    buildPaths();
}

void CampaignScreen::loadProgress() {
    bool unlockAll = GameSettings::get().unlockAllLevels;
    for (int i = 0; i < m_nodeCount; ++i) {
        m_nodes[i].bestStars   = 0;
        m_nodes[i].isCompleted = false;
        m_nodes[i].isUnlocked  = (i == 0) || unlockAll;
    }

    SaveManager sm;
    GameSaveData data;
    AVLTree dummy;
    MaxHeap dummyHeap;
    if (sm.loadGame("vault_save.txt", data, dummy, dummyHeap)) {
        for (int i = 0; i < m_nodeCount; ++i) {
            if (m_nodes[i].implemented) {
                int slot = (m_nodes[i].levelId == 99) ? 16 : m_nodes[i].levelId;
                if (slot >= 0 && slot < MAX_CAMPAIGN_LEVELS && data.stars[slot] > 0) {
                    m_nodes[i].bestStars = data.stars[slot];
                    m_nodes[i].isCompleted = true;
                    m_nodes[i].isUnlocked = true;
                }
            }
            if (i < data.unlockedLevels) {
                m_nodes[i].isUnlocked = true;
            }
        }
    }

    // Graph-based progressive unlocking: any completed node unlocks its outgoing connections
    for (int i = 0; i < m_nodeCount; ++i) {
        if (m_nodes[i].isCompleted) {
            for (int c = 0; c < 2; ++c) {
                int nextIdx = m_nodes[i].connectsTo[c];
                if (nextIdx >= 0 && nextIdx < m_nodeCount) {
                    m_nodes[nextIdx].isUnlocked = true;
                }
            }
            // Completing 3.5 Boss (node 15) unlocks both Endless (16) AND 4.1 (17)
            if (i == 15 && 17 < m_nodeCount) {
                m_nodes[17].isUnlocked = true;
            }
        }
    }

    // Thief sits on first uncompleted campaign node (excluding Endless=99), or final Boss if all cleared
    m_thiefNodeIdx = (m_nodeCount > 0) ? (m_nodeCount - 1) : 0;
    for (int i = 0; i < m_nodeCount; ++i) {
        if (m_nodes[i].implemented && m_nodes[i].levelId != 99 && !m_nodes[i].isCompleted) {
            m_thiefNodeIdx = i;
            break;
        }
    }
}

void CampaignScreen::recordLevelCompletion(int levelId, int stars, int score) {
    SaveManager sm;
    GameSaveData data;
    AVLTree dummy;
    MaxHeap dummyHeap;
    sm.loadGame("vault_save.txt", data, dummy, dummyHeap);

    int slot = (levelId == 99) ? 16 : levelId;
    if (slot >= 0 && slot < MAX_CAMPAIGN_LEVELS) {
        if (stars > data.stars[slot]) data.stars[slot] = stars;
        if (score > data.bestScores[slot]) data.bestScores[slot] = score;
    }
    if (levelId == 99 && score > data.endlessBestScore) {
        data.endlessBestScore = score;
    }

    for (int i = 0; i < m_nodeCount; ++i) {
        if (m_nodes[i].implemented && m_nodes[i].levelId == levelId) {
            m_nodes[i].isCompleted = true;
            m_nodes[i].isUnlocked = true;
            if (stars > m_nodes[i].bestStars) {
                m_nodes[i].bestStars = stars;
            }
            for (int c = 0; c < 2; ++c) {
                int nextIdx = m_nodes[i].connectsTo[c];
                if (nextIdx >= 0 && nextIdx < m_nodeCount) {
                    m_nodes[nextIdx].isUnlocked = true;
                }
            }
            if (i == 15 && 17 < m_nodeCount) {
                m_nodes[17].isUnlocked = true;
            }
        }
    }

    int highestUnlocked = 1;
    for (int i = 0; i < m_nodeCount; ++i) {
        if (m_nodes[i].isUnlocked && (i + 1) > highestUnlocked) {
            highestUnlocked = i + 1;
        }
    }
    if (highestUnlocked > data.unlockedLevels) {
        data.unlockedLevels = highestUnlocked;
    }

    sm.saveGame("vault_save.txt", data, dummy, dummyHeap);

    m_thiefNodeIdx = (m_nodeCount > 0) ? (m_nodeCount - 1) : 0;
    for (int i = 0; i < m_nodeCount; ++i) {
        if (m_nodes[i].implemented && m_nodes[i].levelId != 99 && !m_nodes[i].isCompleted) {
            m_thiefNodeIdx = i;
            break;
        }
    }
    m_cachedTooltipNode = -2;
    buildPaths();
}

// ---------------------------------------------------------------------------
// initParticles
// ---------------------------------------------------------------------------
void CampaignScreen::initParticles() {
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        m_partX[i]         = lcgF(0.0f, m_windowSize.x);
        m_partY[i]         = lcgF(0.0f, m_windowSize.y);
        m_partSpeedY[i]    = lcgF(-18.0f, -6.0f);
        m_partSwaySpeed[i] = lcgF(0.25f, 0.90f);
        m_partRadius[i]    = lcgF(1.0f, 2.8f);
        m_partAlpha[i]     = lcgF(24.0f, 80.0f);
    }
}

// ---------------------------------------------------------------------------
// Font / Background loading (uses campaignmap_bg.jpeg)
// ---------------------------------------------------------------------------
bool CampaignScreen::loadFont(const std::string& fontPath) {
    if (!fontPath.empty() && fileExists(fontPath) && m_font.loadFromFile(fontPath))
        m_fontLoaded = true;

    if (!m_fontLoaded) {
        const char* fallbacks[] = {
            "assets/Fonts/SuperShiny-0v0rG.ttf", "SuperShiny-0v0rG.ttf",
            "../assets/Fonts/SuperShiny-0v0rG.ttf", "../../assets/Fonts/SuperShiny-0v0rG.ttf",
            "assets/font.ttf", "arial.ttf",
            "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf"
        };
        for (const char* p : fallbacks) {
            if (fileExists(p) && m_font.loadFromFile(p)) { m_fontLoaded = true; break; }
        }
    }

    if (!m_fontLoaded) {
        cerr << "[CampaignScreen] Warning: no font could be loaded." << endl;
        return false;
    }

    destroyTexts();

    const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
    const sf::Font& body = (bodyFont != nullptr) ? *bodyFont : m_font;
    const sf::Font* smallFontPtr = GameFonts::gartuxGridFont();
    const sf::Font& smallFont = (smallFontPtr != nullptr) ? *smallFontPtr : body;

    // Signature VAULT HEIST title in neon pink (matches StartupScreen & MainMenuScreen)
    m_titleShadowText = new sf::Text("VAULT HEIST", m_font, GameFonts::scaleFont(32));
    m_titleShadowText->setStyle(sf::Text::Bold);
    m_titleShadowText->setFillColor(sf::Color(115, 42, 130, 175));

    m_titleText = new sf::Text("VAULT HEIST", m_font, GameFonts::scaleFont(32));
    m_titleText->setStyle(sf::Text::Bold);
    m_titleText->setFillColor(COL_NEON_PINK);
    m_titleText->setOutlineThickness(1.4f);
    m_titleText->setOutlineColor(sf::Color(70, 22, 82, 220));

    // Subtitle in warm lantern gold (matches MainMenuScreen subtitle)
    m_subtitleText = new sf::Text("CAMPAIGN MAP", body, GameFonts::scaleFont(13));
    m_subtitleText->setStyle(sf::Text::Bold);
    m_subtitleText->setFillColor(COL_LANTERN_GOLD);
    m_subtitleText->setLetterSpacing(2.2f);

    m_instructionText = new sf::Text("Scroll/drag to explore. Click unlocked node to infiltrate. [U] Toggle Unlock All. ESC to return.", smallFont, GameFonts::scaleFont(13));
    m_instructionText->setFillColor(sf::Color(200, 210, 240, 200));

    m_backBtnText = new sf::Text("< MAIN MENU", smallFont, GameFonts::scaleFont(13));
    m_backBtnText->setStyle(sf::Text::Bold);
    m_backBtnText->setFillColor(sf::Color::White);

    m_tooltipTitle = new sf::Text("", body, GameFonts::scaleFont(16));
    m_tooltipTitle->setStyle(sf::Text::Bold);
    m_tooltipTitle->setFillColor(COL_NEON_PINK);

    m_tooltipSub = new sf::Text("", smallFont, GameFonts::scaleFont(12));
    m_tooltipSub->setFillColor(COL_LANTERN_GOLD);

    m_tooltipObjective = new sf::Text("", smallFont, GameFonts::scaleFont(11));
    m_tooltipObjective->setFillColor(COL_TEXT_LAVENDER);

    m_tooltipClickText = new sf::Text("CLICK TO INFILTRATE", smallFont, GameFonts::scaleFont(12));
    m_tooltipClickText->setStyle(sf::Text::Bold);
    m_tooltipClickText->setFillColor(COL_AVL_EMERALD);

    m_nodeIconText = new sf::Text("?", body, 22u);
    m_nodeIconText->setStyle(sf::Text::Bold);

    m_nodeLabelText = new sf::Text("", body, 12u);
    m_nodeLabelText->setStyle(sf::Text::Bold);
    m_nodeLabelText->setFillColor(COL_TEXT_LIGHT);
    m_nodeLabelText->setOutlineThickness(1.5f);
    m_nodeLabelText->setOutlineColor(sf::Color(10, 13, 28, 240));

    m_trailBadgeText = new sf::Text("1", body, 10u);
    m_trailBadgeText->setStyle(sf::Text::Bold);
    m_trailBadgeText->setFillColor(COL_TEXT_LIGHT);

    // Two-line glass region titles matching rest of game theme
    const char* actCaps[NUM_ACTS] = {
        "A C T  1",
        "A C T  2",
        "A C T  3",
        "A C T  4"
    };
    const char* actNames[NUM_ACTS] = {
        "THE VAULT DOOR",
        "THE PLAIN BST WING",
        "THE AVL WING",
        "THE HEAP FORTRESS"
    };
    const unsigned int capSizes[NUM_ACTS]  = { 12u, 12u, 12u, 12u };
    const unsigned int nameSizes[NUM_ACTS] = { 18u, 18u, 18u, 17u };

    for (int i = 0; i < NUM_ACTS; ++i) {
        m_regionActLabelText[i] = new sf::Text(actCaps[i], body, capSizes[i]);
        m_regionActLabelText[i]->setStyle(sf::Text::Bold);
        m_regionActLabelText[i]->setLetterSpacing(1.5f);
        m_regionActLabelText[i]->setFillColor(COL_TEXT_LAVENDER);

        m_regionNameText[i] = new sf::Text(actNames[i], body, nameSizes[i]);
        m_regionNameText[i]->setStyle(sf::Text::Bold);
        m_regionNameText[i]->setLetterSpacing(1.12f);
        m_regionNameText[i]->setFillColor(COL_TEXT_LIGHT);
        m_regionNameText[i]->setOutlineThickness(1.3f);
        m_regionNameText[i]->setOutlineColor(sf::Color(10, 13, 28, 225));
    }

    buildRegions();
    updateLayout(m_windowSize.x, m_windowSize.y);
    return true;
}

bool CampaignScreen::loadBackground(const std::string& texturePath) {
    std::string candidates[8] = {
        texturePath,
        "assets/Backgrounds/" + texturePath,
        "../assets/Backgrounds/" + texturePath,
        "../../assets/Backgrounds/" + texturePath,
        "campaignmap.jpg",
        "assets/Backgrounds/campaignmap.jpg",
        "campaignmap_bg.jpeg",
        "assets/Backgrounds/campaignmap_bg.jpeg"
    };
    for (int i = 0; i < 8; ++i) {
        if (fileExists(candidates[i]) && m_bgTexture.loadFromFile(candidates[i])) {
            m_bgTexture.setSmooth(true);
            delete m_bgSprite;
            m_bgSprite = new sf::Sprite(m_bgTexture);
            m_hasBgTexture = true;
            sf::Vector2u texSize = m_bgTexture.getSize();
            if (texSize.x > 0 && texSize.y > 0) {
                // Overscale slightly (1.025x) so gentle parallax drift never leaves gaps
                m_bgSprite->setScale(
                    (1280.0f * 1.025f) / (float)texSize.x,
                    (MAP_HEIGHT * 1.025f) / (float)texSize.y
                );
            }
            m_bgSprite->setColor(sf::Color(255, 255, 255, 255));
            cout << "[CampaignScreen] Loaded bg: " << candidates[i] << endl;
            return true;
        }
    }
    cerr << "[CampaignScreen] Warning: background '" << texturePath << "' not found." << endl;
    m_hasBgTexture = false;
    return false;
}

// ---------------------------------------------------------------------------
// buildRegions — frosted translucent glass panels over campaignmap_bg.jpeg
//                using the game's dark indigo / pink / gold / emerald theme
// ---------------------------------------------------------------------------
void CampaignScreen::buildRegions() {
    struct RegionRect {
        float x, y, w, h, r;
        int   act;
        sf::Color fillL, fillR;
    };

    const RegionRect regs[NUM_ACTS] = {
        { 195.0f, 1524.0f, 890.0f, 776.0f, 22.0f, ACT_1,
          sf::Color(22, 26, 54, 102), sf::Color(16, 20, 44, 114) },
        { 195.0f,  954.0f, 890.0f, 542.0f, 22.0f, ACT_2,
          sf::Color(34, 28, 48, 104), sf::Color(24, 20, 40, 116) },
        { 135.0f,   92.0f, 661.0f, 834.0f, 22.0f, ACT_3,
          sf::Color(18, 38, 46, 108), sf::Color(16, 28, 44, 118) },
        { 802.0f,   92.0f, 398.0f, 834.0f, 22.0f, ACT_4,
          sf::Color(44, 20, 46, 108), sf::Color(30, 16, 40, 118) }
    };

    for (int i = 0; i < NUM_ACTS; ++i) {
        const RegionRect& rg = regs[i];
        sf::Color accent = actAccentColor(rg.act);
        sf::Color borderL(accent.r, accent.g, accent.b, 185);
        sf::Color borderR(
            static_cast<sf::Uint8>((accent.r + COL_NEON_PINK.r) / 2),
            static_cast<sf::Uint8>((accent.g + COL_NEON_PINK.g) / 2),
            static_cast<sf::Uint8>((accent.b + COL_NEON_PINK.b) / 2),
            150);
        sf::Color glowCol(accent.r, accent.g, accent.b, (rg.act == ACT_3 || rg.act == ACT_4) ? 55 : 28);

        UIProcedural::buildRoundedRectangle(
            m_regionBodyVA[i], rg.x, rg.y, rg.w, rg.h, rg.r, rg.fillL, rg.fillR, 12);
        UIProcedural::buildRoundedRectangleOutline(
            m_regionGlowVA[i], rg.x - 4.5f, rg.y - 4.5f, rg.w + 9.0f, rg.h + 9.0f,
            rg.r + 4.5f, (rg.act == ACT_3 || rg.act == ACT_4) ? 7.5f : 5.0f, glowCol, glowCol, 12);
        UIProcedural::buildRoundedRectangleOutline(
            m_regionBorderVA[i], rg.x, rg.y, rg.w, rg.h, rg.r, 2.0f, borderL, borderR, 12);

        // 1px soft top glass highlight
        m_regionTopHighlight[i].setSize(sf::Vector2f(rg.w - rg.r * 2.0f, 1.0f));
        m_regionTopHighlight[i].setPosition(rg.x + rg.r, rg.y + 2.0f);
        m_regionTopHighlight[i].setFillColor(sf::Color(250, 156, 223, 62));

        float tx = rg.x + 18.0f;
        float ty = rg.y + 14.0f;
        if (m_regionActLabelText[i] != nullptr) {
            sf::FloatRect cb = m_regionActLabelText[i]->getLocalBounds();
            m_regionActLabelText[i]->setOrigin(cb.left, cb.top);
            m_regionActLabelText[i]->setPosition(tx, ty);
        }
        if (m_regionNameText[i] != nullptr) {
            sf::FloatRect nb = m_regionNameText[i]->getLocalBounds();
            m_regionNameText[i]->setOrigin(nb.left, nb.top);
            m_regionNameText[i]->setPosition(tx, ty + 17.0f);
        }
    }
}

// ---------------------------------------------------------------------------
// buildHeaderDecor / rebuildBackButton — matches MainMenu & Startup theme
// ---------------------------------------------------------------------------
void CampaignScreen::buildHeaderDecor(float winW) {
    const float barH = 98.0f;
    const float fadeH = 22.0f;

    m_headerBgVA.clear();
    m_headerBgVA.setPrimitiveType(sf::Triangles);
    sf::Color topCol(10, 13, 28, 228);
    sf::Color midCol(16, 20, 42, 198);
    sf::Color zeroCol(16, 20, 42, 0);

    m_headerBgVA.append(sf::Vertex(sf::Vector2f(0.0f, 0.0f), topCol));
    m_headerBgVA.append(sf::Vertex(sf::Vector2f(winW, 0.0f), topCol));
    m_headerBgVA.append(sf::Vertex(sf::Vector2f(winW, barH), midCol));
    m_headerBgVA.append(sf::Vertex(sf::Vector2f(0.0f, 0.0f), topCol));
    m_headerBgVA.append(sf::Vertex(sf::Vector2f(winW, barH), midCol));
    m_headerBgVA.append(sf::Vertex(sf::Vector2f(0.0f, barH), midCol));

    m_headerBgVA.append(sf::Vertex(sf::Vector2f(0.0f, barH), midCol));
    m_headerBgVA.append(sf::Vertex(sf::Vector2f(winW, barH), midCol));
    m_headerBgVA.append(sf::Vertex(sf::Vector2f(winW, barH + fadeH), zeroCol));
    m_headerBgVA.append(sf::Vertex(sf::Vector2f(0.0f, barH), midCol));
    m_headerBgVA.append(sf::Vertex(sf::Vector2f(winW, barH + fadeH), zeroCol));
    m_headerBgVA.append(sf::Vertex(sf::Vector2f(0.0f, barH + fadeH), zeroCol));

    // Pink-to-gold divider + central diamond under VAULT HEIST
    float cx = winW * 0.5f;
    float divY = 59.0f;
    float halfSpan = numMin(210.0f, winW * 0.22f);
    float innerGap = 14.0f;
    float halfThick = 0.9f;

    sf::Color goldMid(245, 200, 90, 215);
    sf::Color pinkFade(250, 156, 223, 18);

    m_dividerVA.clear();
    m_dividerVA.setPrimitiveType(sf::Triangles);
    m_dividerVA.append(sf::Vertex(sf::Vector2f(cx - halfSpan, divY - halfThick), pinkFade));
    m_dividerVA.append(sf::Vertex(sf::Vector2f(cx - innerGap, divY - halfThick), goldMid));
    m_dividerVA.append(sf::Vertex(sf::Vector2f(cx - innerGap, divY + halfThick), goldMid));
    m_dividerVA.append(sf::Vertex(sf::Vector2f(cx - halfSpan, divY - halfThick), pinkFade));
    m_dividerVA.append(sf::Vertex(sf::Vector2f(cx - innerGap, divY + halfThick), goldMid));
    m_dividerVA.append(sf::Vertex(sf::Vector2f(cx - halfSpan, divY + halfThick), pinkFade));

    m_dividerVA.append(sf::Vertex(sf::Vector2f(cx + innerGap, divY - halfThick), goldMid));
    m_dividerVA.append(sf::Vertex(sf::Vector2f(cx + halfSpan, divY - halfThick), pinkFade));
    m_dividerVA.append(sf::Vertex(sf::Vector2f(cx + halfSpan, divY + halfThick), pinkFade));
    m_dividerVA.append(sf::Vertex(sf::Vector2f(cx + innerGap, divY - halfThick), goldMid));
    m_dividerVA.append(sf::Vertex(sf::Vector2f(cx + halfSpan, divY + halfThick), pinkFade));
    m_dividerVA.append(sf::Vertex(sf::Vector2f(cx + innerGap, divY + halfThick), goldMid));

    m_dividerDiamond.setPointCount(4);
    m_dividerDiamond.setPoint(0, sf::Vector2f(0.0f, -5.5f));
    m_dividerDiamond.setPoint(1, sf::Vector2f(5.5f,  0.0f));
    m_dividerDiamond.setPoint(2, sf::Vector2f(0.0f,  5.5f));
    m_dividerDiamond.setPoint(3, sf::Vector2f(-5.5f, 0.0f));
    m_dividerDiamond.setPosition(cx, divY);
    m_dividerDiamond.setFillColor(COL_LANTERN_GOLD);
    m_dividerDiamond.setOutlineThickness(1.0f);
    m_dividerDiamond.setOutlineColor(COL_NEON_PINK);
}

void CampaignScreen::rebuildBackButton() {
    float r = m_backBtnH * 0.5f;
    // Matches the game's signature magenta-violet button gradient
    sf::Color fillL = m_backBtnHovered ? sf::Color(170, 85, 192, 245) : sf::Color(140, 66, 157, 215);
    sf::Color fillR = m_backBtnHovered ? sf::Color(235, 125, 222, 245) : sf::Color(211, 100, 197, 215);
    sf::Color outCol = m_backBtnHovered ? COL_LANTERN_GOLD : sf::Color(250, 156, 223, 210);

    UIProcedural::buildRoundedRectangle(
        m_backBtnBodyVA, m_backBtnX, m_backBtnY, m_backBtnW, m_backBtnH, r, fillL, fillR, 12);
    UIProcedural::buildRoundedRectangleOutline(
        m_backBtnOutlineVA, m_backBtnX, m_backBtnY, m_backBtnW, m_backBtnH, r,
        m_backBtnHovered ? 2.2f : 1.6f, outCol, outCol, 12);

    if (m_backBtnHovered) {
        UIProcedural::buildRoundedRectangleOutline(
            m_backBtnGlowVA, m_backBtnX - 4.5f, m_backBtnY - 4.5f,
            m_backBtnW + 9.0f, m_backBtnH + 9.0f, r + 4.5f, 5.5f,
            sf::Color(250, 156, 223, 82), sf::Color(245, 200, 90, 82), 12);
    } else {
        m_backBtnGlowVA.clear();
    }
}

// ---------------------------------------------------------------------------
// updateLayout
// ---------------------------------------------------------------------------
void CampaignScreen::updateLayout(float winW, float winH) {
    m_windowSize = sf::Vector2f(winW, winH);
    m_cachedTooltipNode = -2;

    // Fallback gradient behind campaignmap_bg.jpeg
    VaultBackdrop::buildVerticalGradient(m_bgGradVA, 0.0f, 0.0f, winW, winH);

    sf::Vector2u vigSz = m_vignetteTexture.getSize();
    if (vigSz.x > 0u && vigSz.y > 0u) {
        m_vignetteSprite.setScale(winW / static_cast<float>(vigSz.x), winH / static_cast<float>(vigSz.y));
        m_vignetteSprite.setPosition(0.0f, 0.0f);
    }

    // Map view: frozen 1280-wide world scaled proportionally to the viewport (no map layout changes)
    float viewW = 1280.0f;
    float viewH = (winW > 1.0f) ? (viewW * (winH / winW)) : 720.0f;
    float halfH = viewH * 0.5f;
    float initialCY = numClampF(MAP_HEIGHT - halfH, halfH, MAP_HEIGHT - halfH);
    m_mapView.setSize(viewW, viewH);
    m_mapView.setCenter(viewW * 0.5f, initialCY);

    m_backBtnX = 24.0f;
    m_backBtnY = 26.0f;
    m_backBtnW = 165.0f;
    m_backBtnH = 44.0f;
    rebuildBackButton();
    buildHeaderDecor(winW);

    if (m_fontLoaded && m_titleText) {
        sf::FloatRect tb = m_titleText->getLocalBounds();
        m_titleText->setOrigin(tb.left + tb.width * 0.5f, tb.top);
        m_titleText->setPosition(winW * 0.5f, 11.0f);

        if (m_titleShadowText) {
            sf::FloatRect tsb = m_titleShadowText->getLocalBounds();
            m_titleShadowText->setOrigin(tsb.left + tsb.width * 0.5f, tsb.top);
            m_titleShadowText->setPosition(winW * 0.5f + 2.5f, 13.5f);
        }

        if (m_subtitleText) {
            sf::FloatRect sb = m_subtitleText->getLocalBounds();
            m_subtitleText->setOrigin(sb.left + sb.width * 0.5f, sb.top);
            m_subtitleText->setPosition(winW * 0.5f, 70.0f);
        }

        if (m_instructionText) {
            sf::FloatRect ib = m_instructionText->getLocalBounds();
            m_instructionText->setOrigin(ib.left + ib.width * 0.5f, 0.0f);
            m_instructionText->setPosition(winW * 0.5f, winH - 34.0f);
        }

        if (m_backBtnText) {
            sf::FloatRect bb = m_backBtnText->getLocalBounds();
            m_backBtnText->setOrigin(bb.left + bb.width * 0.5f, bb.top + bb.height * 0.5f);
            m_backBtnText->setPosition(m_backBtnX + m_backBtnW * 0.5f, m_backBtnY + m_backBtnH * 0.5f);
        }
    }
}

// ---------------------------------------------------------------------------
// buildBezierStrip / buildDashedBezier / appendChevron
// ---------------------------------------------------------------------------
void CampaignScreen::buildBezierStrip(sf::VertexArray& va, sf::Vector2f p0, sf::Vector2f p1, sf::Vector2f p2,
                                       float thickness, sf::Color color) {
    const int SEGS = 28;
    va.clear();
    va.setPrimitiveType(sf::TriangleStrip);

    for (int i = 0; i <= SEGS; ++i) {
        float t = static_cast<float>(i) / SEGS;
        sf::Vector2f pt = evalQuadBezier(p0, p1, p2, t);
        sf::Vector2f tang = evalQuadBezierTangent(p0, p1, p2, t);
        float tLen = std::sqrt(tang.x * tang.x + tang.y * tang.y);
        sf::Vector2f n(0.0f, 0.0f);
        if (tLen > 0.001f) n = sf::Vector2f(-tang.y / tLen, tang.x / tLen);

        float half = thickness * 0.5f;
        va.append(sf::Vertex(sf::Vector2f(pt.x + n.x * half, pt.y + n.y * half), color));
        va.append(sf::Vertex(sf::Vector2f(pt.x - n.x * half, pt.y - n.y * half), color));
    }
}

void CampaignScreen::buildDashedBezier(sf::VertexArray& va, sf::Vector2f p0, sf::Vector2f p1, sf::Vector2f p2,
                                       float thickness, float dashLen, float gapLen, sf::Color color) {
    const int SAMPLES = 64;
    sf::Vector2f pts[SAMPLES + 1];
    sf::Vector2f norms[SAMPLES + 1];
    float cumLen[SAMPLES + 1];
    cumLen[0] = 0.0f;

    for (int i = 0; i <= SAMPLES; ++i) {
        float t = static_cast<float>(i) / SAMPLES;
        pts[i] = evalQuadBezier(p0, p1, p2, t);
        sf::Vector2f tang = evalQuadBezierTangent(p0, p1, p2, t);
        float tLen = std::sqrt(tang.x * tang.x + tang.y * tang.y);
        norms[i] = (tLen > 0.001f) ? sf::Vector2f(-tang.y / tLen, tang.x / tLen) : sf::Vector2f(0.0f, 0.0f);
        if (i > 0) {
            float dx = pts[i].x - pts[i - 1].x;
            float dy = pts[i].y - pts[i - 1].y;
            cumLen[i] = cumLen[i - 1] + std::sqrt(dx * dx + dy * dy);
        }
    }

    va.clear();
    va.setPrimitiveType(sf::Triangles);

    float half = thickness * 0.5f;
    float cycle = dashLen + gapLen;
    if (cycle < 1.0f) cycle = 1.0f;

    for (int i = 0; i < SAMPLES; ++i) {
        float midDist = 0.5f * (cumLen[i] + cumLen[i + 1]);
        float phase = std::fmod(midDist, cycle);
        if (phase > dashLen) continue;

        sf::Vector2f a0 = pts[i]     + norms[i]     * half;
        sf::Vector2f b0 = pts[i]     - norms[i]     * half;
        sf::Vector2f a1 = pts[i + 1] + norms[i + 1] * half;
        sf::Vector2f b1 = pts[i + 1] - norms[i + 1] * half;

        va.append(sf::Vertex(a0, color));
        va.append(sf::Vertex(a1, color));
        va.append(sf::Vertex(b1, color));

        va.append(sf::Vertex(a0, color));
        va.append(sf::Vertex(b1, color));
        va.append(sf::Vertex(b0, color));
    }
}

void CampaignScreen::appendChevron(sf::VertexArray& va, sf::Vector2f pos, sf::Vector2f dir,
                                   float size, sf::Color color) {
    float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (len < 0.001f) return;
    sf::Vector2f fwd(dir.x / len, dir.y / len);
    sf::Vector2f perp(-fwd.y, fwd.x);

    sf::Vector2f tip      = pos + fwd * (size * 0.65f);
    sf::Vector2f tailMid  = pos - fwd * (size * 0.15f);
    sf::Vector2f wingLOut = pos - fwd * (size * 0.70f) + perp * (size * 0.80f);
    sf::Vector2f wingROut = pos - fwd * (size * 0.70f) - perp * (size * 0.80f);
    sf::Vector2f wingLIn  = wingLOut - fwd * (size * 0.35f);
    sf::Vector2f wingRIn  = wingROut - fwd * (size * 0.35f);
    sf::Vector2f innerTip = tailMid - fwd * (size * 0.25f);

    va.append(sf::Vertex(tip, color));
    va.append(sf::Vertex(wingLOut, color));
    va.append(sf::Vertex(innerTip, color));
    va.append(sf::Vertex(wingLOut, color));
    va.append(sf::Vertex(wingLIn, color));
    va.append(sf::Vertex(innerTip, color));

    va.append(sf::Vertex(tip, color));
    va.append(sf::Vertex(innerTip, color));
    va.append(sf::Vertex(wingROut, color));
    va.append(sf::Vertex(wingROut, color));
    va.append(sf::Vertex(innerTip, color));
    va.append(sf::Vertex(wingRIn, color));
}

// ---------------------------------------------------------------------------
// buildPaths — dashed glowing roads in game theme (gold completed, emerald
//              Act 3, orchid-lavender for other acts). FROZEN endpoints!
// ---------------------------------------------------------------------------
void CampaignScreen::buildPaths() {
    m_pathCount = 0;
    m_act3ChevronsVA.clear();
    m_act3ChevronsVA.setPrimitiveType(sf::Triangles);

    int pathIdx = 0;
    for (int i = 0; i < m_nodeCount && pathIdx < MAX_PATHS; ++i) {
        for (int slot = 0; slot < 2 && pathIdx < MAX_PATHS; ++slot) {
            int j = m_nodes[i].connectsTo[slot];
            if (j < 0 || j >= m_nodeCount) continue;

            sf::Vector2f p0((float)m_nodes[i].x, (float)m_nodes[i].y);
            sf::Vector2f p2((float)m_nodes[j].x, (float)m_nodes[j].y);

            bool goldPath = m_nodes[i].isCompleted &&
                            (m_nodes[j].isCompleted || m_nodes[j].isUnlocked);
            bool act3Road = (m_nodes[i].act == ACT_3 && m_nodes[j].act == ACT_3);
            bool act4Road = (m_nodes[i].act == ACT_4 && m_nodes[j].act == ACT_4);

            float ctrlOff = (pathIdx % 2 == 0) ? 55.0f : -55.0f;
            sf::Vector2f mid((p0.x + p2.x) * 0.5f, (p0.y + p2.y) * 0.5f);
            sf::Vector2f dir(p2.x - p0.x, p2.y - p0.y);
            float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
            sf::Vector2f perp(0.0f, 0.0f);
            if (len > 0.001f) perp = sf::Vector2f(-dir.y / len, dir.x / len);
            sf::Vector2f p1(mid.x + perp.x * ctrlOff, mid.y + perp.y * ctrlOff);

            m_pathCurves[pathIdx] = { p0, p1, p2, i, j, m_nodes[i].act, goldPath, act3Road };

            if (goldPath) {
                buildBezierStrip(m_pathGlowVA[pathIdx], p0, p1, p2, 22.0f, sf::Color(245, 200, 90, 44));
                buildDashedBezier(m_pathVA[pathIdx],    p0, p1, p2, 7.5f, 15.0f, 10.0f, sf::Color(245, 200, 90, 215));
            }
            else if (act3Road) {
                buildBezierStrip(m_pathGlowVA[pathIdx], p0, p1, p2, 20.0f, sf::Color(75, 225, 135, 36));
                buildDashedBezier(m_pathVA[pathIdx],    p0, p1, p2, 7.2f, 15.0f, 11.0f, sf::Color(115, 235, 170, 185));
            }
            else {
                buildBezierStrip(m_pathGlowVA[pathIdx], p0, p1, p2, 18.0f, sf::Color(211, 100, 197, 30));
                buildDashedBezier(m_pathVA[pathIdx],    p0, p1, p2, 7.0f, 14.0f, 11.0f, sf::Color(215, 155, 240, 150));
            }

            // Directional progression chevrons along Act 3 & Act 4 roads
            if (act3Road || act4Road) {
                sf::Color chevCol = goldPath ? sf::Color(255, 225, 110, 220)
                                             : (act4Road ? sf::Color(250, 156, 223, 210)
                                                         : sf::Color(115, 245, 175, 200));
                const float ts[2] = { 0.36f, 0.64f };
                for (int c = 0; c < 2; ++c) {
                    sf::Vector2f pos = evalQuadBezier(p0, p1, p2, ts[c]);
                    sf::Vector2f tang = evalQuadBezierTangent(p0, p1, p2, ts[c]);
                    appendChevron(m_act3ChevronsVA, pos, tang, 9.5f, chevCol);
                }
            }

            ++pathIdx;
        }
    }
    m_pathCount = pathIdx;
}

// ---------------------------------------------------------------------------
// update
// ---------------------------------------------------------------------------
void CampaignScreen::update(float dt) {
    m_animTime += dt;

    float lerpStep = numClampF(dt * 12.0f, 0.0f, 1.0f);
    for (int i = 0; i < m_nodeCount; ++i) {
        float target = (m_hoveredNode == i) ? 1.10f : 1.0f;
        m_nodeHoverScale[i] += (target - m_nodeHoverScale[i]) * lerpStep;
    }

    float winW = m_windowSize.x;
    float winH = m_windowSize.y;
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        m_partY[i] += m_partSpeedY[i] * dt;
        m_partX[i] += std::sin(m_animTime * m_partSwaySpeed[i] + (float)i) * 19.2f * dt;
        if (m_partY[i] < -10.0f) {
            m_partY[i] = winH + 5.0f;
            m_partX[i] = lcgF(0.0f, winW);
        }
    }
}

// ---------------------------------------------------------------------------
// drawRegions — translucent glass panels + Act 3 breathing emerald glow
// ---------------------------------------------------------------------------
void CampaignScreen::drawRegions(sf::RenderWindow& window) {
    float breath = 0.5f + 0.5f * std::sin(m_animTime * 1.45f);
    sf::Uint8 act3GlowAlpha   = static_cast<sf::Uint8>(28.0f + 44.0f * breath);
    sf::Uint8 act3BorderAlpha = static_cast<sf::Uint8>(165.0f + 65.0f * breath);

    for (int actIdx = 2; actIdx <= 3; ++actIdx) {
        for (size_t v = 0; v < m_regionGlowVA[actIdx].getVertexCount(); ++v) {
            m_regionGlowVA[actIdx][v].color.a = act3GlowAlpha;
        }
        for (size_t v = 0; v < m_regionBorderVA[actIdx].getVertexCount(); ++v) {
            m_regionBorderVA[actIdx][v].color.a = act3BorderAlpha;
        }
    }

    for (int i = 0; i < NUM_ACTS; ++i) {
        window.draw(m_regionBodyVA[i]);
        window.draw(m_regionTopHighlight[i]);
        window.draw(m_regionGlowVA[i]);
        window.draw(m_regionBorderVA[i]);
        if (m_fontLoaded) {
            if (m_regionActLabelText[i] != nullptr) window.draw(*m_regionActLabelText[i]);
            if (m_regionNameText[i]     != nullptr) window.draw(*m_regionNameText[i]);
        }
    }
}

// ---------------------------------------------------------------------------
// drawPaths — dashed glowing roads + slow travelling pulse along each road
// ---------------------------------------------------------------------------
void CampaignScreen::drawPaths(sf::RenderWindow& window) {
    for (int i = 0; i < m_pathCount; ++i) {
        if (m_pathGlowVA[i].getVertexCount() > 0) window.draw(m_pathGlowVA[i]);
        if (m_pathVA[i].getVertexCount()     > 0) window.draw(m_pathVA[i]);
    }

    if (m_act3ChevronsVA.getVertexCount() > 0) {
        window.draw(m_act3ChevronsVA);
    }

    const float segDuration = 3.5f;
    for (int i = 0; i < m_pathCount; ++i) {
        const PathCurve& pc = m_pathCurves[i];
        float t = std::fmod(m_animTime / segDuration + static_cast<float>(i) * 0.21f, 1.0f);
        if (t < 0.0f) t += 1.0f;

        float edgeFade = std::sin(t * PI);
        sf::Vector2f pos = evalQuadBezier(pc.p0, pc.p1, pc.p2, t);

        sf::Color dotCol = pc.isGold ? sf::Color(255, 225, 110)
                         : (pc.isAct3 ? sf::Color(115, 248, 175)
                                      : sf::Color(250, 175, 232));

        float haloR = 9.0f;
        m_glowShape.setRadius(haloR);
        m_glowShape.setOrigin(haloR, haloR);
        m_glowShape.setPosition(pos);
        m_glowShape.setFillColor(sf::Color(dotCol.r, dotCol.g, dotCol.b, static_cast<sf::Uint8>(72.0f * edgeFade)));
        m_glowShape.setOutlineThickness(0.0f);
        window.draw(m_glowShape);

        float coreR = 3.6f;
        m_circleShape.setRadius(coreR);
        m_circleShape.setOrigin(coreR, coreR);
        m_circleShape.setPosition(pos);
        m_circleShape.setFillColor(sf::Color(dotCol.r, dotCol.g, dotCol.b, static_cast<sf::Uint8>(245.0f * edgeFade)));
        m_circleShape.setOutlineThickness(0.0f);
        window.draw(m_circleShape);
    }
}

// ---------------------------------------------------------------------------
// Procedural vector node icons (cached reusable shapes, 0 allocations)
// ---------------------------------------------------------------------------
void CampaignScreen::drawKeyIcon(sf::RenderWindow& window, float cx, float cy, float scale, sf::Color col) {
    float bowR = 4.8f * scale;
    m_circleShape.setRadius(bowR);
    m_circleShape.setOrigin(bowR, bowR);
    m_circleShape.setPosition(cx - 5.2f * scale, cy);
    m_circleShape.setFillColor(sf::Color::Transparent);
    m_circleShape.setOutlineColor(col);
    m_circleShape.setOutlineThickness(2.2f * scale);
    window.draw(m_circleShape);

    float shaftW = 10.5f * scale;
    float shaftH = 2.4f * scale;
    m_rectShape.setSize(sf::Vector2f(shaftW, shaftH));
    m_rectShape.setOrigin(0.0f, shaftH * 0.5f);
    m_rectShape.setPosition(cx - 0.5f * scale, cy);
    m_rectShape.setFillColor(col);
    m_rectShape.setOutlineThickness(0.0f);
    window.draw(m_rectShape);

    m_rectShape.setSize(sf::Vector2f(2.2f * scale, 4.4f * scale));
    m_rectShape.setOrigin(0.0f, 0.0f);
    m_rectShape.setPosition(cx + 4.4f * scale, cy + 0.6f * scale);
    window.draw(m_rectShape);

    m_rectShape.setSize(sf::Vector2f(2.2f * scale, 3.2f * scale));
    m_rectShape.setPosition(cx + 7.6f * scale, cy + 0.6f * scale);
    window.draw(m_rectShape);
}

void CampaignScreen::drawPadlockIcon(sf::RenderWindow& window, float cx, float cy, float scale, sf::Color col) {
    float shackleR = 4.6f * scale;
    m_circleShape.setRadius(shackleR);
    m_circleShape.setOrigin(shackleR, shackleR);
    m_circleShape.setPosition(cx, cy - 3.6f * scale);
    m_circleShape.setFillColor(sf::Color::Transparent);
    m_circleShape.setOutlineColor(col);
    m_circleShape.setOutlineThickness(2.2f * scale);
    window.draw(m_circleShape);

    float bw = 12.2f * scale;
    float bh = 9.4f * scale;
    m_rectShape.setSize(sf::Vector2f(bw, bh));
    m_rectShape.setOrigin(bw * 0.5f, 0.0f);
    m_rectShape.setPosition(cx, cy - 1.2f * scale);
    m_rectShape.setFillColor(col);
    m_rectShape.setOutlineThickness(0.0f);
    window.draw(m_rectShape);

    float khR = 1.6f * scale;
    m_circleShape.setRadius(khR);
    m_circleShape.setOrigin(khR, khR);
    m_circleShape.setPosition(cx, cy + 2.6f * scale);
    m_circleShape.setFillColor(sf::Color(18, 20, 38, 245));
    m_circleShape.setOutlineThickness(0.0f);
    window.draw(m_circleShape);
}

void CampaignScreen::drawSkullIcon(sf::RenderWindow& window, float cx, float cy, float scale) {
    sf::Color bone(245, 240, 252, 248);
    sf::Color darkSocket(24, 12, 32, 245);

    float jw = 9.8f * scale;
    float jh = 5.0f * scale;
    m_rectShape.setSize(sf::Vector2f(jw, jh));
    m_rectShape.setOrigin(jw * 0.5f, 0.0f);
    m_rectShape.setPosition(cx, cy + 4.2f * scale);
    m_rectShape.setFillColor(bone);
    m_rectShape.setOutlineThickness(0.0f);
    window.draw(m_rectShape);

    float crR = 8.4f * scale;
    m_circleShape.setRadius(crR);
    m_circleShape.setOrigin(crR, crR);
    m_circleShape.setPosition(cx, cy - 2.0f * scale);
    m_circleShape.setFillColor(bone);
    m_circleShape.setOutlineThickness(0.0f);
    window.draw(m_circleShape);

    float eyeR = 2.2f * scale;
    m_circleShape.setRadius(eyeR);
    m_circleShape.setOrigin(eyeR, eyeR);
    m_circleShape.setFillColor(darkSocket);
    m_circleShape.setPosition(cx - 3.3f * scale, cy - 1.6f * scale);
    window.draw(m_circleShape);
    m_circleShape.setPosition(cx + 3.3f * scale, cy - 1.6f * scale);
    window.draw(m_circleShape);

    m_convexShape.setPointCount(3);
    m_convexShape.setPoint(0, sf::Vector2f(0.0f,          0.5f * scale));
    m_convexShape.setPoint(1, sf::Vector2f(1.4f * scale,  3.0f * scale));
    m_convexShape.setPoint(2, sf::Vector2f(-1.4f * scale, 3.0f * scale));
    m_convexShape.setPosition(cx, cy);
    m_convexShape.setFillColor(darkSocket);
    m_convexShape.setOutlineThickness(0.0f);
    window.draw(m_convexShape);

    m_rectShape.setSize(sf::Vector2f(1.1f * scale, 2.8f * scale));
    m_rectShape.setOrigin(0.55f * scale, 0.0f);
    m_rectShape.setFillColor(darkSocket);
    m_rectShape.setPosition(cx - 1.8f * scale, cy + 6.3f * scale);
    window.draw(m_rectShape);
    m_rectShape.setPosition(cx + 1.8f * scale, cy + 6.3f * scale);
    window.draw(m_rectShape);
}

void CampaignScreen::drawInfinityIcon(sf::RenderWindow& window, float cx, float cy, float scale, sf::Color col) {
    float r = 4.9f * scale;
    float offset = 5.1f * scale;
    m_circleShape.setRadius(r);
    m_circleShape.setOrigin(r, r);
    m_circleShape.setFillColor(sf::Color::Transparent);
    m_circleShape.setOutlineColor(col);
    m_circleShape.setOutlineThickness(2.2f * scale);

    m_circleShape.setPosition(cx - offset, cy);
    window.draw(m_circleShape);
    m_circleShape.setPosition(cx + offset, cy);
    window.draw(m_circleShape);
}

void CampaignScreen::drawQuestionIcon(sf::RenderWindow& window, float cx, float cy, float scale, sf::Color col) {
    if (!m_fontLoaded || m_nodeIconText == nullptr) return;
    m_nodeIconText->setString("?");
    m_nodeIconText->setCharacterSize(22u);
    m_nodeIconText->setScale(scale, scale);
    m_nodeIconText->setFillColor(col);
    sf::FloatRect b = m_nodeIconText->getLocalBounds();
    m_nodeIconText->setOrigin(b.left + b.width * 0.5f, b.top + b.height * 0.5f);
    m_nodeIconText->setPosition(cx, cy - 0.5f);
    window.draw(*m_nodeIconText);
}

std::string CampaignScreen::getNodeShortLabel(const MapNode& nd) const {
    if (!nd.implemented) return "?";
    switch (nd.levelId) {
        case 1:  return "1.1";
        case 2:  return "1.2";
        case 3:  return "1.3";
        case 4:  return "1.4";
        case 5:  return "1.5";
        case 6:  return "2.1";
        case 7:  return "2.2";
        case 8:  return "2.3";
        case 9:  return "2.4";
        case 17: return "2.5";
        case 10: return "3.1";
        case 11: return "3.2";
        case 12: return "3.3";
        case 13: return "3.4";
        case 14: return "3.4B";
        case 15: return "3.5";
        case 99: return "ENDLESS";
        case 20: return "4.1";
        case 21: return "4.2";
        case 22: return "4.3";
        case 23: return "4.4";
        case 24: return "4.5";
        default: return std::to_string(nd.id);
    }
}

void CampaignScreen::drawStar(sf::RenderWindow& window, float cx, float cy, float R, bool filled) {
    m_convexShape.setPointCount(10);
    for (int k = 0; k < 10; ++k) {
        float a = -PI * 0.5f + k * (PI / 5.0f);
        float r = (k % 2 == 0) ? R : R * 0.382f;
        m_convexShape.setPoint(k, sf::Vector2f(std::cos(a) * r, std::sin(a) * r));
    }
    m_convexShape.setPosition(cx, cy);
    if (filled) {
        m_convexShape.setFillColor(COL_LANTERN_GOLD);
        m_convexShape.setOutlineColor(sf::Color(200, 130, 15, 225));
    }
    else {
        m_convexShape.setFillColor(sf::Color(40, 38, 72, 195));
        m_convexShape.setOutlineColor(sf::Color(125, 115, 165, 175));
    }
    m_convexShape.setOutlineThickness(1.0f);
    window.draw(m_convexShape);
}

void CampaignScreen::drawThief(sf::RenderWindow& window, float x, float y) {
    m_convexShape.setPointCount(5);
    m_convexShape.setPoint(0, sf::Vector2f(0.0f,  -6.0f));
    m_convexShape.setPoint(1, sf::Vector2f(15.0f,  8.0f));
    m_convexShape.setPoint(2, sf::Vector2f( 9.5f, 22.0f));
    m_convexShape.setPoint(3, sf::Vector2f(-9.5f, 22.0f));
    m_convexShape.setPoint(4, sf::Vector2f(-15.0f, 8.0f));
    m_convexShape.setPosition(x, y);
    m_convexShape.setFillColor(sf::Color(40, 25, 70, 235));
    m_convexShape.setOutlineColor(COL_NEON_PINK);
    m_convexShape.setOutlineThickness(1.5f);
    window.draw(m_convexShape);

    m_circleShape.setRadius(11.5f);
    m_circleShape.setOrigin(11.5f, 11.5f);
    m_circleShape.setPosition(x, y - 9.5f);
    m_circleShape.setFillColor(sf::Color(55, 35, 92, 245));
    m_circleShape.setOutlineColor(COL_MAGENTA_R);
    m_circleShape.setOutlineThickness(1.5f);
    window.draw(m_circleShape);

    for (int e = 0; e < 2; ++e) {
        float ex = x + (e == 0 ? -4.2f : 4.2f);
        float ey = y - 10.5f;
        m_circleShape.setRadius(2.0f);
        m_circleShape.setOrigin(2.0f, 2.0f);
        m_circleShape.setPosition(ex, ey);
        m_circleShape.setFillColor(COL_AVL_EMERALD);
        m_circleShape.setOutlineThickness(0.0f);
        window.draw(m_circleShape);
    }
}

// ---------------------------------------------------------------------------
// drawNodes — Vault-token nodes (FROZEN positions, ZERO padlocks)
// ---------------------------------------------------------------------------
void CampaignScreen::drawNodes(sf::RenderWindow& window) {
    int act3OrderCounter = 0;

    for (int i = 0; i < m_nodeCount; ++i) {
        const MapNode& nd = m_nodes[i];
        float baseX = (float)nd.x;
        float baseY = (float)nd.y;

        float floatY = std::sin(m_animTime * 1.55f + static_cast<float>(i) * 0.85f) * 2.0f;
        float cx = baseX;
        float cy = baseY + floatY;

        bool hovered  = (m_hoveredNode == i);
        bool selected = (m_selectedNodeIdx == i);
        float scale   = m_nodeHoverScale[i];

        float baseR = nd.isBoss ? 22.5f : 20.5f;
        float R = baseR * scale;

        NodeTexKind texKind = NTEX_DEFAULT;
        sf::Color stateAccent = COL_AVL_EMERALD;
        if (!nd.isUnlocked) {
            texKind     = NTEX_PLACEHOLDER;
            stateAccent = sf::Color(120, 128, 152);
        }
        else if (nd.implemented) {
            if (nd.levelId == 99) {
                texKind     = NTEX_ENDLESS;
                stateAccent = COL_NEON_PINK;
            }
            else if (nd.isBoss) {
                texKind     = NTEX_BOSS;
                stateAccent = COL_AVL_CRIMSON;
            }
            else if (nd.isCompleted) {
                texKind     = NTEX_COMPLETED;
                stateAccent = COL_LANTERN_GOLD;
            }
            else {
                texKind     = NTEX_DEFAULT;
                stateAccent = COL_AVL_EMERALD;
            }
        }
        else {
            texKind     = NTEX_PLACEHOLDER;
            stateAccent = actAccentColor(nd.act);
        }

        sf::Uint8 outlineAlpha = hovered ? 255u : (!nd.isUnlocked ? 160u : (nd.implemented ? 240u : 210u));
        sf::Color activeOutline(stateAccent.r, stateAccent.g, stateAccent.b, outlineAlpha);

        // 1. Soft black elliptical drop shadow ~6px below node
        m_glowShape.setRadius(R * 1.18f);
        m_glowShape.setOrigin(R * 1.18f, R * 1.18f);
        m_glowShape.setScale(1.0f, 0.56f);
        m_glowShape.setPosition(baseX, baseY + R * 0.62f + 7.0f);
        m_glowShape.setFillColor(sf::Color(0, 0, 0, 56));
        m_glowShape.setOutlineThickness(0.0f);
        window.draw(m_glowShape);

        m_glowShape.setRadius(R * 0.94f);
        m_glowShape.setOrigin(R * 0.94f, R * 0.94f);
        m_glowShape.setScale(1.0f, 0.52f);
        m_glowShape.setPosition(baseX, baseY + R * 0.58f + 6.0f);
        m_glowShape.setFillColor(sf::Color(0, 0, 0, 108));
        m_glowShape.setOutlineThickness(0.0f);
        window.draw(m_glowShape);
        m_glowShape.setScale(1.0f, 1.0f);

        // 2. Soft hover glow
        if (hovered) {
            float glowR = R * 1.48f;
            m_glowShape.setRadius(glowR);
            m_glowShape.setOrigin(glowR, glowR);
            m_glowShape.setPosition(cx, cy);
            m_glowShape.setFillColor(sf::Color(stateAccent.r, stateAccent.g, stateAccent.b, 60));
            m_glowShape.setOutlineThickness(0.0f);
            window.draw(m_glowShape);
        }

        // 3. Selected state: pulsing gold ring
        if (selected) {
            float selPulse = 0.5f + 0.5f * std::sin(m_animTime * 3.2f);
            float selR = R * 1.38f + 2.5f * selPulse;

            m_glowShape.setRadius(selR + 4.0f);
            m_glowShape.setOrigin(selR + 4.0f, selR + 4.0f);
            m_glowShape.setPosition(cx, cy);
            m_glowShape.setFillColor(sf::Color(245, 200, 65, static_cast<sf::Uint8>(28.0f + 24.0f * selPulse)));
            m_glowShape.setOutlineThickness(0.0f);
            window.draw(m_glowShape);

            m_circleShape.setRadius(selR);
            m_circleShape.setOrigin(selR, selR);
            m_circleShape.setPosition(cx, cy);
            m_circleShape.setFillColor(sf::Color::Transparent);
            m_circleShape.setOutlineColor(sf::Color(245, 200, 65, static_cast<sf::Uint8>(165.0f + 85.0f * selPulse)));
            m_circleShape.setOutlineThickness(2.6f);
            window.draw(m_circleShape);
        }

        // 4. Hexagonal outer vault-token ring
        float hexR = R * 1.24f;
        m_tokenHexShape.setScale(hexR, hexR);
        m_tokenHexShape.setPosition(cx, cy);
        m_tokenHexShape.setFillColor(sf::Color(16, 18, 38, 225));
        m_tokenHexShape.setOutlineColor(sf::Color(
            stateAccent.r, stateAccent.g, stateAccent.b,
            hovered ? 255u : 175u));
        m_tokenHexShape.setOutlineThickness((hovered ? 2.2f : 1.6f) / hexR);
        window.draw(m_tokenHexShape);

        // 5. Radial-gradient circular disc fill
        m_nodeGradSprite.setTexture(m_nodeGradTex[texKind], false);
        float discScale = (R * 2.0f) / 128.0f;
        m_nodeGradSprite.setScale(discScale, discScale);
        m_nodeGradSprite.setPosition(cx, cy);
        m_nodeGradSprite.setColor(nd.isUnlocked ? sf::Color::White : sf::Color(150, 155, 175, 210));
        window.draw(m_nodeGradSprite);

        // 6. 2px outline ring in state accent colour
        m_circleShape.setRadius(R);
        m_circleShape.setOrigin(R, R);
        m_circleShape.setPosition(cx, cy);
        m_circleShape.setFillColor(sf::Color::Transparent);
        m_circleShape.setOutlineColor(activeOutline);
        m_circleShape.setOutlineThickness(2.0f);
        window.draw(m_circleShape);

        // 7. 1px white 30% inner glassy highlight
        float innerR = R - 2.0f;
        m_circleShape.setRadius(innerR);
        m_circleShape.setOrigin(innerR, innerR);
        m_circleShape.setPosition(cx, cy);
        m_circleShape.setFillColor(sf::Color::Transparent);
        m_circleShape.setOutlineColor(sf::Color(255, 255, 255, 76));
        m_circleShape.setOutlineThickness(1.0f);
        window.draw(m_circleShape);

        // 8. State icon inside node
        if (!nd.implemented) {
            drawQuestionIcon(window, cx, cy, scale, COL_TEXT_LAVENDER);
        }
        else if (!nd.isUnlocked) {
            drawPadlockIcon(window, cx, cy, scale, sf::Color(180, 188, 212, 235));
        }
        else if (nd.levelId == 99) {
            drawInfinityIcon(window, cx, cy, scale, COL_TEXT_LIGHT);
        }
        else if (nd.isBoss) {
            drawSkullIcon(window, cx, cy, scale);
        }
        else {
            sf::Color keyCol = nd.isCompleted ? COL_LANTERN_GOLD : COL_TEXT_LIGHT;
            drawKeyIcon(window, cx, cy, scale, keyCol);
        }

        // 9. Compact label centred below node
        if (m_fontLoaded && m_nodeLabelText != nullptr) {
            m_nodeLabelText->setString(getNodeShortLabel(nd));
            sf::FloatRect lb = m_nodeLabelText->getLocalBounds();
            m_nodeLabelText->setOrigin(lb.left + lb.width * 0.5f, lb.top);
            m_nodeLabelText->setFillColor(nd.implemented ? COL_TEXT_LIGHT : COL_TEXT_LAVENDER);
            m_nodeLabelText->setPosition(cx, cy + R * 1.24f + 4.0f);
            window.draw(*m_nodeLabelText);
        }

        // 10. Decorative Act 3 numbered progression badge (1..7)
        if (nd.act == ACT_3 && nd.implemented) {
            ++act3OrderCounter;
            float bx = cx - R * 0.96f;
            float by = cy - R * 0.78f;
            float br = 8.2f;

            m_circleShape.setRadius(br);
            m_circleShape.setOrigin(br, br);
            m_circleShape.setPosition(bx, by);
            m_circleShape.setFillColor(sf::Color(22, 24, 48, 240));
            m_circleShape.setOutlineColor(nd.isCompleted ? COL_LANTERN_GOLD : COL_AVL_EMERALD);
            m_circleShape.setOutlineThickness(1.4f);
            window.draw(m_circleShape);

            if (m_fontLoaded && m_trailBadgeText != nullptr) {
                m_trailBadgeText->setString(std::to_string(act3OrderCounter));
                sf::FloatRect tb = m_trailBadgeText->getLocalBounds();
                m_trailBadgeText->setOrigin(tb.left + tb.width * 0.5f, tb.top + tb.height * 0.5f);
                m_trailBadgeText->setPosition(bx, by - 0.5f);
                window.draw(*m_trailBadgeText);
            }
        }

        // 11. Stars above completed Act 3 nodes
        if (nd.isCompleted) {
            for (int s = 0; s < 3; ++s) {
                float sx = cx - 15.0f + s * 15.0f;
                float sy = cy - R * 1.24f - 12.0f;
                drawStar(window, sx, sy, 6.2f, s < nd.bestStars);
            }
        }
    }

    // Thief avatar bobbing above current target Act 3 node
    if (m_thiefNodeIdx >= 0 && m_thiefNodeIdx < m_nodeCount) {
        float tx = (float)m_nodes[m_thiefNodeIdx].x;
        float ty = (float)m_nodes[m_thiefNodeIdx].y;
        float bob = std::sin(m_animTime * 2.4f) * 3.0f;
        drawThief(window, tx, ty - 48.0f + bob);
    }
}

void CampaignScreen::drawParticles(sf::RenderWindow& window) {
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        float r = m_partRadius[i];
        sf::Uint8 a = static_cast<sf::Uint8>(m_partAlpha[i]);
        m_circleShape.setRadius(r);
        m_circleShape.setOrigin(r, r);
        m_circleShape.setPosition(m_partX[i], m_partY[i]);
        if (i % 3 == 0) {
            m_circleShape.setFillColor(sf::Color(250, 156, 223, a));
        } else if (i % 3 == 1) {
            m_circleShape.setFillColor(sf::Color(245, 200, 90, a));
        } else {
            m_circleShape.setFillColor(sf::Color(160, 180, 255, a));
        }
        m_circleShape.setOutlineThickness(0.0f);
        window.draw(m_circleShape);
    }
}

void CampaignScreen::drawBackButton(sf::RenderWindow& window) {
    if (m_backBtnGlowVA.getVertexCount() > 0) window.draw(m_backBtnGlowVA);
    window.draw(m_backBtnBodyVA);
    window.draw(m_backBtnOutlineVA);
    if (m_fontLoaded) {
        GameFonts::drawGartuxText(window, "< MAIN MENU",
            m_backBtnX + m_backBtnW * 0.5f, m_backBtnY + m_backBtnH * 0.5f,
            GameFonts::scaleFont(13u), sf::Color::White, sf::Text::Bold, m_font, true, true);
    }
}

std::string CampaignScreen::getNodeObjective(int levelId) const {
    if (levelId < 0 || m_gameplayScreen == nullptr) return "";
    LevelManager* lm = m_gameplayScreen->getLevelManager();
    if (lm == nullptr) return "";
    const LevelDefinition* def = lm->getLevelDefById(levelId);
    if (def == nullptr) return "";
    return def->objective;
}

void CampaignScreen::prepareTooltipCache(int nodeIdx) {
    m_cachedTooltipNode = nodeIdx;
    if (!m_fontLoaded || nodeIdx < 0 || nodeIdx >= m_nodeCount) return;

    const MapNode& nd = m_nodes[nodeIdx];
    sf::Color actCol = actAccentColor(nd.act);

    std::string titleStr = (nd.label != nullptr)
        ? std::string(nd.label)
        : ("VAULT NODE " + std::to_string(nd.id));

    std::string actStr = "Act " + std::to_string(nd.act);
    if (nd.levelId == 99)      actStr += " - ENDLESS MODE";
    else if (nd.isBoss)        actStr += " - BOSS";
    else if (nd.implemented)   actStr += " - Playable";
    if (!nd.implemented)       actStr += " (Coming Soon)";

    std::string objStr = nd.implemented ? getNodeObjective(nd.levelId) : "";

    float maxAllowedW = numMin(740.0f, m_windowSize.x - 40.0f);
    if (maxAllowedW < 280.0f) maxAllowedW = 280.0f;

    if (m_tooltipTitle) {
        m_tooltipTitle->setString(titleStr);
        m_tooltipTitle->setFillColor(COL_NEON_PINK);
    }
    if (m_tooltipSub) {
        m_tooltipSub->setString(actStr);
        m_tooltipSub->setFillColor(actCol);
    }

    if (m_tooltipObjective) {
        std::string fitted = objStr;
        unsigned int objSz = GameFonts::scaleFont(11u);
        while (fitted.size() > 12u &&
               GameFonts::measureGartuxText(fitted, objSz, sf::Text::Regular, m_font).x + 36.0f > maxAllowedW) {
            fitted.resize(fitted.size() - 4u);
            fitted += "...";
        }
        m_tooltipObjective->setString(fitted);
        m_tooltipObjective->setFillColor(COL_TEXT_LAVENDER);
    }

    if (m_tooltipClickText) {
        if (!nd.isUnlocked) {
            m_tooltipClickText->setString("LOCKED - CLEAR PREVIOUS VAULT (OR PRESS [U])");
        } else {
            m_tooltipClickText->setString(nd.implemented ? "CLICK TO INFILTRATE" : "CLICK TO INSPECT WING");
        }
    }

    float panW = 300.0f;
    if (m_tooltipTitle) panW = numMax(panW, m_tooltipTitle->getLocalBounds().width + 36.0f);
    if (m_tooltipSub)   panW = numMax(panW, GameFonts::measureGartuxText(actStr, GameFonts::scaleFont(12u), sf::Text::Regular, m_font).x + 36.0f);
    if (m_tooltipClickText) panW = numMax(panW, GameFonts::measureGartuxText(m_tooltipClickText->getString().toAnsiString(), GameFonts::scaleFont(12u), sf::Text::Bold, m_font).x + 36.0f);
    if (!objStr.empty() && m_tooltipObjective) {
        panW = numMax(panW, GameFonts::measureGartuxText(m_tooltipObjective->getString().toAnsiString(), GameFonts::scaleFont(11u), sf::Text::Regular, m_font).x + 36.0f);
    }
    panW = numMin(panW, maxAllowedW);

    float panH = 110.0f;
    if (!objStr.empty()) panH += 28.0f;
    if (nd.isCompleted)  panH += 28.0f;

    m_cachedTooltipW = panW;
    m_cachedTooltipH = panH;

    // Dark indigo glass tooltip with orchid-pink outline (matches Renderer::drawHoverTooltip)
    UIProcedural::buildRoundedRectangle(
        m_tooltipShadowVA, 4.0f, 7.0f, panW, panH, 14.0f,
        sf::Color(3, 5, 12, 150), sf::Color(3, 5, 12, 150), 10);
    UIProcedural::buildRoundedRectangle(
        m_tooltipBodyVA, 0.0f, 0.0f, panW, panH, 14.0f,
        sf::Color(20, 24, 48, 238), sf::Color(26, 28, 56, 242), 10);
    UIProcedural::buildRoundedRectangleOutline(
        m_tooltipOutlineVA, 0.0f, 0.0f, panW, panH, 14.0f, 1.5f,
        sf::Color(250, 156, 223, 215), sf::Color(245, 200, 90, 175), 10);
}

void CampaignScreen::drawTooltip(sf::RenderWindow& window, int nodeIdx, sf::Vector2f screenPos) {
    if (!m_fontLoaded || nodeIdx < 0 || nodeIdx >= m_nodeCount) return;
    if (m_cachedTooltipNode != nodeIdx) {
        prepareTooltipCache(nodeIdx);
    }

    const MapNode& nd = m_nodes[nodeIdx];
    float panW = m_cachedTooltipW;
    float panH = m_cachedTooltipH;

    float panX = screenPos.x + 24.0f;
    if (panX + panW > m_windowSize.x - 12.0f) {
        panX = screenPos.x - panW - 24.0f;
    }
    panX = numClampF(panX, 12.0f, m_windowSize.x - panW - 12.0f);
    float panY = numClampF(screenPos.y - 18.0f, 114.0f, m_windowSize.y - panH - 14.0f);

    sf::RenderStates states;
    states.transform.translate(panX, panY);
    window.draw(m_tooltipShadowVA, states);
    window.draw(m_tooltipBodyVA, states);
    window.draw(m_tooltipOutlineVA, states);

    float curY = panY + 12.0f;
    if (m_tooltipTitle) {
        m_tooltipTitle->setPosition(panX + 16.0f, curY);
        window.draw(*m_tooltipTitle);
        curY += 28.0f;
    }

    if (m_tooltipSub) {
        GameFonts::drawGartuxText(window, m_tooltipSub->getString().toAnsiString(),
            panX + 16.0f, curY, GameFonts::scaleFont(12u),
            m_tooltipSub->getFillColor(), sf::Text::Regular, m_font, false, false);
        curY += 22.0f;
    }

    if (nd.implemented && m_tooltipObjective && !m_tooltipObjective->getString().isEmpty()) {
        GameFonts::drawGartuxText(window, m_tooltipObjective->getString().toAnsiString(),
            panX + 16.0f, curY, GameFonts::scaleFont(11u),
            m_tooltipObjective->getFillColor(), sf::Text::Regular, m_font, false, false);
        curY += 26.0f;
    }

    if (nd.isCompleted) {
        for (int s = 0; s < 3; ++s) {
            drawStar(window, panX + 26.0f + s * 26.0f, curY + 10.0f, 8.5f, s < nd.bestStars);
        }
        curY += 28.0f;
    }

    if (m_tooltipClickText) {
        float pulse = (std::sin(m_animTime * 3.0f) + 1.0f) * 0.5f;
        sf::Uint8 ca = static_cast<sf::Uint8>(180.0f + 65.0f * pulse);
        sf::Color baseClick = !nd.isUnlocked
            ? sf::Color(245, 110, 120, ca)
            : (nd.implemented ? sf::Color(75, 225, 135, ca) : sf::Color(245, 200, 90, ca));
        GameFonts::drawGartuxText(window, m_tooltipClickText->getString().toAnsiString(),
            panX + 16.0f, curY + 2.0f, GameFonts::scaleFont(12u),
            baseClick, sf::Text::Bold, m_font, false, false);
    }
}

// ---------------------------------------------------------------------------
// handleEvent — SFML 2 API
// ---------------------------------------------------------------------------
void CampaignScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    auto updateHoverAtPixel = [&](int px, int py) {
        sf::Vector2f defPos = window.mapPixelToCoords(sf::Vector2i(px, py), window.getDefaultView());
        m_mouseScreenPos = defPos;

        bool nowBackHovered = UIProcedural::isPointInPill(
            defPos.x, defPos.y, m_backBtnX, m_backBtnY, m_backBtnW, m_backBtnH, m_backBtnH * 0.5f);
        if (nowBackHovered != m_backBtnHovered) {
            m_backBtnHovered = nowBackHovered;
            rebuildBackButton();
        }

        sf::Vector2f wc = window.mapPixelToCoords(sf::Vector2i(px, py), m_mapView);
        m_hoveredNode = -1;
        if (defPos.y >= 98.0f) {
            for (int i = 0; i < m_nodeCount; ++i) {
                float dx = wc.x - (float)m_nodes[i].x;
                float dy = wc.y - (float)m_nodes[i].y;
                float hitR = m_nodes[i].isBoss ? 28.0f : 25.0f;
                if (dx * dx + dy * dy <= hitR * hitR) {
                    m_hoveredNode = i;
                    break;
                }
            }
        }
    };

    if (event.type == sf::Event::MouseMoved) {
        updateHoverAtPixel(event.mouseMove.x, event.mouseMove.y);

        if (m_isDragging) {
            int dx = event.mouseMove.x - m_dragStart.x;
            int dy = event.mouseMove.y - m_dragStart.y;
            if (numAbs((float)dx) > 4 || numAbs((float)dy) > 4) m_dragMoved = true;
            if (m_dragMoved) {
                float halfH = m_mapView.getSize().y * 0.5f;
                float worldScaleY = (m_windowSize.y > 1.0f) ? (m_mapView.getSize().y / m_windowSize.y) : 1.0f;
                float newCY = numClampF(m_viewCenterAtDragStart.y - (float)dy * worldScaleY, halfH, MAP_HEIGHT - halfH);
                float newCX = m_viewCenterAtDragStart.x;
                m_mapView.setCenter(newCX, newCY);
                updateHoverAtPixel(event.mouseMove.x, event.mouseMove.y);
            }
        }
    }
    else if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            updateHoverAtPixel(event.mouseButton.x, event.mouseButton.y);
            m_isDragging = true;
            m_dragStart = sf::Vector2i(event.mouseButton.x, event.mouseButton.y);
            m_viewCenterAtDragStart = m_mapView.getCenter();
            m_dragMoved = false;
        }
    }
    else if (event.type == sf::Event::MouseButtonReleased) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            updateHoverAtPixel(event.mouseButton.x, event.mouseButton.y);
            bool onBackBtn = UIProcedural::isPointInPill(
                m_mouseScreenPos.x, m_mouseScreenPos.y,
                m_backBtnX, m_backBtnY, m_backBtnW, m_backBtnH, m_backBtnH * 0.5f);

            if (!m_dragMoved) {
                if (onBackBtn) {
                    m_returnToMenu = true;
                    m_nextScreen = ScreenID::MAIN_MENU;
                    cout << "[CampaignScreen] Back button clicked." << endl;
                }
                else if (m_hoveredNode >= 0 && m_hoveredNode < m_nodeCount) {
                    m_selectedNodeIdx = m_hoveredNode;
                    const MapNode& nd = m_nodes[m_hoveredNode];
                    if (!nd.isUnlocked) {
                        cout << "[CampaignScreen] Node " << nd.id << " (" << nd.label
                             << ") is locked. Complete previous level or press [U] to unlock all." << endl;
                    }
                    else if (nd.implemented) {
                        m_selectedLevel = nd.levelId;
                        cout << "[CampaignScreen] Starting Act " << nd.act
                             << " levelId=" << nd.levelId << " (" << nd.label << ")" << endl;
                        if (m_gameplayScreen != nullptr) {
                            m_gameplayScreen->startCampaignLevel(nd.levelId);
                        }
                        m_nextScreen = ScreenID::GAMEPLAY;
                    }
                    else {
                        cout << "[CampaignScreen] Unimplemented Act " << nd.act
                             << " (" << nd.label << ") clicked." << endl;
                        if (m_notImplScreen != nullptr) {
                            m_notImplScreen->setNotImplemented(nd.act, nd.label);
                        }
                        m_nextScreen = ScreenID::NOT_IMPLEMENTED;
                    }
                }
            }
            m_isDragging = false;
        }
    }
    else if (event.type == sf::Event::MouseWheelScrolled) {
        float halfH = m_mapView.getSize().y * 0.5f;
        sf::Vector2f c = m_mapView.getCenter();
        float newCY = numClampF(c.y - event.mouseWheelScroll.delta * 60.0f, halfH, MAP_HEIGHT - halfH);
        m_mapView.setCenter(c.x, newCY);
        updateHoverAtPixel(event.mouseWheelScroll.x, event.mouseWheelScroll.y);
    }
    else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Escape) {
            m_returnToMenu = true;
            m_nextScreen = ScreenID::MAIN_MENU;
            cout << "[CampaignScreen] Escape pressed." << endl;
        }
        else if (event.key.code == sf::Keyboard::U) {
            GameSettings::get().unlockAllLevels = !GameSettings::get().unlockAllLevels;
            GameSettings::get().save();
            reloadSaveProgress();
            cout << "[CampaignScreen] Unlock All Levels toggled: "
                 << (GameSettings::get().unlockAllLevels ? "ON" : "OFF") << endl;
        }
    }
}

int CampaignScreen::getNextScreen() const {
    if (m_nextScreen != ScreenID::NONE) return m_nextScreen;
    if (m_returnToMenu) return ScreenID::MAIN_MENU;
    return ScreenID::NONE;
}

void CampaignScreen::resetNextScreen() {
    m_returnToMenu = false;
    m_nextScreen = ScreenID::NONE;
}

void CampaignScreen::onEnter() {
    m_returnToMenu = false;
    m_nextScreen = ScreenID::NONE;
    m_hoveredNode = -1;
    m_cachedTooltipNode = -2;
    if (m_backBtnHovered) {
        m_backBtnHovered = false;
        rebuildBackButton();
    }
    m_isDragging = false;
    m_dragMoved = false;
    m_selectedLevel = -1;
    m_animTime = 0.0f;
    for (int i = 0; i < m_nodeCount; ++i) {
        m_nodeHoverScale[i] = 1.0f;
    }
    loadProgress();
    buildPaths();
    float halfH = m_mapView.getSize().y * 0.5f;
    float startCY = numClampF(MAP_HEIGHT - halfH, halfH, MAP_HEIGHT - halfH);
    m_mapView.setCenter(m_mapView.getSize().x * 0.5f, startCY);
}

// ---------------------------------------------------------------------------
// draw
// ---------------------------------------------------------------------------
void CampaignScreen::draw(sf::RenderWindow& window) {
    // 1. Resize check
    sf::Vector2u curSize = window.getSize();
    if (numAbs((float)curSize.x - m_windowSize.x) > 1.0f ||
        numAbs((float)curSize.y - m_windowSize.y) > 1.0f) {
        updateLayout((float)curSize.x, (float)curSize.y);
    }

    // 2. Fallback dark gradient base
    window.setView(window.getDefaultView());
    window.draw(m_bgGradVA);

    // 3. Map view — world-space drawing with campaignmap_bg.jpeg background
    window.setView(m_mapView);

    if (m_hasBgTexture && m_bgSprite) {
        float driftX = std::sin(m_animTime * 0.20f) * 5.0f;
        float driftY = std::cos(m_animTime * 0.16f) * 4.0f;
        // Overscaled by 1.025x -> centered at (-16.0, -30.0) + subtle parallax drift
        m_bgSprite->setPosition(-16.0f + driftX, -30.0f + driftY);
        window.draw(*m_bgSprite);
    }
    window.draw(m_mapTint);

    // 4. Translucent glass Act region panels (behind paths & nodes)
    drawRegions(window);

    // 5. Dashed glowing roads, Act 3 chevrons & slow travelling pulses
    drawPaths(window);

    // 6. Vault-token nodes, radial gradients, icons, labels & thief
    drawNodes(window);

    // 7. Restore default view — CRITICAL
    window.setView(window.getDefaultView());

    // 8. Soft radial vignette focusing attention on the map
    window.draw(m_vignetteSprite);

    // 9. Ambient floating particles (screen space)
    drawParticles(window);

    // 10. Stylized header bar + title + decorative diamond divider + subtitle
    window.draw(m_headerBgVA);
    window.draw(m_dividerVA);
    window.draw(m_dividerDiamond);

    if (m_fontLoaded) {
        if (m_titleShadowText) window.draw(*m_titleShadowText);
        if (m_titleText)       window.draw(*m_titleText);
        if (m_subtitleText)    window.draw(*m_subtitleText);
    }

    // 11. Styled rounded Back button
    drawBackButton(window);

    // 12. Bottom instruction (GartuxGrid letters + clean punctuation fallback)
    if (m_fontLoaded && m_instructionText) {
        GameFonts::drawGartuxText(window, m_instructionText->getString().toAnsiString(),
            m_windowSize.x * 0.5f, m_windowSize.y - 34.0f,
            GameFonts::scaleFont(13u), m_instructionText->getFillColor(),
            sf::Text::Regular, m_font, true, false);
    }

    // 13. Hover tooltip near cursor (screen coords)
    if (m_hoveredNode >= 0 && m_hoveredNode < m_nodeCount) {
        drawTooltip(window, m_hoveredNode, m_mouseScreenPos);
    }

    // Returns with default view active — ScreenManager can draw fade on top
}
