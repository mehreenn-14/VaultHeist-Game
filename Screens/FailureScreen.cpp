#include "FailureScreen.h"
#include "GameFonts.h"
#include <iostream>
#include <fstream>
#include <cmath>

using namespace std;

// ---------------------------------------------------------------------------
// Anonymous namespace – local helpers
// ---------------------------------------------------------------------------
namespace {

    inline float numMin(float a, float b) { return (a < b) ? a : b; }
    inline float numMax(float a, float b) { return (a > b) ? a : b; }
    inline float numAbs(float a) { return (a < 0.0f) ? -a : a; }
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

    // ------------------------------------------------------------------
    // drawGlassPanel – populates three vertex arrays for a rounded-rect card
    // ------------------------------------------------------------------
    void drawGlassPanel(
        sf::VertexArray& vaGlow,
        sf::VertexArray& vaBody,
        sf::VertexArray& vaOutline,
        float x, float y, float w, float h, float radius)
    {
        UIProcedural::buildRoundedRectangleOutline(
            vaGlow,
            x - 5.f, y - 5.f, w + 10.f, h + 10.f, radius + 5.f,
            5.f,
            sf::Color(250, 156, 223, 35), sf::Color(140, 66, 157, 30),
            12);

        UIProcedural::buildRoundedRectangle(
            vaBody,
            x, y, w, h, radius,
            sf::Color(30, 35, 60, 150), sf::Color(30, 35, 60, 150),
            12);

        UIProcedural::buildRoundedRectangleOutline(
            vaOutline,
            x, y, w, h, radius,
            2.f,
            sf::Color(255, 230, 245, 180), sf::Color(250, 156, 223, 170),
            12);
    }

    // ------------------------------------------------------------------
    // drawPillButton – standard filled gradient pill (Retry style)
    // ------------------------------------------------------------------
    void drawPillButton(
        sf::VertexArray& vaBody,
        sf::VertexArray& vaOutline,
        sf::VertexArray& vaGlow,
        float x, float y, float w, float h,
        float hoverProgress, bool pressed, bool enabled)
    {
        sf::Color normalL(140, 66, 157);
        sf::Color normalR(211, 100, 197);
        sf::Color hoverL(170, 85, 192);
        sf::Color hoverR(235, 125, 222);

        if (!enabled) {
            normalL = sf::Color(
                static_cast<sf::Uint8>(normalL.r * 0.45f),
                static_cast<sf::Uint8>(normalL.g * 0.45f),
                static_cast<sf::Uint8>(normalL.b * 0.45f));
            normalR = sf::Color(
                static_cast<sf::Uint8>(normalR.r * 0.45f),
                static_cast<sf::Uint8>(normalR.g * 0.45f),
                static_cast<sf::Uint8>(normalR.b * 0.45f));
            hoverL = normalL;
            hoverR = normalR;
        }

        sf::Color currentL = UIProcedural::lerpColor(normalL, hoverL, hoverProgress);
        sf::Color currentR = UIProcedural::lerpColor(normalR, hoverR, hoverProgress);

        if (pressed) { x += 1.5f; y += 1.5f; w -= 3.f; h -= 3.f; }
        float radius = h * 0.5f;

        UIProcedural::buildRoundedRectangle(vaBody, x, y, w, h, radius, currentL, currentR, 14);

        sf::Color outNormal(255, 235, 248, enabled ? 80 : 40);
        sf::Color outHover(255, 240, 250, enabled ? 240 : 120);
        sf::Color currentOut = UIProcedural::lerpColor(outNormal, outHover, hoverProgress);
        float thickness = 2.f + 1.f * hoverProgress;
        UIProcedural::buildRoundedRectangleOutline(vaOutline, x, y, w, h, radius, thickness, currentOut, currentOut, 14);

        if (hoverProgress > 0.01f) {
            float glowPad = 6.f * hoverProgress;
            sf::Uint8 glowAlpha = static_cast<sf::Uint8>(85.f * hoverProgress);
            sf::Color glowCol(220, 110, 205, glowAlpha);
            UIProcedural::buildRoundedRectangleOutline(
                vaGlow,
                x - glowPad, y - glowPad, w + glowPad * 2.f, h + glowPad * 2.f,
                radius + glowPad, glowPad, glowCol, glowCol, 14);
        } else {
            vaGlow.clear();
        }
    }

