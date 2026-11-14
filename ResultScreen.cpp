#include "ResultScreen.h"
#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace std;

// ---------------------------------------------------------------------------
// Anonymous-namespace helpers
// ---------------------------------------------------------------------------
namespace {

    inline float numMin(float a, float b) { return (a < b) ? a : b; }
    inline float numMax(float a, float b) { return (a > b) ? a : b; }
    inline float numAbs(float a)          { return (a < 0.0f) ? -a : a; }
    inline float numClampF(float v, float lo, float hi) {
        if (v < lo) return lo;
        if (v > hi) return hi;
        return v;
    }
    inline int numClampInt(int v, int lo, int hi) {
        if (v < lo) return lo;
        if (v > hi) return hi;
        return v;
    }

    inline bool fileExists(const std::string& path) {
        std::ifstream f(path.c_str());
        return f.good();
    }

    const float PI = 3.14159265358979323846f;

    // Elastic-out easing (overshoot spring)
    inline float elasticOut(float x) {
        if (x <= 0.0f) return 0.0f;
        if (x >= 1.0f) return 1.0f;
        float v = 1.0f - std::pow(2.0f, -10.0f * x) * std::cos(x * PI * 5.0f);
        return numClampF(v, 0.0f, 1.05f);
    }

    // Build a glass-effect panel: glow outline → body → crisp outline
    void drawGlassPanel(
        sf::VertexArray& glowVA,
        sf::VertexArray& bodyVA,
        sf::VertexArray& outlineVA,
        float x, float y, float w, float h, float radius,
        sf::Color bodyL, sf::Color bodyR,
        sf::Color outlineL, sf::Color outlineR,
        sf::Color glowColor)
    {
        float glowExpand = 5.0f;
        UIProcedural::buildRoundedRectangleOutline(
            glowVA,
            x - glowExpand, y - glowExpand,
            w + glowExpand * 2.0f, h + glowExpand * 2.0f,
            radius + glowExpand, 5.0f,
            glowColor, glowColor, 12);

        UIProcedural::buildRoundedRectangle(
            bodyVA, x, y, w, h, radius, bodyL, bodyR, 12);

        UIProcedural::buildRoundedRectangleOutline(
            outlineVA, x, y, w, h, radius, 2.0f, outlineL, outlineR, 12);
    }

    // Build a pill button: glow + body + outline, with hover tint
    void drawPillButton(
        sf::VertexArray& glowVA,
        sf::VertexArray& bodyVA,
        sf::VertexArray& outlineVA,
        float x, float y, float w, float h,
        float hoverProgress, bool isPressed,
        sf::Color normalL, sf::Color normalR,
        sf::Color hoverL,  sf::Color hoverR)
    {
        sf::Color curL = UIProcedural::lerpColor(normalL, hoverL, hoverProgress);
        sf::Color curR = UIProcedural::lerpColor(normalR, hoverR, hoverProgress);

        float scaleOffset = isPressed ? 1.5f : 0.0f;
        float cx = x + scaleOffset;
        float cy = y + scaleOffset;
        float cw = w - scaleOffset * 2.0f;
        float ch = h - scaleOffset * 2.0f;
        float cr = ch * 0.5f;

        UIProcedural::buildRoundedRectangle(bodyVA, cx, cy, cw, ch, cr, curL, curR, 14);

        sf::Color outlineNorm(255, 235, 248, 80);
        sf::Color outlineHov(255, 240, 250, 240);
        sf::Color curOutline = UIProcedural::lerpColor(outlineNorm, outlineHov, hoverProgress);
        float outlineThick = 2.0f + 1.0f * hoverProgress;
        UIProcedural::buildRoundedRectangleOutline(outlineVA, cx, cy, cw, ch, cr, outlineThick, curOutline, curOutline, 14);

        if (hoverProgress > 0.01f) {
            float glowPad = 6.0f * hoverProgress;
            sf::Uint8 glowAlpha = static_cast<sf::Uint8>(85.0f * hoverProgress);
            sf::Color glowCol(220, 170, 80, glowAlpha);
            UIProcedural::buildRoundedRectangleOutline(
                glowVA,
                cx - glowPad, cy - glowPad,
                cw + glowPad * 2.0f, ch + glowPad * 2.0f,
                cr + glowPad, glowPad, glowCol, glowCol, 14);
        } else {
            glowVA.clear();
        }
    }

