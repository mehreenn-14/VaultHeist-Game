// FROZEN — do not modify layout. See instruction manual Part 1A.
#include "CampaignScreen.h"
#include "GameplayScreen.h"
#include "PlaceholderScreen.h"
#include "SaveManager.h"
#include "GameFonts.h"
#include <iostream>
#include <fstream>
#include <cmath>
#include <string>

using namespace std;

// ---------------------------------------------------------------------------
// Anonymous-namespace utilities
// ---------------------------------------------------------------------------
namespace {
    inline float numMin(float a, float b) { return (a < b) ? a : b; }
    inline float numMax(float a, float b) { return (a > b) ? a : b; }
    inline float numAbs(float a)          { return (a < 0.0f) ? -a : a; }
    inline float numClampF(float v, float lo, float hi) {
        if (v < lo) return lo; if (v > hi) return hi; return v;
    }
    inline bool fileExists(const std::string& path) {
        std::ifstream f(path.c_str());
        return f.good();
    }
    // Simple LCG for particle initialisation (avoids <cstdlib>)
    static unsigned int s_lcg = 1234567u;
    inline unsigned int lcgNext()                { s_lcg = s_lcg * 1664525u + 1013904223u; return s_lcg; }
    inline float        lcgF(float lo, float hi) { return lo + (lcgNext() % 10000) / 10000.0f * (hi - lo); }

    const float PI = 3.14159265358979323846f;
}

// ---------------------------------------------------------------------------
// Constructor / destructor
// ---------------------------------------------------------------------------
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
    , m_thiefNodeIdx(9)
    , m_pathCount(0)
    , m_backBtnX(0.0f), m_backBtnY(0.0f), m_backBtnW(130.0f), m_backBtnH(38.0f)
    , m_backBtnHovered(false)
    , m_titleText(nullptr), m_subtitleText(nullptr), m_instructionText(nullptr)
    , m_backBtnText(nullptr)
    , m_tooltipTitle(nullptr), m_tooltipSub(nullptr), m_tooltipClickText(nullptr)
{
    m_solidBackground.setFillColor(sf::Color(10, 13, 28));
    m_dimOverlay.setFillColor(sf::Color(0, 0, 0, 0));
    m_mapTint.setFillColor(sf::Color(10, 13, 28, 100));
    m_mapTint.setSize(sf::Vector2f(1280.0f, MAP_HEIGHT));
    m_mapTint.setPosition(0.0f, 0.0f);

    initMap();
    loadProgress();
    initParticles();
    loadFont("");
    loadBackground("campaignmap_bg.jpeg");
    updateLayout(m_windowSize.x, m_windowSize.y);
    buildPaths();
}

CampaignScreen::~CampaignScreen() {
    destroyTexts();
    delete m_bgSprite;
}

void CampaignScreen::setGameplayScreen(GameplayScreen* gpScreen) {
    m_gameplayScreen = gpScreen;
}

void CampaignScreen::setNotImplementedScreen(PlaceholderScreen* niScreen) {
    m_notImplScreen = niScreen;
}

int CampaignScreen::getSelectedLevel() const {
    return m_selectedLevel;
}

void CampaignScreen::destroyTexts() {
    delete m_titleText;        m_titleText        = nullptr;
    delete m_subtitleText;     m_subtitleText      = nullptr;
    delete m_instructionText;  m_instructionText   = nullptr;
    delete m_backBtnText;      m_backBtnText       = nullptr;
    delete m_tooltipTitle;     m_tooltipTitle      = nullptr;
    delete m_tooltipSub;       m_tooltipSub        = nullptr;
    delete m_tooltipClickText; m_tooltipClickText  = nullptr;
}