    // ------------------------------------------------------------------
    // drawOutlinePillButton – transparent fill + red/pink outline (Main Menu style)
    // ------------------------------------------------------------------
    void drawOutlinePillButton(
        sf::VertexArray& vaBody,
        sf::VertexArray& vaOutline,
        sf::VertexArray& vaGlow,
        float x, float y, float w, float h,
        float hoverProgress, bool pressed)
    {
        if (pressed) { x += 1.5f; y += 1.5f; w -= 3.f; h -= 3.f; }
        float radius = h * 0.5f;

        // Nearly-transparent dark fill
        sf::Color fillNormal(30, 35, 60, 150);
        sf::Color fillHover(50, 20, 30, 180);
        sf::Color currentFill = UIProcedural::lerpColor(fillNormal, fillHover, hoverProgress);
        UIProcedural::buildRoundedRectangle(vaBody, x, y, w, h, radius, currentFill, currentFill, 14);

        // Pink/red outline
        sf::Color outNormal(224, 75, 75, 160);
        sf::Color outHover(255, 120, 120, 240);
        sf::Color currentOut = UIProcedural::lerpColor(outNormal, outHover, hoverProgress);
        float thickness = 2.f + 1.f * hoverProgress;
        UIProcedural::buildRoundedRectangleOutline(vaOutline, x, y, w, h, radius, thickness, currentOut, currentOut, 14);

        if (hoverProgress > 0.01f) {
            float glowPad = 6.f * hoverProgress;
            sf::Uint8 glowAlpha = static_cast<sf::Uint8>(70.f * hoverProgress);
            sf::Color glowCol(224, 75, 75, glowAlpha);
            UIProcedural::buildRoundedRectangleOutline(
                vaGlow,
                x - glowPad, y - glowPad, w + glowPad * 2.f, h + glowPad * 2.f,
                radius + glowPad, glowPad, glowCol, glowCol, 14);
        } else {
            vaGlow.clear();
        }
    }

} // anonymous namespace

// ---------------------------------------------------------------------------
// Constructor
// ---------------------------------------------------------------------------
FailureScreen::FailureScreen()
    : m_windowSize(static_cast<float>(GameFonts::UI_WINDOW_WIDTH), static_cast<float>(GameFonts::UI_WINDOW_HEIGHT)),
      m_bgSprite(nullptr), m_hasBgTexture(false),
      m_fontLoaded(false),
      m_cardX(0.f), m_cardY(0.f), m_cardW(680.f), m_cardH(500.f),
      m_btnY(0.f), m_btnW(240.f), m_btnH(62.f),
      m_animTime(0.f),
      m_nextScreen(ScreenID::NONE),
      m_titleShadowText(nullptr), m_titleText(nullptr),
      m_subtitleText(nullptr), m_bodyText1(nullptr), m_bodyText2(nullptr)
{
    m_btnX[0] = 0.f;
    m_btnX[1] = 0.f;

    for (int i = 0; i < 2; ++i) {
        m_hoverProgress[i] = 0.f;
        m_isHovered[i]     = false;
        m_isPressed[i]     = false;
        m_btnText[i]       = nullptr;
    }

    m_solidBackground.setFillColor(sf::Color(10, 13, 28));
    m_redTintRect.setFillColor(sf::Color(120, 20, 30, 120));
    m_vignetteRect.setFillColor(sf::Color(224, 75, 75, 0));
    m_divider.setFillColor(sf::Color(224, 75, 75, 120));

    loadFont("");
    loadBackground("intruder.jpg");
    updateLayout(m_windowSize.x, m_windowSize.y);
}

// ---------------------------------------------------------------------------
// Destructor
// ---------------------------------------------------------------------------
FailureScreen::~FailureScreen() {
    destroyTexts();
    delete m_bgSprite;
}

// ---------------------------------------------------------------------------
// destroyTexts
// ---------------------------------------------------------------------------
void FailureScreen::destroyTexts() {
    delete m_titleShadowText; m_titleShadowText = nullptr;
    delete m_titleText;       m_titleText       = nullptr;
    delete m_subtitleText;    m_subtitleText    = nullptr;
    delete m_bodyText1;       m_bodyText1       = nullptr;
    delete m_bodyText2;       m_bodyText2       = nullptr;
    for (int i = 0; i < 2; ++i) { delete m_btnText[i]; m_btnText[i] = nullptr; }
}