    // Build a 5-pointed star as a 10-vertex ConvexShape, centred at local origin
    void buildStarShape(sf::ConvexShape& shape, float R) {
        shape.setPointCount(10);
        float inner = R * 0.382f;
        for (int i = 0; i < 10; ++i) {
            float angle = -PI * 0.5f + static_cast<float>(i) * (PI / 5.0f);
            float r = (i % 2 == 0) ? R : inner;
            shape.setPoint(i, sf::Vector2f(r * std::cos(angle), r * std::sin(angle)));
        }
        sf::FloatRect lb = shape.getLocalBounds();
        shape.setOrigin(lb.left + lb.width * 0.5f, lb.top + lb.height * 0.5f);
    }

} // anonymous namespace

// ---------------------------------------------------------------------------
// Constructor / Destructor
// ---------------------------------------------------------------------------
ResultScreen::ResultScreen()
    : m_windowSize(1280.0f, 720.0f),
      m_bgSprite(nullptr), m_hasBgTexture(false),
      m_cardX(0.0f), m_cardY(0.0f), m_cardW(620.0f), m_cardH(520.0f),
      m_btnY(0.0f), m_btnW(170.0f), m_btnH(54.0f),
      m_starAnimTimer(0.0f),
      m_score(0), m_steps(0), m_optimal(0), m_starsEarned(0),
      m_nextScreen(ScreenID::NONE),
      m_fontLoaded(false),
      m_levelNameText(nullptr),
      m_titleShadowText(nullptr), m_titleText(nullptr),
      m_subtitleText(nullptr),
      m_scoreText(nullptr), m_stepsText(nullptr), m_optimalText(nullptr)
{
    // Default level name
    strncpy_s(m_levelName, sizeof(m_levelName), "LEVEL 1", _TRUNCATE);

    // Zeroise button arrays
    for (int i = 0; i < 3; ++i) {
        m_btnX[i]         = 0.0f;
        m_hoverProgress[i]= 0.0f;
        m_isHovered[i]    = false;
        m_isPressed[i]    = false;
        m_btnText[i]      = nullptr;
    }

    // Background rects
    m_solidBackground.setFillColor(sf::Color(10, 13, 28));
    m_tintRect.setFillColor(sf::Color(10, 13, 28, 175));
    m_divider.setFillColor(sf::Color(255, 235, 248, 45));

    // Initialise star shapes (geometry only; colours set in updateLayout)
    for (int i = 0; i < 3; ++i) {
        buildStarShape(m_stars[i], 36.0f);
        m_starGlows[i].setRadius(52.0f);
        m_starGlows[i].setOrigin(52.0f, 52.0f);
    }

    loadFont("");
    loadBackground("result_bg.jpg");
    updateLayout(1280.0f, 720.0f);
}

ResultScreen::~ResultScreen() {
    destroyTexts();
    delete m_bgSprite;
}

// ---------------------------------------------------------------------------
// setResult
// ---------------------------------------------------------------------------
void ResultScreen::setResult(int score, int steps, int optimal, int stars, const char* levelName) {
    m_score       = score;
    m_steps       = steps;
    m_optimal     = optimal;
    m_starsEarned = numClampInt(stars, 0, 3);

    strncpy_s(m_levelName, sizeof(m_levelName), levelName ? levelName : "", _TRUNCATE);

    if (m_fontLoaded) {
        updateStatsTexts();
    }
}

// ---------------------------------------------------------------------------
// destroyTexts
// ---------------------------------------------------------------------------
void ResultScreen::destroyTexts() {
    delete m_levelNameText;    m_levelNameText    = nullptr;
    delete m_titleShadowText;  m_titleShadowText  = nullptr;
    delete m_titleText;        m_titleText        = nullptr;
    delete m_subtitleText;     m_subtitleText     = nullptr;
    delete m_scoreText;        m_scoreText        = nullptr;
    delete m_stepsText;        m_stepsText        = nullptr;
    delete m_optimalText;      m_optimalText      = nullptr;
    for (int i = 0; i < 3; ++i) {
        delete m_btnText[i];
        m_btnText[i] = nullptr;
    }
}

