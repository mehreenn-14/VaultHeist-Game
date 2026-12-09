#include "screens/PauseMenu.h"
#include "engine/GameFonts.h"
#include <iostream>
#include <fstream>
#include <cmath>

using namespace std;

const float PauseMenu::m_cardW    = 520.f;
const float PauseMenu::m_cardH    = 540.f;
const float PauseMenu::m_btnW     = 360.f;
const float PauseMenu::m_btnH     = 52.f;

namespace {

    inline float numMin(float a, float b) { return (a < b) ? a : b; }
    inline float numMax(float a, float b) { return (a > b) ? a : b; }
    inline float numAbs(float a)          { return (a < 0.f) ? -a : a; }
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

    inline float easeOutCubic(float t) {
        float u = 1.f - t;
        return 1.f - u * u * u;
    }

    // -----------------------------------------------------------------------
    // drawGlassPanel – fills three VertexArrays with the standard glass card
    // -----------------------------------------------------------------------
    void drawGlassPanel(sf::VertexArray& vaGlow,
                        sf::VertexArray& vaBody,
                        sf::VertexArray& vaOutline,
                        float x, float y, float w, float h, float radius)
    {
        UIProcedural::buildRoundedRectangleOutline(
            vaGlow,
            x - 5.f, y - 5.f, w + 10.f, h + 10.f,
            radius + 5.f, 5.f,
            sf::Color(250, 156, 223, 35), sf::Color(140, 66, 157, 30),
            12);

        UIProcedural::buildRoundedRectangle(
            vaBody,
            x, y, w, h, radius,
            sf::Color(30, 35, 60, 150), sf::Color(30, 35, 60, 150),
            12);

        UIProcedural::buildRoundedRectangleOutline(
            vaOutline,
            x, y, w, h, radius, 2.f,
            sf::Color(255, 230, 245, 180), sf::Color(250, 156, 223, 170),
            12);
    }

    // -----------------------------------------------------------------------
    // drawPillButton – gradient filled pill (Resume / Restart style)
    // -----------------------------------------------------------------------
    void drawPillButton(sf::VertexArray& vaBody,
                        sf::VertexArray& vaOutline,
                        sf::VertexArray& vaGlow,
                        float x, float y, float w, float h,
                        float hoverProgress, bool pressed, bool enabled,
                        sf::Color normalL = sf::Color(140, 66,  157),
                        sf::Color normalR = sf::Color(211, 100, 197),
                        sf::Color hoverL  = sf::Color(170, 85,  192),
                        sf::Color hoverR  = sf::Color(235, 125, 222))
    {
        if (!enabled) {
            // dim colours
            auto dim = [](sf::Color c) -> sf::Color {
                return sf::Color(
                    static_cast<sf::Uint8>(c.r * 0.45f),
                    static_cast<sf::Uint8>(c.g * 0.45f),
                    static_cast<sf::Uint8>(c.b * 0.45f),
                    c.a);
            };
            normalL = dim(normalL); normalR = dim(normalR);
            hoverL  = dim(hoverL);  hoverR  = dim(hoverR);
        }

        sf::Color currentL = UIProcedural::lerpColor(normalL, hoverL, hoverProgress);
        sf::Color currentR = UIProcedural::lerpColor(normalR, hoverR, hoverProgress);

        float px = x, py = y, pw = w, ph = h;
        if (pressed) { px += 1.5f; py += 1.5f; pw -= 3.f; ph -= 3.f; }
        float radius = ph * 0.5f;

        UIProcedural::buildRoundedRectangle(vaBody, px, py, pw, ph, radius, currentL, currentR, 14);

        sf::Color outlineNormal(255, 235, 248, enabled ? 80  : 40);
        sf::Color outlineHover (255, 240, 250, enabled ? 240 : 120);
        sf::Color currentOutline = UIProcedural::lerpColor(outlineNormal, outlineHover, hoverProgress);
        float thickness = 2.f + 1.f * hoverProgress;
        UIProcedural::buildRoundedRectangleOutline(vaOutline, px, py, pw, ph, radius, thickness,
                                                   currentOutline, currentOutline, 14);

        if (hoverProgress > 0.01f) {
            float glowPad = 6.f * hoverProgress;
            sf::Uint8 glowAlpha = static_cast<sf::Uint8>(85.f * hoverProgress);
            sf::Color glowCol(220, 110, 205, glowAlpha);
            UIProcedural::buildRoundedRectangleOutline(vaGlow,
                px - glowPad, py - glowPad, pw + glowPad * 2.f, ph + glowPad * 2.f,
                radius + glowPad, glowPad, glowCol, glowCol, 14);
        }
        else {
            vaGlow.clear();
        }
    }

