#include "ResultScreen.h"
#include "GameplayScreen.h"
#include "GameFonts.h"
#include <iostream>
#include <fstream>
#include <cmath>
#include <string>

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
    : m_windowSize(static_cast<float>(GameFonts::UI_WINDOW_WIDTH), static_cast<float>(GameFonts::UI_WINDOW_HEIGHT)),
      m_bgSprite(nullptr), m_hasBgTexture(false),
      m_failBgSprite(nullptr), m_hasFailBgTexture(false),
      m_fontLoaded(false),
      m_cardX(0.0f), m_cardY(0.0f), m_cardW(760.0f), m_cardH(620.0f),
      m_activeBtnCount(2),
      m_btnY(0.0f), m_btnW(240.0f), m_btnH(62.0f),
      m_starAnimTimer(0.0f),
      m_score(0), m_steps(0), m_optimal(0), m_penalties(0), m_starsEarned(0),
      m_levelName("LEVEL 3.1"),
      m_isWin(true),
      m_currentLevelId(10),
      m_nextLevelId(11),
      m_isEndless(false),
      m_gameplayScreen(nullptr),
      m_sourceGameplayScreen(nullptr),
      m_nextScreen(ScreenID::NONE),
      m_levelNameText(nullptr),
      m_titleShadowText(nullptr), m_titleText(nullptr),
      m_subtitleText(nullptr),
      m_scoreText(nullptr), m_stepsText(nullptr), m_optimalText(nullptr)
{
    // Zeroise button arrays
    for (int i = 0; i < 3; ++i) {
        m_btnActions[i]   = BTN_NONE;
        m_btnX[i]         = 0.0f;
        m_hoverProgress[i]= 0.0f;
        m_isHovered[i]    = false;
        m_isPressed[i]    = false;
        m_btnText[i]      = nullptr;
    }

    // Background rects
    m_solidBackground.setFillColor(sf::Color(10, 13, 28));
    m_tintRect.setFillColor(sf::Color(10, 13, 28, 175));
    m_failTintRect.setFillColor(sf::Color(120, 20, 30, 130));
    m_divider.setFillColor(sf::Color(255, 235, 248, 45));

    // Initialise star shapes (geometry only; colours set in updateLayout)
    for (int i = 0; i < 3; ++i) {
        buildStarShape(m_stars[i], 44.0f);
        m_starGlows[i].setRadius(62.0f);
        m_starGlows[i].setOrigin(62.0f, 62.0f);
    }

    loadFont("");
    loadBackground("result_screen.jpg");
    loadFailBackground("intruder.jpg");
    configureButtons();
    updateLayout(m_windowSize.x, m_windowSize.y);
}

ResultScreen::~ResultScreen() {
    destroyTexts();
    delete m_bgSprite;
    delete m_failBgSprite;
}

void ResultScreen::setGameplayScreen(GameplayScreen* gpScreen) {
    m_gameplayScreen = gpScreen;
}

// ---------------------------------------------------------------------------
// setResult
// ---------------------------------------------------------------------------
void ResultScreen::setResult(int score, int steps, int optimal, int stars, const char* levelName,
                             int penalties, bool isWin, int currentLevelId, int nextLevelId,
                             bool isEndless, GameplayScreen* sourceGameplay,
                             const char* sortedArrayText, const char* achievementBadge) {
    m_score                = score;
    m_steps                = steps;
    m_optimal              = optimal;
    m_penalties            = penalties;
    m_isWin                = isWin;
    m_starsEarned          = isWin ? numClampInt(stars, 0, 3) : 0;
    m_currentLevelId       = currentLevelId;
    m_nextLevelId          = nextLevelId;
    m_isEndless            = isEndless;
    m_sourceGameplayScreen = sourceGameplay;

    m_levelName        = levelName ? levelName : "";
    m_sortedArrayText  = sortedArrayText ? sortedArrayText : "";
    m_achievementBadge = achievementBadge ? achievementBadge : "";

    configureButtons();
    if (m_fontLoaded) {
        updateStatsTexts();
        updateLayout(m_windowSize.x, m_windowSize.y);
    }
}