// ---------------------------------------------------------------------------
// FROZEN — do not modify layout. See instruction manual Part 1A.
// initMap — 15 original hardcoded nodes + Endless (Act 3) + Act 4
// All nodes are forced unlocked (no padlocks, no greyed-out nodes).
// ---------------------------------------------------------------------------
void CampaignScreen::initMap() {
    // Act 1 (original coordinates, unimplemented -> NOT_IMPLEMENTED screen)
    m_nodes[0]  = {1,  640, 2200, ACT_1, -1, CAMPAIGN[0].label, false, true, false, false, 0, {1,  2}};
    m_nodes[1]  = {2,  370, 1990, ACT_1, -1, CAMPAIGN[0].label, false, true, false, false, 0, {3, -1}};
    m_nodes[2]  = {3,  830, 1950, ACT_1, -1, CAMPAIGN[0].label, false, true, false, false, 0, {3, -1}};
    m_nodes[3]  = {4,  575, 1780, ACT_1, -1, CAMPAIGN[0].label, false, true, false, false, 0, {4, -1}};
    m_nodes[4]  = {5,  640, 1610, ACT_1, -1, CAMPAIGN[0].label, false, true, false, true,  0, {5,  6}};

    // Act 2 (original coordinates, unimplemented -> NOT_IMPLEMENTED screen)
    m_nodes[5]  = {6,  340, 1420, ACT_2, -1, CAMPAIGN[1].label, false, true, false, false, 0, {7, -1}};
    m_nodes[6]  = {7,  760, 1375, ACT_2, -1, CAMPAIGN[1].label, false, true, false, false, 0, {7, -1}};
    m_nodes[7]  = {8,  540, 1210, ACT_2, -1, CAMPAIGN[1].label, false, true, false, false, 0, {8, -1}};
    m_nodes[8]  = {9,  640, 1040, ACT_2, -1, CAMPAIGN[1].label, false, true, false, true,  0, {9, 10}};

    // Act 3 — 7 levels in exact order: 3.1, 3.2, 3.3, 3.4, 3.4B, 3.5, ENDLESS
    m_nodes[9]  = {10, 355,  855, ACT_3, CAMPAIGN[2].levelId, CAMPAIGN[2].label, true, true, false, false, 0, {11, -1}};
    m_nodes[10] = {11, 760,  815, ACT_3, CAMPAIGN[3].levelId, CAMPAIGN[3].label, true, true, false, false, 0, {11, -1}};
    m_nodes[11] = {12, 540,  660, ACT_3, CAMPAIGN[4].levelId, CAMPAIGN[4].label, true, true, false, false, 0, {12, 13}};
    m_nodes[12] = {13, 335,  495, ACT_3, CAMPAIGN[5].levelId, CAMPAIGN[5].label, true, true, false, false, 0, {14, -1}};
    m_nodes[13] = {14, 760,  475, ACT_3, CAMPAIGN[6].levelId, CAMPAIGN[6].label, true, true, false, false, 0, {14, -1}};
    m_nodes[14] = {15, 640,  285, ACT_3, CAMPAIGN[7].levelId, CAMPAIGN[7].label, true, true, false, true,  0, {15, -1}};
    m_nodes[15] = {99, 390,  185, ACT_3, CAMPAIGN[8].levelId, CAMPAIGN[8].label, true, true, false, false, 0, {16, -1}};

    // Act 4 (unimplemented -> NOT_IMPLEMENTED screen)
    m_nodes[16] = {16, 840,  160, ACT_4, -1, CAMPAIGN[9].label, false, true, false, true,  0, {-1, -1}};

    m_nodeCount = 17;

    // Place thief on the first uncompleted Act 3 node (3.1 initially)
    m_thiefNodeIdx = 9;
}

void CampaignScreen::loadProgress() {
    SaveManager sm;
    GameSaveData data;
    AVLTree dummy;
    if (sm.loadGame("vault_save.dat", data, dummy)) {
        for (int i = 0; i < m_nodeCount; ++i) {
            if (m_nodes[i].implemented) {
                int slot = (m_nodes[i].levelId == 99) ? 16 : m_nodes[i].levelId;
                if (slot >= 0 && slot < MAX_CAMPAIGN_LEVELS && data.stars[slot] > 0) {
                    m_nodes[i].bestStars = data.stars[slot];
                    m_nodes[i].isCompleted = true;
                }
            }
            m_nodes[i].isUnlocked = true;
        }
    }

    // Thief sits on first uncompleted implemented Act 3 node (or ENDLESS if all done)
    m_thiefNodeIdx = 9;
    for (int i = 0; i < m_nodeCount; ++i) {
        if (m_nodes[i].implemented && !m_nodes[i].isCompleted) {
            m_thiefNodeIdx = i;
            break;
        }
    }
}

void CampaignScreen::recordLevelCompletion(int levelId, int stars, int score) {
    for (int i = 0; i < m_nodeCount; ++i) {
        if (m_nodes[i].implemented && m_nodes[i].levelId == levelId) {
            m_nodes[i].isCompleted = true;
            if (stars > m_nodes[i].bestStars) {
                m_nodes[i].bestStars = stars;
            }
        }
        m_nodes[i].isUnlocked = true;
    }

    SaveManager sm;
    GameSaveData data;
    AVLTree dummy;
    sm.loadGame("vault_save.dat", data, dummy);

    int slot = (levelId == 99) ? 16 : levelId;
    if (slot >= 0 && slot < MAX_CAMPAIGN_LEVELS) {
        if (stars > data.stars[slot]) data.stars[slot] = stars;
        if (score > data.bestScores[slot]) data.bestScores[slot] = score;
    }
    if (levelId == 99 && score > data.endlessBestScore) {
        data.endlessBestScore = score;
    }
    sm.saveGame("vault_save.dat", data, dummy);

    m_thiefNodeIdx = 9;
    for (int i = 0; i < m_nodeCount; ++i) {
        if (m_nodes[i].implemented && !m_nodes[i].isCompleted) {
            m_thiefNodeIdx = i;
            break;
        }
    }
    buildPaths();
}