    // -----------------------------------------------------------------------
    // drawOutlinePillButton – outline-only pill (Quit to Map style)
    // -----------------------------------------------------------------------
    void drawOutlinePillButton(sf::VertexArray& vaBody,
                               sf::VertexArray& vaOutline,
                               sf::VertexArray& vaGlow,
                               float x, float y, float w, float h,
                               float hoverProgress, bool pressed)
    {
        float px = x, py = y, pw = w, ph = h;
        if (pressed) { px += 1.5f; py += 1.5f; pw -= 3.f; ph -= 3.f; }
        float radius = ph * 0.5f;

        // Transparent fill with very subtle tint on hover
        sf::Color fillNormal(30, 35, 60, 0);
        sf::Color fillHover (30, 35, 60, 40);
        sf::Color fillCol = UIProcedural::lerpColor(fillNormal, fillHover, hoverProgress);
        UIProcedural::buildRoundedRectangle(vaBody, px, py, pw, ph, radius, fillCol, fillCol, 14);

        // Pink/white outline
        sf::Color outlineNormal(255, 230, 245, 180);
        sf::Color outlineHover (250, 156, 223, 220);
        sf::Color outlineCol = UIProcedural::lerpColor(outlineNormal, outlineHover, hoverProgress);
        float thickness = 2.f + 1.f * hoverProgress;
        UIProcedural::buildRoundedRectangleOutline(vaOutline, px, py, pw, ph, radius, thickness,
                                                   sf::Color(255, 230, 245, 180),
                                                   outlineCol, 14);

        if (hoverProgress > 0.01f) {
            float glowPad = 6.f * hoverProgress;
            sf::Uint8 glowAlpha = static_cast<sf::Uint8>(60.f * hoverProgress);
            sf::Color glowCol(250, 156, 223, glowAlpha);
            UIProcedural::buildRoundedRectangleOutline(vaGlow,
                px - glowPad, py - glowPad, pw + glowPad * 2.f, ph + glowPad * 2.f,
                radius + glowPad, glowPad, glowCol, glowCol, 14);
        }
        else {
            vaGlow.clear();
        }
    }

} // anonymous namespace

// ---------------------------------------------------------------------------
// Constructor
// ---------------------------------------------------------------------------
PauseMenu::PauseMenu()
    : m_windowSize(static_cast<float>(GameFonts::UI_WINDOW_WIDTH), static_cast<float>(GameFonts::UI_WINDOW_HEIGHT)),
      m_overlayAlpha(0.f),
      m_openTimer(0.f),
      m_cardAnimDone(false),
      m_closeRequested(false),
      m_action(PauseAction::None),
      m_fontLoaded(false),
      m_cardX(0.f), m_cardY(0.f),
      m_btnX(0.f),
      m_titleText(nullptr),
      m_hintText(nullptr)
{
    for (int i = 0; i < BTN_COUNT; ++i) {
        m_btnY[i]        = 0.f;
        m_hoverProgress[i] = 0.f;
        m_isHovered[i]   = false;
        m_isPressed[i]   = false;
        m_btnText[i]     = nullptr;
    }

    m_overlay.setFillColor(sf::Color(0, 0, 0, 0));

    loadFont("");
    updateLayout(m_windowSize.x, m_windowSize.y);
}