// ---------------------------------------------------------------------------
// loadFont
// ---------------------------------------------------------------------------
bool ResultScreen::loadFont(const std::string& fontPath) {
    if (!fontPath.empty() && fileExists(fontPath) && m_font.loadFromFile(fontPath)) {
        m_fontLoaded = true;
    }
    if (!m_fontLoaded) {
        const char* fallbacks[] = {
            "assets/Fonts/SuperShiny-0v0rG.ttf",
            "SuperShiny-0v0rG.ttf",
            "assets/font.ttf",
            "arial.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/arial.ttf"
        };
        for (const char* p : fallbacks) {
            if (fileExists(p) && m_font.loadFromFile(p)) {
                m_fontLoaded = true;
                break;
            }
        }
    }
    if (!m_fontLoaded) {
        cerr << "[ResultScreen] Warning: no font could be loaded. Text will not be displayed." << endl;
        return false;
    }

    destroyTexts();

    // Level name label (top of card)
    m_levelNameText = new sf::Text("", m_font, 12);
    m_levelNameText->setFillColor(sf::Color(160, 180, 225, 200));

    // Title shadow + title
    m_titleShadowText = new sf::Text("LEVEL COMPLETE", m_font, 44);
    m_titleShadowText->setFillColor(sf::Color(245, 166, 35, 120));
    m_titleShadowText->setStyle(sf::Text::Bold);

    m_titleText = new sf::Text("LEVEL COMPLETE", m_font, 44);
    m_titleText->setFillColor(sf::Color(255, 215, 0));
    m_titleText->setStyle(sf::Text::Bold);

    // Subtitle
    m_subtitleText = new sf::Text("V A U L T   C L E A R E D", m_font, 12);
    m_subtitleText->setFillColor(sf::Color(160, 180, 225, 200));

    // Stats texts
    m_scoreText   = new sf::Text("", m_font, 18);
    m_scoreText->setFillColor(sf::Color::White);

    m_stepsText   = new sf::Text("", m_font, 18);
    m_stepsText->setFillColor(sf::Color::White);

    m_optimalText = new sf::Text("", m_font, 18);
    m_optimalText->setFillColor(sf::Color::White);

    // Button labels: [0]=RETRY, [1]=NEXT LEVEL (gold), [2]=MAIN MENU
    const char* btnLabels[3] = { "RETRY", "NEXT LEVEL", "MAIN MENU" };
    for (int i = 0; i < 3; ++i) {
        m_btnText[i] = new sf::Text(btnLabels[i], m_font, 16);
        m_btnText[i]->setFillColor(sf::Color::White);
        m_btnText[i]->setStyle(sf::Text::Bold);
    }
    // "NEXT LEVEL" gets gold
    m_btnText[1]->setFillColor(sf::Color(255, 215, 0));

    updateStatsTexts();
    updateLayout(m_windowSize.x, m_windowSize.y);
    return true;
}

// ---------------------------------------------------------------------------
// loadBackground
// ---------------------------------------------------------------------------
bool ResultScreen::loadBackground(const std::string& texturePath) {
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
                    m_windowSize.x / static_cast<float>(texSize.x),
                    m_windowSize.y / static_cast<float>(texSize.y));
            }
            return true;
        }
    }
    cerr << "[ResultScreen] Warning: background '" << texturePath << "' not found. Using solid colour." << endl;
    m_hasBgTexture = false;
    return false;
}