void ResultScreen::configureButtons() {
    for (int i = 0; i < 3; ++i) {
        m_btnActions[i] = BTN_NONE;
    }

    if (m_isEndless) {
        // ENDLESS is the last level of Act 3: no [Next Level], only [Back to Map]
        m_activeBtnCount = 1;
        m_btnActions[0]  = BTN_BACK_TO_MAP;
    } else if (m_isWin) {
        if (m_nextLevelId != -1) {
            m_activeBtnCount = 2;
            m_btnActions[0]  = BTN_NEXT_LEVEL;
            m_btnActions[1]  = BTN_BACK_TO_MAP;
        } else {
            m_activeBtnCount = 1;
            m_btnActions[0]  = BTN_BACK_TO_MAP;
        }
    } else {
        // Level failed: [Retry] + [Back to Map] (no [Next Level])
        m_activeBtnCount = 2;
        m_btnActions[0]  = BTN_RETRY;
        m_btnActions[1]  = BTN_BACK_TO_MAP;
    }

    if (m_fontLoaded) {
        for (int i = 0; i < 3; ++i) {
            if (!m_btnText[i]) continue;
            if (m_btnActions[i] == BTN_NEXT_LEVEL) {
                m_btnText[i]->setString("NEXT LEVEL");
                m_btnText[i]->setFillColor(sf::Color(255, 225, 95));
            } else if (m_btnActions[i] == BTN_RETRY) {
                m_btnText[i]->setString("RETRY");
                m_btnText[i]->setFillColor(sf::Color::White);
            } else if (m_btnActions[i] == BTN_BACK_TO_MAP) {
                m_btnText[i]->setString("BACK TO MAP");
                m_btnText[i]->setFillColor(sf::Color::White);
            } else {
                m_btnText[i]->setString("");
            }
        }
    }
}