// ---------------------------------------------------------------------------
// Destructor
// ---------------------------------------------------------------------------
PauseMenu::~PauseMenu() {
    destroyTexts();
}

// ---------------------------------------------------------------------------
// destroyTexts
// ---------------------------------------------------------------------------
void PauseMenu::destroyTexts() {
    delete m_titleText; m_titleText = nullptr;
    delete m_hintText;  m_hintText  = nullptr;
    for (int i = 0; i < BTN_COUNT; ++i) {
        delete m_btnText[i];
        m_btnText[i] = nullptr;
    }
}

// ---------------------------------------------------------------------------
// loadFont
// ---------------------------------------------------------------------------
bool PauseMenu::loadFont(const std::string& fontPath) {
    if (!fontPath.empty() && fileExists(fontPath) && m_font.loadFromFile(fontPath))
        m_fontLoaded = true;

    if (!m_fontLoaded) {
        const char* fallbacks[] = {
            "assets/Fonts/SuperShiny-0v0rG.ttf",
            "SuperShiny-0v0rG.ttf",
            "../assets/Fonts/SuperShiny-0v0rG.ttf",
            "../../assets/Fonts/SuperShiny-0v0rG.ttf",
            "assets/font.ttf",
            "arial.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/arial.ttf"
        };
        for (const char* path : fallbacks) {
            if (fileExists(path) && m_font.loadFromFile(path)) {
                m_fontLoaded = true;
                break;
            }
        }
    }

    if (!m_fontLoaded) {
        cerr << "[PauseMenu] Warning: no font could be loaded. Text will not be displayed." << endl;
        return false;
    }

    destroyTexts();

    const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
    const sf::Font& body = (bodyFont != nullptr) ? *bodyFont : m_font;
    const sf::Font* gartuxFont = GameFonts::gartuxGridFont();
    const sf::Font& uiFont = (gartuxFont != nullptr) ? *gartuxFont : body;

    // Title
    m_titleText = new sf::Text("PAUSED", m_font, GameFonts::scaleFont(36));
    m_titleText->setFillColor(sf::Color(250, 156, 223));
    m_titleText->setStyle(sf::Text::Bold);

    // Hint
    m_hintText = new sf::Text("ESC to resume", uiFont, GameFonts::scaleFont(12));
    m_hintText->setFillColor(sf::Color(160, 180, 225, 200));

    // Button labels (Manual §6.4: Resume, Restart Level, Save Game, Settings, Quit to Map)
    const char* labels[BTN_COUNT] = {
        "RESUME", "RESTART LEVEL", "SAVE GAME", "SETTINGS", "QUIT TO MAP"
    };
    sf::Color btnColors[BTN_COUNT] = {
        sf::Color(255, 255, 255, 255),
        sf::Color(235, 235, 245, 235),
        sf::Color(255, 232, 145, 250),
        sf::Color(220, 235, 255, 240),
        sf::Color(250, 156, 223, 255)
    };
    for (int i = 0; i < BTN_COUNT; ++i) {
        m_btnText[i] = new sf::Text(labels[i], uiFont, GameFonts::scaleFont(15));
        m_btnText[i]->setFillColor(btnColors[i]);
        m_btnText[i]->setStyle(sf::Text::Bold);
    }

    updateLayout(m_windowSize.x, m_windowSize.y);
    return true;
}

