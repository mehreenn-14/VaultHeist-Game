#include "CampaignScreen.h"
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
    : m_windowSize(1280.0f, 720.0f)
    , m_animTime(0.0f)
    , m_returnToMenu(false)
    , m_selectedLevel(-1)
    , m_fontLoaded(false)
    , m_bgSprite(nullptr)
    , m_hasBgTexture(false)
    , m_nodeCount(0)
    , m_isDragging(false)
    , m_dragStart(0, 0)
    , m_viewCenterAtDragStart(0.0f, 0.0f)
    , m_dragMoved(false)
    , m_hoveredNode(-1)
    , m_thiefNodeIdx(3)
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
// initMap — 15 hardcoded nodes
// ---------------------------------------------------------------------------
void CampaignScreen::initMap() {
    // Every run starts with every vault locked; nothing is completed yet.
    m_nodes[0]  = {1,  640, 2200, 1, false, false, false, 0, {1,  2}};
    m_nodes[1]  = {2,  370, 1990, 1, false, false, false, 0, {3, -1}};
    m_nodes[2]  = {3,  830, 1950, 1, false, false, false, 0, {3, -1}};
    m_nodes[3]  = {4,  575, 1780, 1, false, false, false, 0, {4, -1}};
    m_nodes[4]  = {5,  640, 1610, 1, false, false, true,  0, {5,  6}};
    m_nodes[5]  = {6,  340, 1420, 2, false, false, false, 0, {7, -1}};
    m_nodes[6]  = {7,  760, 1375, 2, false, false, false, 0, {7, -1}};
    m_nodes[7]  = {8,  540, 1210, 2, false, false, false, 0, {8, -1}};
    m_nodes[8]  = {9,  640, 1040, 2, false, false, true,  0, {9, 10}};
    m_nodes[9]  = {10, 355,  855, 3, false, false, false, 0, {11, -1}};
    m_nodes[10] = {11, 760,  815, 3, false, false, false, 0, {11, -1}};
    m_nodes[11] = {12, 540,  660, 3, false, false, false, 0, {12, 13}};
    m_nodes[12] = {13, 335,  495, 3, false, false, false, 0, {14, -1}};
    m_nodes[13] = {14, 760,  475, 3, false, false, false, 0, {14, -1}};
    m_nodes[14] = {15, 640,  285, 3, false, false, true,  0, {-1, -1}};
    m_nodeCount = 15;

    // Find thief: highest unlocked non-completed node (smallest y value).
    // With every vault locked there is no thief marker yet.
    m_thiefNodeIdx = -1;
    float bestY = 9999.0f;
    for (int i = 0; i < m_nodeCount; ++i) {
        if (m_nodes[i].isUnlocked && !m_nodes[i].isCompleted) {
            if (m_nodes[i].y < bestY) {
                bestY = (float)m_nodes[i].y;
                m_thiefNodeIdx = i;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// initParticles
// ---------------------------------------------------------------------------
void CampaignScreen::initParticles() {
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        m_partX[i]         = lcgF(0.0f, 1280.0f);
        m_partY[i]         = lcgF(0.0f,  720.0f);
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
    const sf::Font* bodyFont = GameFonts::explanationFont();
    const sf::Font& body = (bodyFont != nullptr) ? *bodyFont : m_font;

    m_titleText = new sf::Text("CAMPAIGN MAP", m_font, 34);
    m_titleText->setStyle(sf::Text::Bold);
    m_titleText->setFillColor(sf::Color(250, 156, 223));

    m_subtitleText = new sf::Text("DATA VAULT INFILTRATION NODES", body, 15);
    m_subtitleText->setFillColor(sf::Color(170, 190, 230, 210));

    m_instructionText = new sf::Text("Scroll to explore map. Click a node to infiltrate. ESC to return.", body, 15);
    m_instructionText->setFillColor(sf::Color(200, 215, 245, 190));

    m_backBtnText = new sf::Text("< MAIN MENU", m_font, 14);
    m_backBtnText->setStyle(sf::Text::Bold);
    m_backBtnText->setFillColor(sf::Color::White);

    m_tooltipTitle = new sf::Text("", m_font, 18);
    m_tooltipTitle->setStyle(sf::Text::Bold);
    m_tooltipTitle->setFillColor(sf::Color(250, 156, 223));

    m_tooltipSub = new sf::Text("", body, 15);
    m_tooltipSub->setFillColor(sf::Color(185, 200, 240, 220));

    m_tooltipClickText = new sf::Text("CLICK TO INFILTRATE", m_font, 12);
    m_tooltipClickText->setStyle(sf::Text::Bold);
    m_tooltipClickText->setFillColor(sf::Color(140, 230, 160, 230));

    updateLayout(m_windowSize.x, m_windowSize.y);
    return true;
}

bool CampaignScreen::loadBackground(const std::string& texturePath) {
    std::string candidates[2] = { texturePath, "assets/" + texturePath };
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

    // Map view: initially show bottom area (starting nodes)
    float halfH = winH * 0.5f;
    float initialCY = numClampF(MAP_HEIGHT - halfH, halfH, MAP_HEIGHT - halfH);
    m_mapView.setSize(winW, winH);
    m_mapView.setCenter(winW * 0.5f, initialCY);

    // Back button — top-left
    m_backBtnX = 20.0f;
    m_backBtnY = 18.0f;
    m_backBtnW = 130.0f;
    m_backBtnH = 38.0f;

    if (m_fontLoaded && m_titleText) {
        m_titleText->setPosition(winW * 0.5f - 100.0f, 15.0f);
        m_subtitleText->setPosition(winW * 0.5f - 110.0f, 56.0f);

        if (m_instructionText) {
            sf::FloatRect ib = m_instructionText->getLocalBounds();
            m_instructionText->setOrigin(ib.left + ib.width * 0.5f, 0.0f);
            m_instructionText->setPosition(winW * 0.5f, winH - 32.0f);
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
// drawPadlock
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
// drawNodes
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
            else if (nd.isUnlocked) {
                float pulse = (std::sin(m_animTime * 3.0f) + 1.0f) * 0.5f;
                sf::Uint8 a = static_cast<sf::Uint8>(170 + 60 * pulse);
                m_convexShape.setFillColor(sf::Color(160, 60, 180, a));
                m_convexShape.setOutlineColor(sf::Color(240, 150, 255, 220));
            }
            else {
                m_convexShape.setFillColor(sf::Color(40, 40, 60, 180));
                m_convexShape.setOutlineColor(sf::Color(80, 85, 120, 160));
            }
            m_convexShape.setOutlineThickness(2.0f);
            window.draw(m_convexShape);
        }
        else {
            float R = hovered ? 20.0f : 17.0f;

            if (nd.isUnlocked && !nd.isCompleted) {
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
            else if (nd.isUnlocked) {
                float pulse = (std::sin(m_animTime * 2.5f + (float)i) + 1.0f) * 0.5f;
                sf::Uint8 a = static_cast<sf::Uint8>(175 + 55 * pulse);
                m_circleShape.setFillColor(sf::Color(100, 60, 180, a));
                m_circleShape.setOutlineColor(sf::Color(200, 140, 255, 220));
                m_circleShape.setOutlineThickness(2.5f);
                window.draw(m_circleShape);
            }
            else {
                m_circleShape.setFillColor(sf::Color(30, 33, 55, 200));
                m_circleShape.setOutlineColor(sf::Color(65, 70, 105, 160));
                m_circleShape.setOutlineThickness(1.5f);
                window.draw(m_circleShape);
                drawPadlock(window, cx, cy - R + 2.0f);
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

    float panW = 200.0f, panH = 110.0f;
    float panX = numClampF(screenPos.x + 20.0f, 5.0f, m_windowSize.x - panW - 5.0f);
    float panY = numClampF(screenPos.y - 20.0f, 5.0f, m_windowSize.y - panH - 5.0f);

    m_dimOverlay.setFillColor(sf::Color(0, 0, 0, 55));
    window.draw(m_dimOverlay);

    m_rectShape.setSize(sf::Vector2f(panW, panH));
    m_rectShape.setPosition(panX, panY);
    m_rectShape.setFillColor(sf::Color(28, 32, 60, 200));
    m_rectShape.setOutlineColor(sf::Color(220, 150, 255, 160));
    m_rectShape.setOutlineThickness(1.5f);
    window.draw(m_rectShape);

    if (m_tooltipTitle) {
        m_tooltipTitle->setString("VAULT NODE " + std::to_string(nd.id));
        m_tooltipTitle->setPosition(panX + 10.0f, panY + 8.0f);
        window.draw(*m_tooltipTitle);
    }

    if (m_tooltipSub) {
        std::string actStr = "Act " + std::to_string(nd.act);
        if (nd.isBoss) actStr += " - BOSS";
        m_tooltipSub->setString(actStr);
        m_tooltipSub->setPosition(panX + 10.0f, panY + 36.0f);
        window.draw(*m_tooltipSub);
    }

    if (nd.isCompleted) {
        for (int s = 0; s < 3; ++s) {
            drawStar(window, panX + 18.0f + s * 22.0f, panY + 62.0f, 8.0f, s < nd.bestStars);
        }
    }

    if (nd.isUnlocked && !nd.isCompleted && m_tooltipClickText) {
        float pulse = (std::sin(m_animTime * 4.0f) + 1.0f) * 0.5f;
        sf::Uint8 ca = static_cast<sf::Uint8>(160 + 70 * pulse);
        m_tooltipClickText->setFillColor(sf::Color(140, 230, 160, ca));
        m_tooltipClickText->setPosition(panX + 10.0f, panY + 85.0f);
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
                float halfH = m_windowSize.y * 0.5f;
                float newCY = numClampF(m_viewCenterAtDragStart.y - (float)dy, halfH, MAP_HEIGHT - halfH);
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
                    cout << "[CampaignScreen] Back button clicked." << endl;
                }
                else if (m_hoveredNode >= 0) {
                    const MapNode& nd = m_nodes[m_hoveredNode];
                    if (nd.isUnlocked) {
                        m_selectedLevel = nd.id;
                        cout << "[CampaignScreen] Node " << nd.id << " selected." << endl;
                        // TODO: transition to GAMEPLAY screen
                    }
                }
            }
            m_isDragging = false;
        }
    }
    else if (event.type == sf::Event::MouseWheelScrolled) {
        float halfH = m_windowSize.y * 0.5f;
        sf::Vector2f c = m_mapView.getCenter();
        float newCY = numClampF(c.y - event.mouseWheelScroll.delta * 60.0f, halfH, MAP_HEIGHT - halfH);
        m_mapView.setCenter(c.x, newCY);
    }
    else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Escape) {
            m_returnToMenu = true;
            cout << "[CampaignScreen] Escape pressed." << endl;
        }
    }
}

// ---------------------------------------------------------------------------
// getNextScreen / resetNextScreen / onEnter
// ---------------------------------------------------------------------------
int CampaignScreen::getNextScreen() const {
    if (m_returnToMenu) return ScreenID::MAIN_MENU;
    return ScreenID::NONE;
}

void CampaignScreen::resetNextScreen() {
    m_returnToMenu = false;
}

void CampaignScreen::onEnter() {
    m_returnToMenu = false;
    m_hoveredNode = -1;
    m_backBtnHovered = false;
    m_isDragging = false;
    m_dragMoved = false;
    m_selectedLevel = -1;
    m_animTime = 0.0f;
    float halfH = m_windowSize.y * 0.5f;
    float startCY = numClampF(MAP_HEIGHT - halfH, halfH, MAP_HEIGHT - halfH);
    m_mapView.setCenter(m_windowSize.x * 0.5f, startCY);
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
    m_rectShape.setSize(sf::Vector2f(m_windowSize.x, 90.0f));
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

    // 11. Tooltip (screen coords) — for unlocked/completed nodes
    if (m_hoveredNode >= 0 && m_hoveredNode < m_nodeCount &&
        (m_nodes[m_hoveredNode].isUnlocked || m_nodes[m_hoveredNode].isCompleted)) {
        sf::Vector2f worldPos((float)m_nodes[m_hoveredNode].x, (float)m_nodes[m_hoveredNode].y);
        sf::Vector2i pixPos = window.mapCoordsToPixel(worldPos, m_mapView);
        drawTooltip(window, m_hoveredNode, sf::Vector2f((float)pixPos.x, (float)pixPos.y));
    }

    // Returns with default view active — ScreenManager can draw fade on top
}