// ---------------------------------------------------------------------------
// loadFont
// ---------------------------------------------------------------------------
bool FailureScreen::loadFont(const std::string& fontPath) {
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
        cerr << "[FailureScreen] Warning: no font could be loaded. Text will not be displayed." << endl;
        return false;
    }

    destroyTexts();

    const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
    const sf::Font& body = (bodyFont != nullptr) ? *bodyFont : m_font;
    const sf::Font* gartuxFont = GameFonts::gartuxGridFont();
    const sf::Font& btnFont = (gartuxFont != nullptr) ? *gartuxFont : body;

    auto makeText = [&](const std::string& str, unsigned int sz, sf::Color col, bool bold = false) -> sf::Text* {
        sf::Text* t = new sf::Text(str, m_font, sz);
        t->setFillColor(col);
        if (bold) t->setStyle(sf::Text::Bold);
        return t;
    };

    auto makeBodyText = [&](const std::string& str, unsigned int sz, sf::Color col, bool bold = false) -> sf::Text* {
        sf::Text* t = new sf::Text(str, body, sz);
        t->setFillColor(col);
        if (bold) t->setStyle(sf::Text::Bold);
        return t;
    };

    auto makeBtnText = [&](const std::string& str, unsigned int sz, sf::Color col, bool bold = false) -> sf::Text* {
        sf::Text* t = new sf::Text(str, btnFont, sz);
        t->setFillColor(col);
        if (bold) t->setStyle(sf::Text::Bold);
        return t;
    };

    m_titleShadowText = makeText("ALARM TRIGGERED", GameFonts::scaleFont(40), sf::Color(120, 20, 30, 150), true);
    m_titleText       = makeText("ALARM TRIGGERED", GameFonts::scaleFont(40), sf::Color(224, 75, 75),       true);
    m_subtitleText    = makeBodyText("GUARDS HAVE ARRIVED.",                   GameFonts::scaleFont(14), sf::Color(160, 180, 225, 200));
    m_bodyText1       = makeBodyText("Your cover was blown. The alarm meter",  GameFonts::scaleFont(14), sf::Color(160, 180, 225, 200));
    m_bodyText2       = makeBodyText("reached maximum capacity.",              GameFonts::scaleFont(14), sf::Color(160, 180, 225, 200));
    m_btnText[0]      = makeBtnText("RETRY",       GameFonts::scaleFont(14), sf::Color::White, true);
    m_btnText[1]      = makeBtnText("BACK TO MAP", GameFonts::scaleFont(14), sf::Color::White, true);

    updateLayout(m_windowSize.x, m_windowSize.y);
    return true;
}

// ---------------------------------------------------------------------------
// loadBackground
// ---------------------------------------------------------------------------
bool FailureScreen::loadBackground(const std::string& texturePath) {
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
    cerr << "[FailureScreen] Warning: background '" << texturePath << "' not found. Using solid colour." << endl;
    m_hasBgTexture = false;
    return false;
}