// ---------------------------------------------------------------------------
// rebuildCard
// ---------------------------------------------------------------------------
void PauseMenu::rebuildCard() {
    float t     = numClampF(m_openTimer / 0.18f, 0.f, 1.f);
    float scale = 0.92f + 0.08f * easeOutCubic(t);

    float scaledW  = m_cardW * scale;
    float scaledH  = m_cardH * scale;
    float scaledX  = (m_windowSize.x - scaledW) * 0.5f;
    float scaledY  = (m_windowSize.y - scaledH) * 0.5f;
    float scaledR  = 26.f * scale;

    drawGlassPanel(m_cardGlowVA, m_cardBodyVA, m_cardOutlineVA,
                   scaledX, scaledY, scaledW, scaledH, scaledR);

    // Multiply all vertex alphas by t (fade in during animation)
    auto fadeVA = [&](sf::VertexArray& va) {
        for (unsigned int i = 0; i < va.getVertexCount(); ++i) {
            sf::Color c = va[i].color;
            c.a = static_cast<sf::Uint8>(c.a * t);
            va[i].color = c;
        }
    };
    fadeVA(m_cardGlowVA);
    fadeVA(m_cardBodyVA);
    fadeVA(m_cardOutlineVA);
}

// ---------------------------------------------------------------------------
// updateLayout
// ---------------------------------------------------------------------------
void PauseMenu::updateLayout(float winW, float winH) {
    m_windowSize = sf::Vector2f(winW, winH);

    m_overlay.setSize(sf::Vector2f(winW, winH));
    m_overlay.setPosition(0.f, 0.f);

    // Card centred
    m_cardX = (winW - m_cardW) * 0.5f;
    m_cardY = (winH - m_cardH) * 0.5f;

    rebuildCard();

    // Buttons
    m_btnX = (winW - m_btnW) * 0.5f;
    for (int i = 0; i < BTN_COUNT; ++i) {
        m_btnY[i] = m_cardY + 156.f + static_cast<float>(i) * 66.f;
    }

    // Title glow circle
    m_titleGlow.setRadius(135.f);
    m_titleGlow.setOrigin(135.f, 135.f);
    m_titleGlow.setPosition(winW * 0.5f, m_cardY + 84.f);
    m_titleGlow.setFillColor(sf::Color(250, 156, 223, 20));
    m_titleGlow.setOutlineThickness(0.f);

    // Divider
    m_divider.setSize(sf::Vector2f(360.f, 1.5f));
    m_divider.setOrigin(180.f, 0.f);
    m_divider.setPosition(winW * 0.5f, m_cardY + 134.f);
    m_divider.setFillColor(sf::Color(255, 235, 248, 45));

    for (int i = 0; i < BTN_COUNT; ++i)
        updateButtonVisuals(i);

    // Position texts
    if (m_fontLoaded) {
        auto centerTextX = [](sf::Text* txt, float cx, float topY) {
            if (!txt) return;
            sf::FloatRect b = txt->getLocalBounds();
            txt->setOrigin(b.left + b.width * 0.5f, b.top);
            txt->setPosition(cx, topY);
        };

        float cx = winW * 0.5f;
        centerTextX(m_titleText, cx, m_cardY + 45.f);

        // Centre each button label
        for (int i = 0; i < BTN_COUNT; ++i) {
            if (m_btnText[i]) {
                sf::FloatRect b = m_btnText[i]->getLocalBounds();
                m_btnText[i]->setOrigin(b.left + b.width * 0.5f,
                                        b.top  + b.height * 0.5f);
                m_btnText[i]->setPosition(m_btnX + m_btnW * 0.5f,
                                          m_btnY[i] + m_btnH * 0.5f);
            }
        }

        // Hint below last button
        centerTextX(m_hintText, cx, m_btnY[BTN_COUNT - 1] + m_btnH + 14.f);
    }
}