// ---------------------------------------------------------------------------
// updateStatsTexts  — format stats and re-centre them in the card
// ---------------------------------------------------------------------------
void ResultScreen::updateStatsTexts() {
    if (!m_fontLoaded) return;

    char buf[64];

    if (m_scoreText) {
        snprintf(buf, sizeof(buf), "Score:     %d", m_score);
        m_scoreText->setString(buf);
    }

    if (m_stepsText) {
        // Check how close the player was to optimal
        if (m_optimal > 0 && m_steps <= m_optimal) {
            snprintf(buf, sizeof(buf), "Steps:     %d  [PERFECT]", m_steps);
            m_stepsText->setFillColor(sf::Color(100, 255, 160));
        } else if (m_optimal > 0 && m_steps <= m_optimal + m_optimal / 2) {
            snprintf(buf, sizeof(buf), "Steps:     %d  [GOOD]", m_steps);
            m_stepsText->setFillColor(sf::Color(200, 240, 120));
        } else {
            snprintf(buf, sizeof(buf), "Steps:     %d", m_steps);
            m_stepsText->setFillColor(sf::Color::White);
        }
        m_stepsText->setString(buf);
    }

    if (m_optimalText) {
        snprintf(buf, sizeof(buf), "Optimal:   %d", m_optimal);
        m_optimalText->setString(buf);
    }

    if (m_levelNameText) {
        m_levelNameText->setString(m_levelName);
    }

    // Re-position inside card — called again after layout is known
    if (m_cardW > 0.0f) {
        float cardCenterX = m_cardX + m_cardW * 0.5f;

        auto centerText = [&](sf::Text* txt, float topY) {
            if (!txt) return;
            sf::FloatRect lb = txt->getLocalBounds();
            txt->setOrigin(lb.left + lb.width * 0.5f, lb.top);
            txt->setPosition(cardCenterX, topY);
        };

        centerText(m_levelNameText,  m_cardY + 32.0f);
        centerText(m_scoreText,      m_cardY + 310.0f);
        centerText(m_stepsText,      m_cardY + 338.0f);
        centerText(m_optimalText,    m_cardY + 366.0f);
    }
}