// ---------------------------------------------------------------------------
// initParticles
// ---------------------------------------------------------------------------
void CampaignScreen::initParticles() {
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        m_partX[i]         = lcgF(0.0f, m_windowSize.x);
        m_partY[i]         = lcgF(0.0f, m_windowSize.y);
        m_partSpeedY[i]    = lcgF(-25.0f, -8.0f);
        m_partSwaySpeed[i] = lcgF(0.3f, 1.2f);
        m_partRadius[i]    = lcgF(1.0f, 3.5f);
        m_partAlpha[i]     = lcgF(30.0f, 110.0f);
    }
}

// ---------------------------------------------------------------------------
// Font / Background loading
// ---------------------------------------------------------------------------
bool CampaignScreen::loadFont(const std::string& fontPath) {
    if (!fontPath.empty() && fileExists(fontPath) && m_font.loadFromFile(fontPath))
        m_fontLoaded = true;

    if (!m_fontLoaded) {
        const char* fallbacks[] = {
            "assets/Fonts/SuperShiny-0v0rG.ttf", "SuperShiny-0v0rG.ttf",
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

    // Explanation / simple text uses the shared second font, slightly larger.
    const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
    const sf::Font& body = (bodyFont != nullptr) ? *bodyFont : m_font;

    m_titleText = new sf::Text("CAMPAIGN MAP", m_font, GameFonts::scaleFont(34));
    m_titleText->setStyle(sf::Text::Bold);
    m_titleText->setFillColor(sf::Color(250, 156, 223));

    m_subtitleText = new sf::Text("DATA VAULT INFILTRATION NODES", body, GameFonts::scaleFont(15));
    m_subtitleText->setFillColor(sf::Color(170, 190, 230, 210));

    m_instructionText = new sf::Text("Scroll to explore map. Click a node to infiltrate. ESC to return.", body, GameFonts::scaleFont(15));
    m_instructionText->setFillColor(sf::Color(200, 215, 245, 190));

    m_backBtnText = new sf::Text("< MAIN MENU", body, GameFonts::scaleFont(14));
    m_backBtnText->setStyle(sf::Text::Bold);
    m_backBtnText->setFillColor(sf::Color::White);

    m_tooltipTitle = new sf::Text("", body, GameFonts::scaleFont(18));
    m_tooltipTitle->setStyle(sf::Text::Bold);
    m_tooltipTitle->setFillColor(sf::Color(250, 156, 223));

    m_tooltipSub = new sf::Text("", body, GameFonts::scaleFont(15));
    m_tooltipSub->setFillColor(sf::Color(185, 200, 240, 220));

    m_tooltipClickText = new sf::Text("CLICK TO INFILTRATE", body, GameFonts::scaleFont(13));
    m_tooltipClickText->setStyle(sf::Text::Bold);
    m_tooltipClickText->setFillColor(sf::Color(140, 230, 160, 230));

    updateLayout(m_windowSize.x, m_windowSize.y);
    return true;
}

bool CampaignScreen::loadBackground(const std::string& texturePath) {
    std::string candidates[2] = { texturePath, "assets/Backgrounds/" + texturePath };
    for (int i = 0; i < 2; ++i) {
        if (fileExists(candidates[i]) && m_bgTexture.loadFromFile(candidates[i])) {
            m_bgTexture.setSmooth(true);
            delete m_bgSprite;
            m_bgSprite = new sf::Sprite(m_bgTexture);
            m_hasBgTexture = true;
            sf::Vector2u texSize = m_bgTexture.getSize();
            if (texSize.x > 0 && texSize.y > 0) {
                m_bgSprite->setScale(
                    1280.0f / (float)texSize.x,
                    MAP_HEIGHT / (float)texSize.y
                );
            }
            cout << "[CampaignScreen] Loaded bg: " << candidates[i] << endl;
            return true;
        }
    }
    cerr << "[CampaignScreen] Warning: background '" << texturePath << "' not found." << endl;
    m_hasBgTexture = false;
    return false;
}

// ---------------------------------------------------------------------------
// updateLayout
// ---------------------------------------------------------------------------
void CampaignScreen::updateLayout(float winW, float winH) {
    m_windowSize = sf::Vector2f(winW, winH);

    m_solidBackground.setSize(sf::Vector2f(winW, winH));
    m_solidBackground.setPosition(0.0f, 0.0f);
    m_dimOverlay.setSize(sf::Vector2f(winW, winH));
    m_dimOverlay.setPosition(0.0f, 0.0f);

    // Map view: frozen 1280-wide world scaled proportionally to the viewport (no map layout changes)
    float viewW = 1280.0f;
    float viewH = (winW > 1.0f) ? (viewW * (winH / winW)) : 720.0f;
    float halfH = viewH * 0.5f;
    float initialCY = numClampF(MAP_HEIGHT - halfH, halfH, MAP_HEIGHT - halfH);
    m_mapView.setSize(viewW, viewH);
    m_mapView.setCenter(viewW * 0.5f, initialCY);

    // Back button — top-left
    m_backBtnX = 24.0f;
    m_backBtnY = 22.0f;
    m_backBtnW = 165.0f;
    m_backBtnH = 46.0f;

    if (m_fontLoaded && m_titleText) {
        sf::FloatRect tb = m_titleText->getLocalBounds();
        m_titleText->setOrigin(tb.left + tb.width * 0.5f, tb.top);
        m_titleText->setPosition(winW * 0.5f, 16.0f);

        if (m_subtitleText) {
            sf::FloatRect sb = m_subtitleText->getLocalBounds();
            m_subtitleText->setOrigin(sb.left + sb.width * 0.5f, sb.top);
            m_subtitleText->setPosition(winW * 0.5f, 68.0f);
        }

        if (m_instructionText) {
            sf::FloatRect ib = m_instructionText->getLocalBounds();
            m_instructionText->setOrigin(ib.left + ib.width * 0.5f, 0.0f);
            m_instructionText->setPosition(winW * 0.5f, winH - 38.0f);
        }

        if (m_backBtnText) {
            sf::FloatRect bb = m_backBtnText->getLocalBounds();
            m_backBtnText->setOrigin(bb.left + bb.width * 0.5f, bb.top + bb.height * 0.5f);
            m_backBtnText->setPosition(m_backBtnX + m_backBtnW * 0.5f, m_backBtnY + m_backBtnH * 0.5f);
        }
    }
}

// ---------------------------------------------------------------------------
// buildBezierStrip — quadratic Bezier as TriangleStrip
// ---------------------------------------------------------------------------
void CampaignScreen::buildBezierStrip(sf::VertexArray& va, sf::Vector2f p0, sf::Vector2f p2,
                                       float ctrlOffset, float thickness, sf::Color color) {
    sf::Vector2f mid((p0.x + p2.x) * 0.5f, (p0.y + p2.y) * 0.5f);
    sf::Vector2f dir(p2.x - p0.x, p2.y - p0.y);
    float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    sf::Vector2f perp(0.0f, 0.0f);
    if (len > 0.001f) perp = sf::Vector2f(-dir.y / len, dir.x / len);
    sf::Vector2f p1(mid.x + perp.x * ctrlOffset, mid.y + perp.y * ctrlOffset);

    const int SEGS = 24;
    va.clear();
    va.setPrimitiveType(sf::TriangleStrip);

    for (int i = 0; i <= SEGS; ++i) {
        float t = static_cast<float>(i) / SEGS;
        float u = 1.0f - t;
        sf::Vector2f pt(
            u * u * p0.x + 2.0f * u * t * p1.x + t * t * p2.x,
            u * u * p0.y + 2.0f * u * t * p1.y + t * t * p2.y
        );
        sf::Vector2f tang(
            2.0f * u * (p1.x - p0.x) + 2.0f * t * (p2.x - p1.x),
            2.0f * u * (p1.y - p0.y) + 2.0f * t * (p2.y - p1.y)
        );
        float tLen = std::sqrt(tang.x * tang.x + tang.y * tang.y);
        sf::Vector2f n(0.0f, 0.0f);
        if (tLen > 0.001f) n = sf::Vector2f(-tang.y / tLen, tang.x / tLen);

        float half = thickness * 0.5f;
        va.append(sf::Vertex(sf::Vector2f(pt.x + n.x * half, pt.y + n.y * half), color));
        va.append(sf::Vertex(sf::Vector2f(pt.x - n.x * half, pt.y - n.y * half), color));
    }
}

// ---------------------------------------------------------------------------
// buildPaths
// ---------------------------------------------------------------------------
void CampaignScreen::buildPaths() {
    m_pathCount = 0;
    int pathIdx = 0;
    for (int i = 0; i < m_nodeCount && pathIdx < MAX_PATHS; ++i) {
        for (int slot = 0; slot < 2 && pathIdx < MAX_PATHS; ++slot) {
            int j = m_nodes[i].connectsTo[slot];
            if (j < 0 || j >= m_nodeCount) continue;

            sf::Vector2f p0((float)m_nodes[i].x, (float)m_nodes[i].y);
            sf::Vector2f p2((float)m_nodes[j].x, (float)m_nodes[j].y);

            bool goldPath = m_nodes[i].isCompleted &&
                            (m_nodes[j].isCompleted || m_nodes[j].isUnlocked);

            float ctrlOff = (pathIdx % 2 == 0) ? 55.0f : -55.0f;

            if (goldPath) {
                sf::Color gold(245, 166, 35, 200);
                sf::Color glow(255, 215, 0, 45);
                buildBezierStrip(m_pathVA[pathIdx],     p0, p2, ctrlOff, 8.0f,  gold);
                buildBezierStrip(m_pathGlowVA[pathIdx], p0, p2, ctrlOff, 22.0f, glow);
            }
            else {
                sf::Color grey(58, 64, 96, 100);
                buildBezierStrip(m_pathVA[pathIdx], p0, p2, ctrlOff, 8.0f, grey);
                m_pathGlowVA[pathIdx].clear();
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

    float winW = m_windowSize.x;
    float winH = m_windowSize.y;
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        m_partY[i] += m_partSpeedY[i] * dt;
        m_partX[i] += std::sin(m_animTime * m_partSwaySpeed[i] + (float)i) * 0.4f;
        if (m_partY[i] < -10.0f) {
            m_partY[i] = winH + 5.0f;
            m_partX[i] = lcgF(0.0f, winW);
        }
    }
}

// ---------------------------------------------------------------------------
// drawStar
// ---------------------------------------------------------------------------
void CampaignScreen::drawStar(sf::RenderWindow& window, float cx, float cy, float R, bool filled) {
    m_convexShape.setPointCount(10);
    for (int k = 0; k < 10; ++k) {
        float a = -PI * 0.5f + k * (PI / 5.0f);
        float r = (k % 2 == 0) ? R : R * 0.382f;
        m_convexShape.setPoint(k, sf::Vector2f(std::cos(a) * r, std::sin(a) * r));
    }
    m_convexShape.setPosition(cx, cy);
    if (filled) {
        m_convexShape.setFillColor(sf::Color(255, 200, 40, 230));
        m_convexShape.setOutlineColor(sf::Color(255, 165, 0, 200));
    }
    else {
        m_convexShape.setFillColor(sf::Color(60, 65, 100, 180));
        m_convexShape.setOutlineColor(sf::Color(120, 130, 170, 160));
    }
    m_convexShape.setOutlineThickness(1.0f);
    window.draw(m_convexShape);
}

// ---------------------------------------------------------------------------
// drawPadlock (unused — all nodes are unlocked per Part 1A.2)
// ---------------------------------------------------------------------------
void CampaignScreen::drawPadlock(sf::RenderWindow& window, float cx, float cy) {
    m_rectShape.setSize(sf::Vector2f(14.0f, 11.0f));
    m_rectShape.setOrigin(7.0f, 0.0f);
    m_rectShape.setPosition(cx, cy - 2.0f);
    m_rectShape.setFillColor(sf::Color(100, 108, 150, 200));
    m_rectShape.setOutlineColor(sf::Color(160, 170, 210, 180));
    m_rectShape.setOutlineThickness(1.0f);
    window.draw(m_rectShape);

    m_circleShape.setRadius(6.0f);
    m_circleShape.setOrigin(6.0f, 6.0f);
    m_circleShape.setPosition(cx, cy - 2.0f);
    m_circleShape.setFillColor(sf::Color::Transparent);
    m_circleShape.setOutlineColor(sf::Color(160, 170, 210, 180));
    m_circleShape.setOutlineThickness(2.0f);
    window.draw(m_circleShape);
}

// ---------------------------------------------------------------------------
// drawThief
// ---------------------------------------------------------------------------
void CampaignScreen::drawThief(sf::RenderWindow& window, float x, float y) {
    m_convexShape.setPointCount(5);
    m_convexShape.setPoint(0, sf::Vector2f(0.0f,  -6.0f));
    m_convexShape.setPoint(1, sf::Vector2f(16.0f,  8.0f));
    m_convexShape.setPoint(2, sf::Vector2f(10.0f, 24.0f));
    m_convexShape.setPoint(3, sf::Vector2f(-10.0f, 24.0f));
    m_convexShape.setPoint(4, sf::Vector2f(-16.0f,  8.0f));
    m_convexShape.setPosition(x, y);
    m_convexShape.setFillColor(sf::Color(40, 25, 70, 220));
    m_convexShape.setOutlineColor(sf::Color(140, 66, 157, 180));
    m_convexShape.setOutlineThickness(1.5f);
    window.draw(m_convexShape);

    m_circleShape.setRadius(13.0f);
    m_circleShape.setOrigin(13.0f, 13.0f);
    m_circleShape.setPosition(x, y - 10.0f);
    m_circleShape.setFillColor(sf::Color(55, 35, 90, 240));
    m_circleShape.setOutlineColor(sf::Color(180, 100, 210, 200));
    m_circleShape.setOutlineThickness(1.5f);
    window.draw(m_circleShape);

    for (int e = 0; e < 2; ++e) {
        float ex = x + (e == 0 ? -4.5f : 4.5f);
        float ey = y - 11.0f;
        m_circleShape.setRadius(2.2f);
        m_circleShape.setOrigin(2.2f, 2.2f);
        m_circleShape.setPosition(ex, ey);
        m_circleShape.setFillColor(sf::Color(140, 230, 160, 230));
        m_circleShape.setOutlineThickness(0.0f);
        window.draw(m_circleShape);
    }
}

// ---------------------------------------------------------------------------
// drawNodes (all nodes forced unlocked — zero padlocks, zero greyed nodes)
// ---------------------------------------------------------------------------
void CampaignScreen::drawNodes(sf::RenderWindow& window) {
    for (int i = 0; i < m_nodeCount; ++i) {
        const MapNode& nd = m_nodes[i];
        float cx = (float)nd.x;
        float cy = (float)nd.y;
        bool hovered = (m_hoveredNode == i);

        if (nd.isBoss) {
            float R = hovered ? 24.0f : 20.0f;
            m_convexShape.setPointCount(4);
            m_convexShape.setPoint(0, sf::Vector2f(0.0f, -R));
            m_convexShape.setPoint(1, sf::Vector2f(R,  0.0f));
            m_convexShape.setPoint(2, sf::Vector2f(0.0f,  R));
            m_convexShape.setPoint(3, sf::Vector2f(-R, 0.0f));
            m_convexShape.setPosition(cx, cy);

            if (nd.isCompleted) {
                m_convexShape.setFillColor(sf::Color(200, 155, 10, 230));
                m_convexShape.setOutlineColor(sf::Color(255, 220, 60, 240));
            }
            else {
                float pulse = (std::sin(m_animTime * 3.0f) + 1.0f) * 0.5f;
                sf::Uint8 a = static_cast<sf::Uint8>(170 + 60 * pulse);
                m_convexShape.setFillColor(sf::Color(160, 60, 180, a));
                m_convexShape.setOutlineColor(sf::Color(240, 150, 255, 220));
            }
            m_convexShape.setOutlineThickness(2.0f);
            window.draw(m_convexShape);
        }
        else {
            float R = hovered ? 20.0f : 17.0f;

            if (!nd.isCompleted) {
                float pulse = (std::sin(m_animTime * 2.5f + (float)i) + 1.0f) * 0.5f;
                float glowR = R + 8.0f + 4.0f * pulse;
                sf::Uint8 ga = static_cast<sf::Uint8>(35 + 25 * pulse);
                m_glowShape.setRadius(glowR);
                m_glowShape.setOrigin(glowR, glowR);
                m_glowShape.setPosition(cx, cy);
                m_glowShape.setFillColor(sf::Color(140, 100, 220, ga));
                m_glowShape.setOutlineThickness(0.0f);
                window.draw(m_glowShape);
            }

            m_circleShape.setRadius(R);
            m_circleShape.setOrigin(R, R);
            m_circleShape.setPosition(cx, cy);

            if (nd.isCompleted) {
                m_circleShape.setFillColor(sf::Color(180, 135, 10, 230));
                m_circleShape.setOutlineColor(sf::Color(245, 200, 50, 240));
                m_circleShape.setOutlineThickness(2.5f);
                window.draw(m_circleShape);
                for (int s = 0; s < 3; ++s) {
                    float sx = cx - 16.0f + s * 16.0f;
                    float sy = cy - R - 18.0f;
                    drawStar(window, sx, sy, 7.0f, s < nd.bestStars);
                }
            }
            else {
                float pulse = (std::sin(m_animTime * 2.5f + (float)i) + 1.0f) * 0.5f;
                sf::Uint8 a = static_cast<sf::Uint8>(175 + 55 * pulse);
                m_circleShape.setFillColor(sf::Color(100, 60, 180, a));
                m_circleShape.setOutlineColor(sf::Color(200, 140, 255, 220));
                m_circleShape.setOutlineThickness(2.5f);
                window.draw(m_circleShape);
            }
        }
    }

    // Thief avatar
    if (m_thiefNodeIdx >= 0 && m_thiefNodeIdx < m_nodeCount) {
        float tx = (float)m_nodes[m_thiefNodeIdx].x;
        float ty = (float)m_nodes[m_thiefNodeIdx].y;
        float bob = std::sin(m_animTime * 2.8f) * 5.0f;
        drawThief(window, tx, ty - 36.0f + bob);
    }
}

// ---------------------------------------------------------------------------
// drawParticles (screen space)
// ---------------------------------------------------------------------------
void CampaignScreen::drawParticles(sf::RenderWindow& window) {
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        float r = m_partRadius[i];
        sf::Uint8 a = static_cast<sf::Uint8>(m_partAlpha[i]);
        m_circleShape.setRadius(r);
        m_circleShape.setOrigin(r, r);
        m_circleShape.setPosition(m_partX[i], m_partY[i]);
        m_circleShape.setFillColor(sf::Color(160, 180, 255, a));
        m_circleShape.setOutlineThickness(0.0f);
        window.draw(m_circleShape);
    }
}

// ---------------------------------------------------------------------------
// drawBackButton (screen coords)
// ---------------------------------------------------------------------------
void CampaignScreen::drawBackButton(sf::RenderWindow& window) {
    m_rectShape.setSize(sf::Vector2f(m_backBtnW, m_backBtnH));
    m_rectShape.setOrigin(0.0f, 0.0f);
    m_rectShape.setPosition(m_backBtnX, m_backBtnY);
    m_rectShape.setFillColor(m_backBtnHovered
        ? sf::Color(170, 85, 190, 240)
        : sf::Color(140, 66, 157, 180));
    m_rectShape.setOutlineColor(m_backBtnHovered
        ? sf::Color(250, 156, 223, 240)
        : sf::Color(211, 100, 197, 200));
    m_rectShape.setOutlineThickness(1.5f);
    window.draw(m_rectShape);

    if (m_fontLoaded && m_backBtnText) window.draw(*m_backBtnText);
}

// ---------------------------------------------------------------------------
// drawTooltip (screen space)
// ---------------------------------------------------------------------------
void CampaignScreen::drawTooltip(sf::RenderWindow& window, int nodeIdx, sf::Vector2f screenPos) {
    if (!m_fontLoaded || nodeIdx < 0 || nodeIdx >= m_nodeCount) return;
    const MapNode& nd = m_nodes[nodeIdx];

    std::string titleStr = (nd.label != nullptr) ? std::string(nd.label) : ("VAULT NODE " + std::to_string(nd.id));
    if (m_tooltipTitle) {
        m_tooltipTitle->setString(titleStr);
    }

    float minW = 280.0f;
    if (m_tooltipTitle) {
        float tw = m_tooltipTitle->getLocalBounds().width + 32.0f;
        if (tw > minW) minW = tw;
    }

    float panW = minW, panH = 136.0f;
    float panX = numClampF(screenPos.x + 22.0f, 6.0f, m_windowSize.x - panW - 6.0f);
    float panY = numClampF(screenPos.y - 22.0f, 6.0f, m_windowSize.y - panH - 6.0f);

    m_dimOverlay.setFillColor(sf::Color(0, 0, 0, 55));
    window.draw(m_dimOverlay);

    m_rectShape.setSize(sf::Vector2f(panW, panH));
    m_rectShape.setOrigin(0.0f, 0.0f);
    m_rectShape.setPosition(panX, panY);
    m_rectShape.setFillColor(sf::Color(28, 32, 60, 215));
    m_rectShape.setOutlineColor(sf::Color(220, 150, 255, 180));
    m_rectShape.setOutlineThickness(1.5f);
    window.draw(m_rectShape);

    if (m_tooltipTitle) {
        m_tooltipTitle->setPosition(panX + 14.0f, panY + 10.0f);
        window.draw(*m_tooltipTitle);
    }

    if (m_tooltipSub) {
        std::string actStr = "Act " + std::to_string(nd.act);
        if (nd.isBoss) actStr += " - BOSS";
        if (!nd.implemented) actStr += " (Coming Soon)";
        m_tooltipSub->setString(actStr);
        m_tooltipSub->setPosition(panX + 14.0f, panY + 46.0f);
        window.draw(*m_tooltipSub);
    }

    if (nd.isCompleted) {
        for (int s = 0; s < 3; ++s) {
            drawStar(window, panX + 24.0f + s * 28.0f, panY + 82.0f, 10.0f, s < nd.bestStars);
        }
    }

    if (!nd.isCompleted && m_tooltipClickText) {
        float pulse = (std::sin(m_animTime * 4.0f) + 1.0f) * 0.5f;
        sf::Uint8 ca = static_cast<sf::Uint8>(160 + 70 * pulse);
        m_tooltipClickText->setFillColor(sf::Color(140, 230, 160, ca));
        m_tooltipClickText->setPosition(panX + 14.0f, panY + 104.0f);
        window.draw(*m_tooltipClickText);
    }
}

// ---------------------------------------------------------------------------
// handleEvent — SFML 2 API
// ---------------------------------------------------------------------------
void CampaignScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    if (event.type == sf::Event::MouseMoved) {
        float sx = (float)event.mouseMove.x;
        float sy = (float)event.mouseMove.y;

        m_backBtnHovered = (sx >= m_backBtnX && sx <= m_backBtnX + m_backBtnW &&
                            sy >= m_backBtnY && sy <= m_backBtnY + m_backBtnH);

        sf::Vector2f wc = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y), m_mapView);
        m_hoveredNode = -1;
        for (int i = 0; i < m_nodeCount; ++i) {
            float dx = wc.x - (float)m_nodes[i].x;
            float dy = wc.y - (float)m_nodes[i].y;
            float hitR = m_nodes[i].isBoss ? 24.0f : 20.0f;
            if (dx * dx + dy * dy <= hitR * hitR) {
                m_hoveredNode = i;
                break;
            }
        }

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
            }
        }
    }
    else if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            m_isDragging = true;
            m_dragStart = sf::Vector2i(event.mouseButton.x, event.mouseButton.y);
            m_viewCenterAtDragStart = m_mapView.getCenter();
            m_dragMoved = false;
        }
    }
    else if (event.type == sf::Event::MouseButtonReleased) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            float sx = (float)event.mouseButton.x;
            float sy = (float)event.mouseButton.y;
            bool onBackBtn = (sx >= m_backBtnX && sx <= m_backBtnX + m_backBtnW &&
                              sy >= m_backBtnY && sy <= m_backBtnY + m_backBtnH);

            if (!m_dragMoved) {
                if (onBackBtn) {
                    m_returnToMenu = true;
                    m_nextScreen = ScreenID::MAIN_MENU;
                    cout << "[CampaignScreen] Back button clicked." << endl;
                }
                else if (m_hoveredNode >= 0 && m_hoveredNode < m_nodeCount) {
                    const MapNode& nd = m_nodes[m_hoveredNode];
                    if (nd.implemented) {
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
    }
    else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Escape) {
            m_returnToMenu = true;
            m_nextScreen = ScreenID::MAIN_MENU;
            cout << "[CampaignScreen] Escape pressed." << endl;
        }
    }
}