// ---------------------------------------------------------------------------
// updateButtonVisuals
// ---------------------------------------------------------------------------
void PauseMenu::updateButtonVisuals(int i) {
    float hp = m_hoverProgress[i];
    bool  pr = m_isPressed[i];
    float x  = m_btnX;
    float y  = m_btnY[i];

    switch (i) {
    case 0: // Resume – normal gradient
        drawPillButton(m_btnBodyVA[0], m_btnOutlineVA[0], m_btnGlowVA[0],
                       x, y, m_btnW, m_btnH, hp, pr, true);
        break;

    case 1: // Restart Level
    case 2: // Save Game
    case 3: { // Settings
        float d = (i == 2) ? 0.92f : 0.85f;
        drawPillButton(m_btnBodyVA[i], m_btnOutlineVA[i], m_btnGlowVA[i],
                       x, y, m_btnW, m_btnH, hp, pr, true,
                       sf::Color(static_cast<sf::Uint8>(140 * d), static_cast<sf::Uint8>(66  * d), static_cast<sf::Uint8>(157 * d)),
                       sf::Color(static_cast<sf::Uint8>(211 * d), static_cast<sf::Uint8>(100 * d), static_cast<sf::Uint8>(197 * d)),
                       sf::Color(static_cast<sf::Uint8>(170 * d), static_cast<sf::Uint8>(85  * d), static_cast<sf::Uint8>(192 * d)),
                       sf::Color(static_cast<sf::Uint8>(235 * d), static_cast<sf::Uint8>(125 * d), static_cast<sf::Uint8>(222 * d)));
        break;
    }

    case 4: // Quit to Map – outline only
        drawOutlinePillButton(m_btnBodyVA[4], m_btnOutlineVA[4], m_btnGlowVA[4],
                              x, y, m_btnW, m_btnH, hp, pr);
        break;

    default:
        break;
    }
}

// ---------------------------------------------------------------------------
// update
// ---------------------------------------------------------------------------
void PauseMenu::update(float dt) {
    // Advance open timer (rebuildCard clamps t to 1 and runs once more when reaching 1)
    m_openTimer += dt;

    if (!m_cardAnimDone) {
        if (m_openTimer >= 0.18f) {
            m_cardAnimDone = true;
        }
        rebuildCard();
    }

    // Fade overlay toward 180
    float alphaRate = 180.f / 0.15f;  // reach 180 in 0.15 s
    m_overlayAlpha  = numMin(m_overlayAlpha + alphaRate * dt, 180.f);
    m_overlay.setFillColor(sf::Color(0, 0, 0, static_cast<sf::Uint8>(m_overlayAlpha)));

    // Animate hover progress
    for (int i = 0; i < BTN_COUNT; ++i) {
        float target = m_isHovered[i] ? 1.f : 0.f;
        float prev   = m_hoverProgress[i];
        m_hoverProgress[i] += (target - m_hoverProgress[i]) * numMin(dt * 10.f, 1.f);
        if (numAbs(target - m_hoverProgress[i]) < 0.002f)
            m_hoverProgress[i] = target;

        if (m_hoverProgress[i] != prev)
            updateButtonVisuals(i);
    }
}

// ---------------------------------------------------------------------------
// handleEvent
// ---------------------------------------------------------------------------
void PauseMenu::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    // Ignore events until menu is sufficiently open
    if (m_openTimer < 0.14f) return;

    if (event.type == sf::Event::MouseMoved) {
        sf::Vector2f mp = window.mapPixelToCoords(
            sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
        for (int i = 0; i < BTN_COUNT; ++i) {
            m_isHovered[i] = UIProcedural::isPointInPill(
                mp.x, mp.y, m_btnX, m_btnY[i], m_btnW, m_btnH, m_btnH * 0.5f);
        }
    }
    else if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mp = window.mapPixelToCoords(
                sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            for (int i = 0; i < BTN_COUNT; ++i) {
                bool inBtn = UIProcedural::isPointInPill(
                    mp.x, mp.y, m_btnX, m_btnY[i], m_btnW, m_btnH, m_btnH * 0.5f);
                m_isHovered[i] = inBtn;
                if (inBtn) {
                    m_isPressed[i] = true;
                    updateButtonVisuals(i);
                }
            }
        }
    }
    else if (event.type == sf::Event::MouseButtonReleased) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mp = window.mapPixelToCoords(
                sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            for (int i = 0; i < BTN_COUNT; ++i) {
                bool inBtn = UIProcedural::isPointInPill(
                    mp.x, mp.y, m_btnX, m_btnY[i], m_btnW, m_btnH, m_btnH * 0.5f);
                m_isHovered[i] = inBtn;

                if (m_isPressed[i] && inBtn) {
                    switch (i) {
                    case 0:
                        m_closeRequested = true;
                        m_action = PauseAction::Resume;
                        break;
                    case 1:
                        cout << "[PauseMenu] Restart requested" << endl;
                        m_closeRequested = true;
                        m_action = PauseAction::Restart;
                        break;
                    case 2:
                        m_closeRequested = true;
                        m_action = PauseAction::SaveGame;
                        break;
                    case 3:
                        m_closeRequested = true;
                        m_action = PauseAction::Settings;
                        break;
                    case 4:
                        m_closeRequested = true;
                        m_action = PauseAction::QuitToMap;
                        break;
                    }
                }
                m_isPressed[i] = false;
                updateButtonVisuals(i);
            }
        }
    }
    else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Escape) {
            m_closeRequested = true;
            m_action = PauseAction::Resume;
        }
    }
}