// ---------------------------------------------------------------------------
// updateLayout
// ---------------------------------------------------------------------------
void ResultScreen::updateLayout(float windowWidth, float windowHeight) {
    m_windowSize = sf::Vector2f(windowWidth, windowHeight);

    m_solidBackground.setSize(m_windowSize);
    m_solidBackground.setPosition(0.0f, 0.0f);
    m_tintRect.setSize(m_windowSize);
    m_tintRect.setPosition(0.0f, 0.0f);

    if (m_hasBgTexture && m_bgSprite) {
        sf::Vector2u texSize = m_bgTexture.getSize();
        if (texSize.x > 0 && texSize.y > 0) {
            m_bgSprite->setScale(
                windowWidth  / static_cast<float>(texSize.x),
                windowHeight / static_cast<float>(texSize.y));
        }
    }

    // --- Card ---
    m_cardW = numMin(620.0f, windowWidth  * 0.95f);
    m_cardH = numMin(520.0f, windowHeight * 0.95f);
    m_cardX = numMax(0.0f, (windowWidth  - m_cardW) * 0.5f);
    m_cardY = numMax(0.0f, (windowHeight - m_cardH) * 0.5f);

    const float cardRadius = 24.0f;

    drawGlassPanel(
        m_cardGlowVA, m_cardBodyVA, m_cardOutlineVA,
        m_cardX, m_cardY, m_cardW, m_cardH, cardRadius,
        sf::Color(28, 32, 58, 160), sf::Color(28, 32, 58, 160),
        sf::Color(255, 220, 100, 180), sf::Color(245, 166, 35, 160),
        sf::Color(245, 166, 35, 30));

    // --- Divider ---
    m_divider.setSize(sf::Vector2f(m_cardW * 0.80f, 1.5f));
    m_divider.setOrigin(m_divider.getSize().x * 0.5f, 0.0f);
    m_divider.setPosition(m_cardX + m_cardW * 0.5f, m_cardY + 290.0f);

    // --- Buttons ---
    // 3 × 170px wide, 54px tall, 16px gap between; row centred horizontally
    m_btnW = 170.0f;
    m_btnH = 54.0f;
    const float btnGap   = 16.0f;
    const float rowW     = m_btnW * 3.0f + btnGap * 2.0f; // 538
    const float startX   = (windowWidth - rowW) * 0.5f;
    m_btnY = m_cardY + m_cardH - 90.0f;

    for (int i = 0; i < 3; ++i) {
        m_btnX[i] = startX + static_cast<float>(i) * (m_btnW + btnGap);
        updateButtonVisuals(i);
    }

    // --- Stars ---
    // Three stars centred horizontally within the card, below the divider header
    const float starDiameter = 72.0f; // 2*R=72
    const float starGap      = 24.0f;
    const float starY        = m_cardY + 220.0f;
    float cardCenterX        = m_cardX + m_cardW * 0.5f;

    for (int i = 0; i < 3; ++i) {
        float starCX = cardCenterX + static_cast<float>(i - 1) * (starDiameter + starGap);

        m_stars[i].setPosition(starCX, starY);
        m_starGlows[i].setRadius(52.0f);
        m_starGlows[i].setOrigin(52.0f, 52.0f);
        m_starGlows[i].setPosition(starCX, starY);

        // Initial colour / style (may be overridden each update)
        if (i < m_starsEarned) {
            m_stars[i].setFillColor(sf::Color(255, 215, 0));
            m_stars[i].setOutlineColor(sf::Color(245, 166, 35));
            m_stars[i].setOutlineThickness(3.0f);
        } else {
            m_stars[i].setFillColor(sf::Color(50, 55, 80, 180));
            m_stars[i].setOutlineColor(sf::Color(120, 130, 170, 120));
            m_stars[i].setOutlineThickness(2.0f);
        }
        m_starGlows[i].setFillColor(sf::Color(255, 215, 0, 30));
        m_starGlows[i].setOutlineThickness(0.0f);
    }

    // --- Texts ---
    if (m_fontLoaded && m_titleText) {
        auto centerTextX = [&](sf::Text* txt, float topY) {
            if (!txt) return;
            sf::FloatRect lb = txt->getLocalBounds();
            txt->setOrigin(lb.left + lb.width * 0.5f, lb.top);
            txt->setPosition(cardCenterX, topY);
        };

        centerTextX(m_levelNameText,    m_cardY + 32.0f);
        centerTextX(m_titleShadowText,  m_cardY + 72.0f);
        centerTextX(m_titleText,        m_cardY + 69.0f);
        centerTextX(m_subtitleText,     m_cardY + 128.0f);
        centerTextX(m_scoreText,        m_cardY + 310.0f);
        centerTextX(m_stepsText,        m_cardY + 338.0f);
        centerTextX(m_optimalText,      m_cardY + 366.0f);

        // Button texts — centred in each button
        for (int i = 0; i < 3; ++i) {
            if (!m_btnText[i]) continue;
            sf::FloatRect lb = m_btnText[i]->getLocalBounds();
            m_btnText[i]->setOrigin(lb.left + lb.width * 0.5f, lb.top + lb.height * 0.5f);
            m_btnText[i]->setPosition(m_btnX[i] + m_btnW * 0.5f, m_btnY + m_btnH * 0.5f);
        }
    }
}

// ---------------------------------------------------------------------------
// updateButtonVisuals
// ---------------------------------------------------------------------------
void ResultScreen::updateButtonVisuals(int i) {
    if (i < 0 || i > 2) return;

    // All three buttons share a gold/amber palette to match the result screen theme
    sf::Color normalL(130, 90, 20);
    sf::Color normalR(190, 140, 40);
    sf::Color hoverL (170, 120, 30);
    sf::Color hoverR (230, 180, 60);

    drawPillButton(
        m_btnGlowVA[i], m_btnBodyVA[i], m_btnOutlineVA[i],
        m_btnX[i], m_btnY, m_btnW, m_btnH,
        m_hoverProgress[i], m_isPressed[i],
        normalL, normalR, hoverL, hoverR);
}