// ---------------------------------------------------------------------------
// getNextScreen / resetNextScreen / onEnter
// ---------------------------------------------------------------------------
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
    m_backBtnHovered = false;
    m_isDragging = false;
    m_dragMoved = false;
    m_selectedLevel = -1;
    m_animTime = 0.0f;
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

    // 2. Map view — world-space drawing
    window.setView(m_mapView);

    // 3. Background + tint
    window.draw(m_solidBackground);
    if (m_hasBgTexture && m_bgSprite) window.draw(*m_bgSprite);
    window.draw(m_mapTint);

    // 4. Paths
    for (int i = 0; i < m_pathCount; ++i) {
        if (m_pathGlowVA[i].getVertexCount() > 0) window.draw(m_pathGlowVA[i]);
        if (m_pathVA[i].getVertexCount()     > 0) window.draw(m_pathVA[i]);
    }

    // 5. Nodes + thief
    drawNodes(window);

    // 6. Restore default view — CRITICAL
    window.setView(window.getDefaultView());

    // 7. Particles (screen space)
    drawParticles(window);

    // 8. Header bar
    m_rectShape.setSize(sf::Vector2f(m_windowSize.x, 106.0f));
    m_rectShape.setOrigin(0.0f, 0.0f);
    m_rectShape.setPosition(0.0f, 0.0f);
    m_rectShape.setFillColor(sf::Color(10, 13, 28, 185));
    m_rectShape.setOutlineThickness(0.0f);
    window.draw(m_rectShape);

    if (m_fontLoaded) {
        if (m_titleText)    window.draw(*m_titleText);
        if (m_subtitleText) window.draw(*m_subtitleText);
    }

    // 9. Back button
    drawBackButton(window);

    // 10. Bottom instruction
    if (m_fontLoaded && m_instructionText) window.draw(*m_instructionText);

    // 11. Tooltip (screen coords)
    if (m_hoveredNode >= 0 && m_hoveredNode < m_nodeCount) {
        sf::Vector2f worldPos((float)m_nodes[m_hoveredNode].x, (float)m_nodes[m_hoveredNode].y);
        sf::Vector2i pixPos = window.mapCoordsToPixel(worldPos, m_mapView);
        drawTooltip(window, m_hoveredNode, sf::Vector2f((float)pixPos.x, (float)pixPos.y));
    }

    // Returns with default view active — ScreenManager can draw fade on top
}