// ---------------------------------------------------------------------------
// updateLayout
// ---------------------------------------------------------------------------
void FailureScreen::updateLayout(float winW, float winH) {
    m_windowSize = sf::Vector2f(winW, winH);

    // Backgrounds
    m_solidBackground.setSize(sf::Vector2f(winW, winH));
    m_solidBackground.setPosition(0.f, 0.f);

    m_redTintRect.setSize(sf::Vector2f(winW, winH));
    m_redTintRect.setPosition(0.f, 0.f);

    m_vignetteRect.setSize(sf::Vector2f(winW, winH));
    m_vignetteRect.setPosition(0.f, 0.f);

    // Rescale background sprite
    if (m_hasBgTexture && m_bgSprite) {
        sf::Vector2u texSize = m_bgTexture.getSize();
        if (texSize.x > 0 && texSize.y > 0)
            m_bgSprite->setScale(winW / static_cast<float>(texSize.x),
                                 winH / static_cast<float>(texSize.y));
    }

    // Card (680 x 500, centred)
    m_cardW = numMin(680.f, winW * 0.9f);
    m_cardH = numMin(500.f, winH * 0.9f);
    m_cardX = (winW - m_cardW) * 0.5f;
    m_cardY = (winH - m_cardH) * 0.5f;
    float cardRadius = 24.f;

    drawGlassPanel(m_cardGlowVA, m_cardBodyVA, m_cardOutlineVA,
                   m_cardX, m_cardY, m_cardW, m_cardH, cardRadius);

    // Red divider (under subtitle)
    m_divider.setSize(sf::Vector2f(m_cardW * 0.6f, 2.f));
    m_divider.setOrigin(m_divider.getSize().x * 0.5f, 0.f);
    m_divider.setPosition(m_cardX + m_cardW * 0.5f, m_cardY + 165.f);

    // Buttons
    float totalBtnW = m_btnW * 2.f + 26.f;
    float startX    = (winW - totalBtnW) * 0.5f;
    m_btnX[0] = startX;
    m_btnX[1] = startX + m_btnW + 26.f;
    m_btnY    = m_cardY + m_cardH - 104.f;

    updateButtonVisuals(0);
    updateButtonVisuals(1);

    // Position texts
    if (m_fontLoaded && m_titleText) {
        auto centerTextX = [](sf::Text* txt, float cx, float topY) {
            if (!txt) return;
            sf::FloatRect b = txt->getLocalBounds();
            txt->setOrigin(b.left + b.width * 0.5f, b.top);
            txt->setPosition(cx, topY);
        };

        float cardCX = m_cardX + m_cardW * 0.5f;

        centerTextX(m_titleShadowText, cardCX + 3.f, m_cardY + 48.f + 3.f);
        centerTextX(m_titleText,       cardCX,        m_cardY + 48.f);

        centerTextX(m_subtitleText, cardCX, m_cardY + 128.f);

        centerTextX(m_bodyText1, cardCX, m_cardY + 198.f);
        centerTextX(m_bodyText2, cardCX, m_cardY + 230.f);

        // Button texts – centred in each button
        for (int i = 0; i < 2; ++i) {
            if (!m_btnText[i]) continue;
            sf::FloatRect b = m_btnText[i]->getLocalBounds();
            m_btnText[i]->setOrigin(b.left + b.width * 0.5f, b.top + b.height * 0.5f);
            m_btnText[i]->setPosition(m_btnX[i] + m_btnW * 0.5f,
                                       m_btnY  + m_btnH * 0.5f);
        }
    }
}

// ---------------------------------------------------------------------------
// updateButtonVisuals
// ---------------------------------------------------------------------------
void FailureScreen::updateButtonVisuals(int i) {
    float bx = m_btnX[i];
    float by = m_btnY;
    float bw = m_btnW;
    float bh = m_btnH;

    if (i == 0) {
        // Retry – normal filled gradient pill
        drawPillButton(m_btnBodyVA[i], m_btnOutlineVA[i], m_btnGlowVA[i],
                       bx, by, bw, bh,
                       m_hoverProgress[i], m_isPressed[i], true);
    } else {
        // Main Menu – outline-only style
        drawOutlinePillButton(m_btnBodyVA[i], m_btnOutlineVA[i], m_btnGlowVA[i],
                              bx, by, bw, bh,
                              m_hoverProgress[i], m_isPressed[i]);
    }
}

// ---------------------------------------------------------------------------
// update
// ---------------------------------------------------------------------------
void FailureScreen::update(float dt) {
    m_animTime += dt;

    // Pulsing red vignette alpha (0 – 30)
    float alpha = (std::sin(m_animTime * 3.f) * 0.5f + 0.5f) * 30.f;
    m_vignetteRect.setFillColor(sf::Color(224, 75, 75, static_cast<sf::Uint8>(alpha)));

    // Advance hover progress for each button
    for (int i = 0; i < 2; ++i) {
        float target  = m_isHovered[i] ? 1.f : 0.f;
        float prev    = m_hoverProgress[i];
        float speed   = 10.f;
        m_hoverProgress[i] += (target - m_hoverProgress[i]) * numMin(dt * speed, 1.f);
        if (numAbs(target - m_hoverProgress[i]) < 0.002f)
            m_hoverProgress[i] = target;

        if (m_hoverProgress[i] != prev)
            updateButtonVisuals(i);
    }
}