// ---------------------------------------------------------------------------
// update
// ---------------------------------------------------------------------------
void ResultScreen::update(float dt) {
    m_starAnimTimer += dt;

    // Animate star scales using elastic-out, staggered by m_starPopDuration each
    for (int i = 0; i < 3; ++i) {
        if (i < m_starsEarned) {
            float delay = static_cast<float>(i) * m_starPopDuration;
            float t     = numClampF((m_starAnimTimer - delay) / m_starPopDuration, 0.0f, 1.0f);
            float s     = elasticOut(t);
            m_stars[i].setScale(s, s);
        } else {
            // Unearned stars always visible at full scale
            m_stars[i].setScale(1.0f, 1.0f);
        }
    }

    // Pulse star glow alpha (20–50 for earned, 0 for unearned)
    for (int i = 0; i < 3; ++i) {
        if (i < m_starsEarned) {
            float pulse = (std::sin(m_starAnimTimer * 2.5f + static_cast<float>(i) * 1.1f) + 1.0f) * 0.5f;
            sf::Uint8 alpha = static_cast<sf::Uint8>(20.0f + 30.0f * pulse);
            m_starGlows[i].setFillColor(sf::Color(255, 215, 0, alpha));
        } else {
            m_starGlows[i].setFillColor(sf::Color(255, 215, 0, 0));
        }
    }

    // Advance button hover progress
    const float speed = 10.0f;
    for (int i = 0; i < 3; ++i) {
        float target = m_isHovered[i] ? 1.0f : 0.0f;
        float prev   = m_hoverProgress[i];
        m_hoverProgress[i] += (target - m_hoverProgress[i]) * numMin(dt * speed, 1.0f);
        if (numAbs(target - m_hoverProgress[i]) < 0.002f) {
            m_hoverProgress[i] = target;
        }
        if (m_hoverProgress[i] != prev) {
            updateButtonVisuals(i);
        }
    }
}

// ---------------------------------------------------------------------------
// handleEvent
// ---------------------------------------------------------------------------
void ResultScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    const float btnRadius = m_btnH * 0.5f;

    if (event.type == sf::Event::MouseMoved) {
        sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
        for (int i = 0; i < 3; ++i) {
            m_isHovered[i] = UIProcedural::isPointInPill(mp.x, mp.y, m_btnX[i], m_btnY, m_btnW, m_btnH, btnRadius);
        }
    }
    else if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            for (int i = 0; i < 3; ++i) {
                m_isHovered[i] = UIProcedural::isPointInPill(mp.x, mp.y, m_btnX[i], m_btnY, m_btnW, m_btnH, btnRadius);
                if (m_isHovered[i]) {
                    m_isPressed[i] = true;
                    updateButtonVisuals(i);
                }
            }
        }
    }
    else if (event.type == sf::Event::MouseButtonReleased) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            for (int i = 0; i < 3; ++i) {
                m_isHovered[i] = UIProcedural::isPointInPill(mp.x, mp.y, m_btnX[i], m_btnY, m_btnW, m_btnH, btnRadius);
                if (m_isPressed[i] && m_isHovered[i]) {
                    if (i == 0) {
                        cout << "[ResultScreen] Retry requested" << endl;
                        m_nextScreen = ScreenID::GAMEPLAY; // GAMEPLAY screen not yet built
                    } else if (i == 1) {
                        cout << "[ResultScreen] Next Level requested" << endl;
                        m_nextScreen = ScreenID::CAMPAIGN_MAP;
                    } else {
                        cout << "[ResultScreen] Main Menu requested" << endl;
                        m_nextScreen = ScreenID::STARTUP;
                    }
                }
                m_isPressed[i] = false;
                updateButtonVisuals(i);
            }
        }
    }
    else if (event.type == sf::Event::KeyPressed) {
        switch (event.key.code) {
            case sf::Keyboard::R:
                cout << "[ResultScreen] Retry requested (keyboard)" << endl;
                m_nextScreen = ScreenID::GAMEPLAY; // GAMEPLAY screen not yet built
                break;
            case sf::Keyboard::N:
                cout << "[ResultScreen] Next Level requested (keyboard)" << endl;
                m_nextScreen = ScreenID::CAMPAIGN_MAP;
                break;
            case sf::Keyboard::M:
            case sf::Keyboard::Escape:
                cout << "[ResultScreen] Main Menu requested (keyboard)" << endl;
                m_nextScreen = ScreenID::STARTUP;
                break;
            default:
                break;
        }
    }
}