// ---------------------------------------------------------------------------
// draw
// ---------------------------------------------------------------------------
void PauseMenu::draw(sf::RenderWindow& window) {
    // Resize check
    sf::Vector2u curSize = window.getSize();
    if (numAbs(static_cast<float>(curSize.x) - m_windowSize.x) > 1.f ||
        numAbs(static_cast<float>(curSize.y) - m_windowSize.y) > 1.f) {
        updateLayout(static_cast<float>(curSize.x),
                     static_cast<float>(curSize.y));
    }

    // Semi-transparent overlay
    window.draw(m_overlay);

    // Glass card
    window.draw(m_cardGlowVA);
    window.draw(m_cardBodyVA);
    window.draw(m_cardOutlineVA);

    // Decorative glow behind title
    window.draw(m_titleGlow);

    // Divider line
    window.draw(m_divider);

    // Buttons
    for (int i = 0; i < BTN_COUNT; ++i) {
        if (m_hoverProgress[i] > 0.01f && m_btnGlowVA[i].getVertexCount() > 0)
            window.draw(m_btnGlowVA[i]);
        window.draw(m_btnBodyVA[i]);
        window.draw(m_btnOutlineVA[i]);
    }

    // Texts
    if (m_fontLoaded) {
        if (m_titleText) window.draw(*m_titleText);
        for (int i = 0; i < BTN_COUNT; ++i) {
            if (m_btnText[i]) window.draw(*m_btnText[i]);
        }
        if (m_hintText) window.draw(*m_hintText);
    }
}

// ---------------------------------------------------------------------------
// getNextScreen / resetNextScreen
// ---------------------------------------------------------------------------
int PauseMenu::getNextScreen() const {
    // PauseMenu is a modal overlay; the owning screen decides transitions.
    return ScreenID::NONE;
}

void PauseMenu::resetNextScreen() {
    // No-op for PauseMenu; it is not a full screen.
}

// ---------------------------------------------------------------------------
// Accessors
// ---------------------------------------------------------------------------
bool PauseMenu::isCloseRequested() const {
    return m_closeRequested;
}

int PauseMenu::getAction() const {
    return m_action;
}

// ---------------------------------------------------------------------------
// onEnter – call this every time the game is paused
// ---------------------------------------------------------------------------
void PauseMenu::onEnter() {
    m_overlayAlpha   = 0.f;
    m_openTimer      = 0.f;
    m_cardAnimDone   = false;
    m_closeRequested = false;
    m_action         = PauseAction::None;

    for (int i = 0; i < BTN_COUNT; ++i) {
        m_hoverProgress[i] = 0.f;
        m_isHovered[i]     = false;
        m_isPressed[i]     = false;
    }

    m_overlay.setFillColor(sf::Color(0, 0, 0, 0));
    rebuildCard();
    for (int i = 0; i < BTN_COUNT; ++i)
        updateButtonVisuals(i);
}