// ---------------------------------------------------------------------------
// handleEvent
// ---------------------------------------------------------------------------
void FailureScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {

    auto buttonHit = [&](const sf::Vector2f& mp) -> int {
        for (int i = 0; i < 2; ++i) {
            float r = m_btnH * 0.5f;
            if (UIProcedural::isPointInPill(mp.x, mp.y, m_btnX[i], m_btnY, m_btnW, m_btnH, r))
                return i;
        }
        return -1;
    };

    if (event.type == sf::Event::MouseMoved) {
        sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
        int hit = buttonHit(mp);
        for (int i = 0; i < 2; ++i)
            m_isHovered[i] = (i == hit);
    }
    else if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            int hit = buttonHit(mp);
            for (int i = 0; i < 2; ++i) {
                m_isHovered[i] = (i == hit);
                m_isPressed[i] = (i == hit);
                if (m_isPressed[i]) updateButtonVisuals(i);
            }
        }
    }
    else if (event.type == sf::Event::MouseButtonReleased) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            int hit = buttonHit(mp);
            for (int i = 0; i < 2; ++i) {
                m_isHovered[i] = (i == hit);
                if (m_isPressed[i] && m_isHovered[i]) {
                    if (i == 0) {
                        cout << "[FailureScreen] Retry" << endl;
                        m_nextScreen = ScreenID::GAMEPLAY;
                    } else {
                        cout << "[FailureScreen] Back to Map" << endl;
                        m_nextScreen = ScreenID::CAMPAIGN_MAP;
                    }
                }
                m_isPressed[i] = false;
                updateButtonVisuals(i);
            }
        }
    }
    else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::R) {
            cout << "[FailureScreen] Retry (keyboard)" << endl;
            m_nextScreen = ScreenID::GAMEPLAY;
        }
        else if (event.key.code == sf::Keyboard::Escape ||
                 event.key.code == sf::Keyboard::M) {
            cout << "[FailureScreen] Back to Map (keyboard)" << endl;
            m_nextScreen = ScreenID::CAMPAIGN_MAP;
        }
    }
}

// ---------------------------------------------------------------------------
// draw
// ---------------------------------------------------------------------------
void FailureScreen::draw(sf::RenderWindow& window) {
    sf::Vector2u curSize = window.getSize();
    if (numAbs(static_cast<float>(curSize.x) - m_windowSize.x) > 1.f ||
        numAbs(static_cast<float>(curSize.y) - m_windowSize.y) > 1.f) {
        updateLayout(static_cast<float>(curSize.x), static_cast<float>(curSize.y));
    }

    // Solid colour base
    window.draw(m_solidBackground);

    // Background texture + red tint
    if (m_hasBgTexture && m_bgSprite) {
        window.draw(*m_bgSprite);
        window.draw(m_redTintRect);
    }

    // Pulsing red vignette (on top of bg, beneath card)
    window.draw(m_vignetteRect);

    // Card
    window.draw(m_cardGlowVA);
    window.draw(m_cardBodyVA);
    window.draw(m_cardOutlineVA);

    // Red divider
    window.draw(m_divider);

    // Texts
    if (m_fontLoaded) {
        if (m_titleShadowText) window.draw(*m_titleShadowText);
        if (m_titleText)       window.draw(*m_titleText);
        if (m_subtitleText)    window.draw(*m_subtitleText);
        if (m_bodyText1) {
            GameFonts::drawGartuxText(window, m_bodyText1->getString().toAnsiString(),
                m_bodyText1->getPosition().x, m_bodyText1->getPosition().y,
                m_bodyText1->getCharacterSize(), m_bodyText1->getFillColor(),
                m_bodyText1->getStyle(), m_font, true, false);
        }
        if (m_bodyText2) {
            GameFonts::drawGartuxText(window, m_bodyText2->getString().toAnsiString(),
                m_bodyText2->getPosition().x, m_bodyText2->getPosition().y,
                m_bodyText2->getCharacterSize(), m_bodyText2->getFillColor(),
                m_bodyText2->getStyle(), m_font, true, false);
        }
    }

    // Buttons
    for (int i = 0; i < 2; ++i) {
        if (m_hoverProgress[i] > 0.01f && m_btnGlowVA[i].getVertexCount() > 0)
            window.draw(m_btnGlowVA[i]);
        window.draw(m_btnBodyVA[i]);
        window.draw(m_btnOutlineVA[i]);
        if (m_fontLoaded && m_btnText[i])
            window.draw(*m_btnText[i]);
    }
}

// ---------------------------------------------------------------------------
// getNextScreen / resetNextScreen / onEnter
// ---------------------------------------------------------------------------
int FailureScreen::getNextScreen() const {
    return m_nextScreen;
}

void FailureScreen::resetNextScreen() {
    m_nextScreen = ScreenID::NONE;
}

void FailureScreen::onEnter() {
    m_animTime   = 0.f;
    m_nextScreen = ScreenID::NONE;

    for (int i = 0; i < 2; ++i) {
        m_hoverProgress[i] = 0.f;
        m_isHovered[i]     = false;
        m_isPressed[i]     = false;
        updateButtonVisuals(i);
    }

    updateLayout(m_windowSize.x, m_windowSize.y);
}