void ResultScreen::activateButtonAction(int action) {
    if (action == BTN_NEXT_LEVEL) {
        if (m_nextLevelId != -1) {
            GameplayScreen* targetGp = (m_gameplayScreen != nullptr) ? m_gameplayScreen : m_sourceGameplayScreen;
            cout << "[ResultScreen] Next Level requested -> levelId=" << m_nextLevelId << endl;
            if (targetGp != nullptr) {
                targetGp->startCampaignLevel(m_nextLevelId);
            }
            m_nextScreen = ScreenID::GAMEPLAY;
        }
    } else if (action == BTN_RETRY) {
        GameplayScreen* targetGp = (m_sourceGameplayScreen != nullptr) ? m_sourceGameplayScreen : m_gameplayScreen;
        cout << "[ResultScreen] Retry requested -> levelId=" << m_currentLevelId << endl;
        if (targetGp != nullptr) {
            targetGp->startCampaignLevel(m_currentLevelId);
        }
        m_nextScreen = (m_sourceGameplayScreen != nullptr && m_sourceGameplayScreen != m_gameplayScreen)
            ? ScreenID::ENDLESS
            : ScreenID::GAMEPLAY;
    } else if (action == BTN_BACK_TO_MAP) {
        if (m_isEndless) {
            GameplayScreen* srcGp = (m_sourceGameplayScreen != nullptr) ? m_sourceGameplayScreen : m_gameplayScreen;
            if (srcGp != nullptr && srcGp->getLevelManager() != nullptr) {
                srcGp->getLevelManager()->saveEndlessRunToLeaderboard();
            }
        }
        cout << "[ResultScreen] Back to Map requested" << endl;
        m_nextScreen = ScreenID::CAMPAIGN_MAP;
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

    const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
    const sf::Font& body = (bodyFont != nullptr) ? *bodyFont : m_font;
    const sf::Font* gartuxFont = GameFonts::gartuxGridFont();
    const sf::Font& btnFont = (gartuxFont != nullptr) ? *gartuxFont : body;

    // Level name label (top of card)
    m_levelNameText = new sf::Text("", body, GameFonts::scaleFont(14));
    m_levelNameText->setFillColor(sf::Color(180, 198, 235, 220));

    // Title shadow + title
    m_titleShadowText = new sf::Text("LEVEL COMPLETE", m_font, GameFonts::scaleFont(44));
    m_titleShadowText->setFillColor(sf::Color(245, 166, 35, 120));
    m_titleShadowText->setStyle(sf::Text::Bold);

    m_titleText = new sf::Text("LEVEL COMPLETE", m_font, GameFonts::scaleFont(44));
    m_titleText->setFillColor(sf::Color(255, 215, 0));
    m_titleText->setStyle(sf::Text::Bold);

    // Subtitle
    m_subtitleText = new sf::Text("V A U L T   C L E A R E D", body, GameFonts::scaleFont(14));
    m_subtitleText->setFillColor(sf::Color(180, 198, 235, 220));

    // Stats texts
    m_scoreText   = new sf::Text("", body, GameFonts::scaleFont(19));
    m_scoreText->setFillColor(sf::Color::White);

    m_stepsText   = new sf::Text("", body, GameFonts::scaleFont(19));
    m_stepsText->setFillColor(sf::Color::White);

    m_optimalText = new sf::Text("", body, GameFonts::scaleFont(19));
    m_optimalText->setFillColor(sf::Color::White);

    for (int i = 0; i < 3; ++i) {
        m_btnText[i] = new sf::Text("", btnFont, GameFonts::scaleFont(17));
        m_btnText[i]->setFillColor(sf::Color::White);
        m_btnText[i]->setStyle(sf::Text::Bold);
    }

    configureButtons();
    updateStatsTexts();
    updateLayout(m_windowSize.x, m_windowSize.y);
    return true;
}

// ---------------------------------------------------------------------------
// loadBackground / loadFailBackground
// ---------------------------------------------------------------------------
bool ResultScreen::loadBackground(const std::string& texturePath) {
    std::string candidates[4] = {
        texturePath,
        "assets/Backgrounds/" + texturePath,
        "../assets/Backgrounds/" + texturePath,
        "../../assets/Backgrounds/" + texturePath
    };
    for (int i = 0; i < 4; ++i) {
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

bool ResultScreen::loadFailBackground(const std::string& texturePath) {
    std::string candidates[4] = {
        texturePath,
        "assets/Backgrounds/" + texturePath,
        "../assets/Backgrounds/" + texturePath,
        "../../assets/Backgrounds/" + texturePath
    };
    for (int i = 0; i < 4; ++i) {
        if (fileExists(candidates[i]) && m_failBgTexture.loadFromFile(candidates[i])) {
            m_failBgTexture.setSmooth(true);
            delete m_failBgSprite;
            m_failBgSprite = new sf::Sprite(m_failBgTexture);
            m_hasFailBgTexture = true;
            sf::Vector2u texSize = m_failBgTexture.getSize();
            if (texSize.x > 0 && texSize.y > 0) {
                m_failBgSprite->setScale(
                    m_windowSize.x / static_cast<float>(texSize.x),
                    m_windowSize.y / static_cast<float>(texSize.y));
            }
            return true;
        }
    }
    m_hasFailBgTexture = false;
    return false;
}

// ---------------------------------------------------------------------------
// updateStatsTexts  — format stats and re-centre them in the card
// ---------------------------------------------------------------------------
void ResultScreen::updateStatsTexts() {
    if (!m_fontLoaded) return;

    if (m_titleText && m_titleShadowText) {
        if (m_isWin) {
            m_titleText->setString("LEVEL COMPLETE");
            m_titleShadowText->setString("LEVEL COMPLETE");
            m_titleText->setFillColor(sf::Color(255, 215, 0));
            m_titleShadowText->setFillColor(sf::Color(245, 166, 35, 120));
        } else {
            const char* failTitle = m_isEndless ? "ENDLESS RUN OVER" : "ALARM TRIGGERED";
            m_titleText->setString(failTitle);
            m_titleShadowText->setString(failTitle);
            m_titleText->setFillColor(sf::Color(235, 80, 85));
            m_titleShadowText->setFillColor(sf::Color(120, 20, 30, 150));
        }
    }

    if (m_subtitleText) {
        if (m_isWin) {
            m_subtitleText->setString("V A U L T   C L E A R E D");
        } else if (m_isEndless) {
            m_subtitleText->setString("S U R V I V A L   R U N   S A V E D");
        } else {
            m_subtitleText->setString("G U A R D S   H A V E   A R R I V E D");
        }
    }

    if (m_scoreText) {
        m_scoreText->setString("Score:     " + to_string(m_score));
    }

    if (m_stepsText) {
        if (!m_isWin) {
            m_stepsText->setString("Alarm Steps: " + to_string(m_steps) + "  [ALARM FULL]");
            m_stepsText->setFillColor(sf::Color(245, 115, 120));
        } else if (m_optimal > 0 && m_steps <= m_optimal) {
            m_stepsText->setString("Steps:     " + to_string(m_steps) + "  [PERFECT]");
            m_stepsText->setFillColor(sf::Color(100, 255, 160));
        } else if (m_optimal > 0 && m_steps <= m_optimal + m_optimal / 2) {
            m_stepsText->setString("Steps:     " + to_string(m_steps) + "  [GOOD]");
            m_stepsText->setFillColor(sf::Color(200, 240, 120));
        } else {
            m_stepsText->setString("Steps:     " + to_string(m_steps));
            m_stepsText->setFillColor(sf::Color::White);
        }
    }

    if (m_optimalText) {
        m_optimalText->setString("Optimal:   " + to_string(m_optimal) + "   |   Penalties: " + to_string(m_penalties));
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

        centerText(m_levelNameText,    m_cardY + 36.0f);
        centerText(m_titleShadowText,  m_cardY + 82.0f);
        centerText(m_titleText,        m_cardY + 79.0f);
        centerText(m_subtitleText,     m_cardY + 150.0f);
        centerText(m_scoreText,        m_cardY + 372.0f);
        centerText(m_stepsText,        m_cardY + 410.0f);
        centerText(m_optimalText,      m_cardY + 448.0f);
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
    m_failTintRect.setSize(m_windowSize);
    m_failTintRect.setPosition(0.0f, 0.0f);

    if (m_hasBgTexture && m_bgSprite) {
        sf::Vector2u texSize = m_bgTexture.getSize();
        if (texSize.x > 0 && texSize.y > 0) {
            m_bgSprite->setScale(
                windowWidth  / static_cast<float>(texSize.x),
                windowHeight / static_cast<float>(texSize.y));
        }
    }
    if (m_hasFailBgTexture && m_failBgSprite) {
        sf::Vector2u texSize = m_failBgTexture.getSize();
        if (texSize.x > 0 && texSize.y > 0) {
            m_failBgSprite->setScale(
                windowWidth  / static_cast<float>(texSize.x),
                windowHeight / static_cast<float>(texSize.y));
        }
    }

    // --- Card ---
    bool hasExtraAct4 = m_isWin && (!m_sortedArrayText.empty() || !m_achievementBadge.empty());
    m_cardW = numMin(hasExtraAct4 ? 820.0f : 760.0f, windowWidth  * 0.92f);
    m_cardH = numMin(hasExtraAct4 ? 710.0f : 620.0f, windowHeight * 0.92f);
    m_cardX = numMax(0.0f, (windowWidth  - m_cardW) * 0.5f);
    m_cardY = numMax(0.0f, (windowHeight - m_cardH) * 0.5f);

    const float cardRadius = 26.0f;

    if (m_isWin) {
        drawGlassPanel(
            m_cardGlowVA, m_cardBodyVA, m_cardOutlineVA,
            m_cardX, m_cardY, m_cardW, m_cardH, cardRadius,
            sf::Color(28, 32, 58, 175), sf::Color(28, 32, 58, 175),
            sf::Color(255, 220, 100, 195), sf::Color(245, 166, 35, 175),
            sf::Color(245, 166, 35, 35));
        m_divider.setFillColor(sf::Color(255, 235, 248, 55));
    } else {
        drawGlassPanel(
            m_cardGlowVA, m_cardBodyVA, m_cardOutlineVA,
            m_cardX, m_cardY, m_cardW, m_cardH, cardRadius,
            sf::Color(30, 24, 48, 185), sf::Color(30, 24, 48, 185),
            sf::Color(245, 105, 115, 200), sf::Color(224, 75, 75, 180),
            sf::Color(224, 75, 75, 45));
        m_divider.setFillColor(sf::Color(224, 75, 75, 130));
    }

    // --- Divider ---
    m_divider.setSize(sf::Vector2f(m_cardW * 0.80f, 2.0f));
    m_divider.setOrigin(m_divider.getSize().x * 0.5f, 0.0f);
    m_divider.setPosition(m_cardX + m_cardW * 0.5f, m_cardY + 345.0f);

    // --- Buttons (1 or 2 centred horizontally) ---
    m_btnW = 240.0f;
    m_btnH = 62.0f;
    const float btnGap = 28.0f;
    int cnt = (m_activeBtnCount > 0 && m_activeBtnCount <= 3) ? m_activeBtnCount : 1;
    const float rowW   = m_btnW * static_cast<float>(cnt) + btnGap * static_cast<float>(cnt - 1);
    const float startX = (windowWidth - rowW) * 0.5f;
    m_btnY = m_cardY + m_cardH - 102.0f;

    for (int i = 0; i < cnt; ++i) {
        m_btnX[i] = startX + static_cast<float>(i) * (m_btnW + btnGap);
        updateButtonVisuals(i);
    }

    // --- Stars ---
    const float starDiameter = 88.0f;
    const float starGap      = 28.0f;
    const float starY        = m_cardY + 260.0f;
    float cardCenterX        = m_cardX + m_cardW * 0.5f;

    for (int i = 0; i < 3; ++i) {
        float starCX = cardCenterX + static_cast<float>(i - 1) * (starDiameter + starGap);

        m_stars[i].setPosition(starCX, starY);
        m_starGlows[i].setRadius(62.0f);
        m_starGlows[i].setOrigin(62.0f, 62.0f);
        m_starGlows[i].setPosition(starCX, starY);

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

        centerTextX(m_levelNameText,    m_cardY + 36.0f);
        centerTextX(m_titleShadowText,  m_cardY + 82.0f);
        centerTextX(m_titleText,        m_cardY + 79.0f);
        centerTextX(m_subtitleText,     m_cardY + 150.0f);
        centerTextX(m_scoreText,        m_cardY + 372.0f);
        centerTextX(m_stepsText,        m_cardY + 410.0f);
        centerTextX(m_optimalText,      m_cardY + 448.0f);

        for (int i = 0; i < cnt; ++i) {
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
    if (i < 0 || i >= m_activeBtnCount) return;

    sf::Color normalL(130, 90, 20);
    sf::Color normalR(190, 140, 40);
    sf::Color hoverL (170, 120, 30);
    sf::Color hoverR (230, 180, 60);

    if (!m_isWin) {
        normalL = sf::Color(140, 66, 157);
        normalR = sf::Color(211, 100, 197);
        hoverL  = sf::Color(170, 85, 192);
        hoverR  = sf::Color(235, 125, 222);
    }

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
    for (int i = 0; i < m_activeBtnCount; ++i) {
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
        for (int i = 0; i < m_activeBtnCount; ++i) {
            m_isHovered[i] = UIProcedural::isPointInPill(mp.x, mp.y, m_btnX[i], m_btnY, m_btnW, m_btnH, btnRadius);
        }
    }
    else if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            for (int i = 0; i < m_activeBtnCount; ++i) {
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
            for (int i = 0; i < m_activeBtnCount; ++i) {
                m_isHovered[i] = UIProcedural::isPointInPill(mp.x, mp.y, m_btnX[i], m_btnY, m_btnW, m_btnH, btnRadius);
                if (m_isPressed[i] && m_isHovered[i]) {
                    activateButtonAction(m_btnActions[i]);
                }
                m_isPressed[i] = false;
                updateButtonVisuals(i);
            }
        }
    }
    else if (event.type == sf::Event::KeyPressed) {
        switch (event.key.code) {
            case sf::Keyboard::R:
                if (!m_isWin && !m_isEndless) {
                    activateButtonAction(BTN_RETRY);
                }
                break;
            case sf::Keyboard::N:
                if (m_isWin && !m_isEndless && m_nextLevelId != -1) {
                    activateButtonAction(BTN_NEXT_LEVEL);
                }
                break;
            case sf::Keyboard::Return:
                if (m_activeBtnCount > 0) {
                    activateButtonAction(m_btnActions[0]);
                }
                break;
            case sf::Keyboard::Escape:
            case sf::Keyboard::M:
                activateButtonAction(BTN_BACK_TO_MAP);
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

    // Background (win uses result_screen.jpg, fail uses intruder.jpg)
    window.draw(m_solidBackground);
    if (!m_isWin && m_hasFailBgTexture && m_failBgSprite) {
        window.draw(*m_failBgSprite);
        window.draw(m_failTintRect);
    } else if (m_hasBgTexture && m_bgSprite) {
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

    // Stats texts below divider (Gartux Grid Trial for explanations/readouts)
    if (m_fontLoaded) {
        if (m_scoreText) {
            GameFonts::drawGartuxText(window, m_scoreText->getString().toAnsiString(),
                m_scoreText->getPosition().x, m_scoreText->getPosition().y,
                m_scoreText->getCharacterSize(), m_scoreText->getFillColor(),
                m_scoreText->getStyle(), m_font, true, false);
        }
        if (m_stepsText) {
            GameFonts::drawGartuxText(window, m_stepsText->getString().toAnsiString(),
                m_stepsText->getPosition().x, m_stepsText->getPosition().y,
                m_stepsText->getCharacterSize(), m_stepsText->getFillColor(),
                m_stepsText->getStyle(), m_font, true, false);
        }
        if (m_optimalText) {
            GameFonts::drawGartuxText(window, m_optimalText->getString().toAnsiString(),
                m_optimalText->getPosition().x, m_optimalText->getPosition().y,
                m_optimalText->getCharacterSize(), m_optimalText->getFillColor(),
                m_optimalText->getStyle(), m_font, true, false);
        }

        // Act 4 completion: sorted array & "Final Vault Unlocked" achievement badge
        if (m_isWin && (!m_sortedArrayText.empty() || !m_achievementBadge.empty())) {
            float cx = m_cardX + m_cardW * 0.5f;
            float curY = m_cardY + 492.0f;

            if (!m_sortedArrayText.empty()) {
                GameFonts::drawGartuxText(window, "Sorted Array: " + m_sortedArrayText,
                    cx, curY, GameFonts::scaleFont(13u),
                    sf::Color(135, 240, 185), sf::Text::Bold, m_font, true, false);
                curY += 36.0f;
            }

            if (!m_achievementBadge.empty()) {
                std::string badgeStr = "* ACHIEVEMENT: " + m_achievementBadge + " *";
                unsigned int badgeSz = GameFonts::scaleFont(14u);
                sf::Vector2f bb = GameFonts::measureGartuxText(badgeStr, badgeSz, sf::Text::Bold, m_font);
                float bw = bb.x + 38.0f;
                float bh = 38.0f;
                sf::VertexArray bBody, bOut;
                UIProcedural::buildRoundedRectangle(bBody, cx - bw * 0.5f, curY, bw, bh, bh * 0.5f,
                    sf::Color(92, 64, 14, 230), sf::Color(132, 86, 18, 230), 12);
                UIProcedural::buildRoundedRectangleOutline(bOut, cx - bw * 0.5f, curY, bw, bh, bh * 0.5f, 2.0f,
                    sf::Color(255, 220, 88, 245), sf::Color(255, 185, 50, 235), 12);
                window.draw(bBody);
                window.draw(bOut);

                GameFonts::drawGartuxText(window, badgeStr,
                    cx, curY + bh * 0.5f, badgeSz,
                    sf::Color(255, 232, 120), sf::Text::Bold, m_font, true, true);
            }
        }
    }

    // Active Buttons (1 or 2)
    for (int i = 0; i < m_activeBtnCount; ++i) {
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

    configureButtons();
    for (int i = 0; i < m_activeBtnCount; ++i) {
        updateButtonVisuals(i);
    }

    updateStatsTexts();
    updateLayout(m_windowSize.x, m_windowSize.y);
}