// ---------------------------------------------------------------------------
// draw
// ---------------------------------------------------------------------------
void ResultScreen::draw(sf::RenderWindow& window) {
    // Resize check
    sf::Vector2u curSize = window.getSize();
    if (numAbs(static_cast<float>(curSize.x) - m_windowSize.x) > 1.0f ||
        numAbs(static_cast<float>(curSize.y) - m_windowSize.y) > 1.0f) {
        updateLayout(static_cast<float>(curSize.x), static_cast<float>(curSize.y));
    }

    // Background
    window.draw(m_solidBackground);
    if (m_hasBgTexture && m_bgSprite) {
        window.draw(*m_bgSprite);
        window.draw(m_tintRect);
    }

    // Card
    window.draw(m_cardGlowVA);
    window.draw(m_cardBodyVA);
    window.draw(m_cardOutlineVA);

    // Divider
    window.draw(m_divider);

    // Texts above divider
    if (m_fontLoaded) {
        if (m_levelNameText)   window.draw(*m_levelNameText);
        if (m_titleShadowText) window.draw(*m_titleShadowText);
        if (m_titleText)       window.draw(*m_titleText);
        if (m_subtitleText)    window.draw(*m_subtitleText);
    }

    // Stars (glows first, then star shapes)
    for (int i = 0; i < 3; ++i) {
        if (i < m_starsEarned) {
            window.draw(m_starGlows[i]);
        }
    }
    for (int i = 0; i < 3; ++i) {
        window.draw(m_stars[i]);
    }

    // Stats texts below divider
    if (m_fontLoaded) {
        if (m_scoreText)   window.draw(*m_scoreText);
        if (m_stepsText)   window.draw(*m_stepsText);
        if (m_optimalText) window.draw(*m_optimalText);
    }

    // Buttons
    for (int i = 0; i < 3; ++i) {
        if (m_hoverProgress[i] > 0.01f && m_btnGlowVA[i].getVertexCount() > 0) {
            window.draw(m_btnGlowVA[i]);
        }
        window.draw(m_btnBodyVA[i]);
        window.draw(m_btnOutlineVA[i]);
        if (m_fontLoaded && m_btnText[i]) {
            window.draw(*m_btnText[i]);
        }
    }
}

// ---------------------------------------------------------------------------
// getNextScreen / resetNextScreen / onEnter
// ---------------------------------------------------------------------------
int ResultScreen::getNextScreen() const {
    return m_nextScreen;
}

void ResultScreen::resetNextScreen() {
    m_nextScreen = ScreenID::NONE;
}

void ResultScreen::onEnter() {
    // Reset animation and interaction — but NOT score/steps/starsEarned
    m_starAnimTimer = 0.0f;
    m_nextScreen    = ScreenID::NONE;

    for (int i = 0; i < 3; ++i) {
        m_hoverProgress[i] = 0.0f;
        m_isHovered[i]     = false;
        m_isPressed[i]     = false;
        m_stars[i].setScale(0.0f, 0.0f); // will animate in via update()
    }

    // Apply earned/unearned colours
    for (int i = 0; i < 3; ++i) {
        if (i < m_starsEarned) {
            m_stars[i].setFillColor(sf::Color(255, 215, 0));
            m_stars[i].setOutlineColor(sf::Color(245, 166, 35));
            m_stars[i].setOutlineThickness(3.0f);
        } else {
            m_stars[i].setScale(1.0f, 1.0f); // unearned: immediately visible
            m_stars[i].setFillColor(sf::Color(50, 55, 80, 180));
            m_stars[i].setOutlineColor(sf::Color(120, 130, 170, 120));
            m_stars[i].setOutlineThickness(2.0f);
        }
    }

    for (int i = 0; i < 3; ++i) {
        updateButtonVisuals(i);
    }

    updateStatsTexts();
    updateLayout(m_windowSize.x, m_windowSize.y);
}
