#include "StartupScreen.h"
#include "GameFonts.h"
#include <iostream>
#include <fstream>
#include <cmath>

using namespace std;

namespace {
    inline float numMin(float a, float b) { return (a < b) ? a : b; }
    inline float numMax(float a, float b) { return (a > b) ? a : b; }
    inline float numAbs(float a) { return (a < 0.0f) ? -a : a; }
    inline float numClampF(float v, float low, float high) {
        if (v < low) return low;
        if (v > high) return high;
        return v;
    }
    inline int numClampInt(int val, int low, int high) {
        if (val < low) return low;
        if (val > high) return high;
        return val;
    }
    inline bool fileExists(const std::string& path) {
        std::ifstream f(path.c_str());
        return f.good();
    }
}

namespace UIProcedural {

    const float PI = 3.14159265358979323846f;

    sf::Color lerpColor(const sf::Color& c1, const sf::Color& c2, float t) {
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        return sf::Color(
            static_cast<sf::Uint8>(c1.r + t * (c2.r - c1.r)),
            static_cast<sf::Uint8>(c1.g + t * (c2.g - c1.g)),
            static_cast<sf::Uint8>(c1.b + t * (c2.b - c1.b)),
            static_cast<sf::Uint8>(c1.a + t * (c2.a - c1.a))
        );
    }

    bool isPointInPill(float px, float py, float x, float y, float w, float h, float r) {
        if (px < x || px > x + w || py < y || py > y + h) {
            return false;
        }
        r = numMax(0.0f, numMin(r, numMin(w * 0.5f, h * 0.5f)));
        float cx = numClampF(px, x + r, x + w - r);
        float cy = numClampF(py, y + r, y + h - r);
        float dx = px - cx;
        float dy = py - cy;
        return (dx * dx + dy * dy) <= (r * r);
    }

    void buildRoundedRectangle(sf::VertexArray& va, float x, float y, float width, float height, float radius, sf::Color colorLeft, sf::Color colorRight, int pointsPerCorner) {
        if (width <= 0.0f || height <= 0.0f) return;
        pointsPerCorner = numClampInt(pointsPerCorner, 2, 16);
        radius = numMax(0.0f, numMin(radius, numMin(width * 0.5f, height * 0.5f)));

        const int MAX_POINTS = 64;
        sf::Vector2f perimeter[MAX_POINTS];
        int totalPoints = pointsPerCorner * 4;
        int idx = 0;

        for (int i = 0; i < pointsPerCorner; ++i) {
            float angle = -PI * 0.5f + (PI * 0.5f) * (static_cast<float>(i) / (pointsPerCorner - 1));
            perimeter[idx++] = sf::Vector2f((x + width - radius) + radius * std::cos(angle), (y + radius) + radius * std::sin(angle));
        }
        for (int i = 0; i < pointsPerCorner; ++i) {
            float angle = (PI * 0.5f) * (static_cast<float>(i) / (pointsPerCorner - 1));
            perimeter[idx++] = sf::Vector2f((x + width - radius) + radius * std::cos(angle), (y + height - radius) + radius * std::sin(angle));
        }
        for (int i = 0; i < pointsPerCorner; ++i) {
            float angle = PI * 0.5f + (PI * 0.5f) * (static_cast<float>(i) / (pointsPerCorner - 1));
            perimeter[idx++] = sf::Vector2f((x + radius) + radius * std::cos(angle), (y + height - radius) + radius * std::sin(angle));
        }
        for (int i = 0; i < pointsPerCorner; ++i) {
            float angle = PI + (PI * 0.5f) * (static_cast<float>(i) / (pointsPerCorner - 1));
            perimeter[idx++] = sf::Vector2f((x + radius) + radius * std::cos(angle), (y + radius) + radius * std::sin(angle));
        }

        auto getGradColor = [&](float vx) -> sf::Color {
            float factor = (width > 0.0001f) ? ((vx - x) / width) : 0.0f;
            return lerpColor(colorLeft, colorRight, factor);
        };

        sf::Vector2f center(x + width * 0.5f, y + height * 0.5f);
        sf::Color centerColor = getGradColor(center.x);

        va.clear();
        va.setPrimitiveType(sf::Triangles);

        for (int j = 0; j < totalPoints; ++j) {
            int next = (j + 1) % totalPoints;
            va.append(sf::Vertex(center, centerColor));
            va.append(sf::Vertex(perimeter[j], getGradColor(perimeter[j].x)));
            va.append(sf::Vertex(perimeter[next], getGradColor(perimeter[next].x)));
        }
    }

    void buildRoundedRectangleOutline(sf::VertexArray& va, float x, float y, float width, float height, float radius, float thickness, sf::Color colorLeft, sf::Color colorRight, int pointsPerCorner) {
        if (width <= 0.0f || height <= 0.0f || thickness <= 0.0f) return;
        pointsPerCorner = numClampInt(pointsPerCorner, 2, 16);

        radius = numMax(0.0f, numMin(radius, numMin(width * 0.5f, height * 0.5f)));

        float innerX = x + thickness;
        float innerY = y + thickness;
        float innerWidth = width - 2.0f * thickness;
        float innerHeight = height - 2.0f * thickness;

        if (innerWidth <= 0.0f || innerHeight <= 0.0f) {
            buildRoundedRectangle(va, x, y, width, height, radius, colorLeft, colorRight, pointsPerCorner);
            return;
        }

        float innerRadius = numMax(radius - thickness, 0.0f);
        innerRadius = numMin(innerRadius, numMin(innerWidth * 0.5f, innerHeight * 0.5f));

        const int MAX_POINTS = 64;
        sf::Vector2f outerPerimeter[MAX_POINTS];
        sf::Vector2f innerPerimeter[MAX_POINTS];
        int totalPoints = pointsPerCorner * 4;
        int outIdx = 0, inIdx = 0;

        for (int i = 0; i < pointsPerCorner; ++i) {
            float angle = -PI * 0.5f + (PI * 0.5f) * (static_cast<float>(i) / (pointsPerCorner - 1));
            outerPerimeter[outIdx] = sf::Vector2f((x + width - radius) + radius * std::cos(angle), (y + radius) + radius * std::sin(angle));
            innerPerimeter[inIdx++] = sf::Vector2f((innerX + innerWidth - innerRadius) + innerRadius * std::cos(angle), (innerY + innerRadius) + innerRadius * std::sin(angle));
            outIdx++;
        }
        for (int i = 0; i < pointsPerCorner; ++i) {
            float angle = (PI * 0.5f) * (static_cast<float>(i) / (pointsPerCorner - 1));
            outerPerimeter[outIdx] = sf::Vector2f((x + width - radius) + radius * std::cos(angle), (y + height - radius) + radius * std::sin(angle));
            innerPerimeter[inIdx++] = sf::Vector2f((innerX + innerWidth - innerRadius) + innerRadius * std::cos(angle), (innerY + innerHeight - innerRadius) + innerRadius * std::sin(angle));
            outIdx++;
        }
        for (int i = 0; i < pointsPerCorner; ++i) {
            float angle = PI * 0.5f + (PI * 0.5f) * (static_cast<float>(i) / (pointsPerCorner - 1));
            outerPerimeter[outIdx] = sf::Vector2f((x + radius) + radius * std::cos(angle), (y + height - radius) + radius * std::sin(angle));
            innerPerimeter[inIdx++] = sf::Vector2f((innerX + innerRadius) + innerRadius * std::cos(angle), (innerY + innerHeight - innerRadius) + innerRadius * std::sin(angle));
            outIdx++;
        }
        for (int i = 0; i < pointsPerCorner; ++i) {
            float angle = PI + (PI * 0.5f) * (static_cast<float>(i) / (pointsPerCorner - 1));
            outerPerimeter[outIdx] = sf::Vector2f((x + radius) + radius * std::cos(angle), (y + radius) + radius * std::sin(angle));
            innerPerimeter[inIdx++] = sf::Vector2f((innerX + innerRadius) + innerRadius * std::cos(angle), (innerY + innerRadius) + innerRadius * std::sin(angle));
            outIdx++;
        }

        auto getGradColor = [&](float vx) -> sf::Color {
            float factor = (width > 0.0001f) ? ((vx - x) / width) : 0.0f;
            return lerpColor(colorLeft, colorRight, factor);
        };

        va.clear();
        va.setPrimitiveType(sf::Triangles);

        for (int j = 0; j < totalPoints; ++j) {
            int next = (j + 1) % totalPoints;
            sf::Color cOut0 = getGradColor(outerPerimeter[j].x);
            sf::Color cOut1 = getGradColor(outerPerimeter[next].x);
            sf::Color cIn0 = getGradColor(innerPerimeter[j].x);
            sf::Color cIn1 = getGradColor(innerPerimeter[next].x);

            va.append(sf::Vertex(outerPerimeter[j], cOut0));
            va.append(sf::Vertex(outerPerimeter[next], cOut1));
            va.append(sf::Vertex(innerPerimeter[j], cIn0));

            va.append(sf::Vertex(innerPerimeter[j], cIn0));
            va.append(sf::Vertex(outerPerimeter[next], cOut1));
            va.append(sf::Vertex(innerPerimeter[next], cIn1));
        }
    }
}

StartupScreen::StartupScreen()
    : m_windowSize(static_cast<float>(GameFonts::UI_WINDOW_WIDTH), static_cast<float>(GameFonts::UI_WINDOW_HEIGHT)), m_bgSprite(nullptr), m_hasBgTexture(false),
    m_cardX(0.0f), m_cardY(0.0f), m_cardWidth(650.0f), m_cardHeight(740.0f), m_cardRadius(28.0f),
    m_btnX(0.0f), m_btnY(0.0f), m_btnWidth(360.0f), m_btnHeight(74.0f), m_btnRadius(37.0f),
    m_fontLoaded(false), m_badgeText(nullptr), m_titleShadowText(nullptr), m_titleText(nullptr),
    m_subtitleText(nullptr), m_descText1(nullptr), m_descText2(nullptr), m_startButtonText(nullptr),
    m_footerText(nullptr), m_isHovered(false), m_isPressed(false), m_transitionTriggered(false),
    m_hoverProgress(0.0f), m_animTime(0.0f)
{
    m_solidBackground.setFillColor(sf::Color(10, 13, 28));
    m_divider.setFillColor(sf::Color(255, 235, 248, 45));

    loadFont("");
    loadBackground("startup_bg.jpg");
    updateLayout(m_windowSize.x, m_windowSize.y);
}

StartupScreen::~StartupScreen() {
    destroyTexts();
    delete m_bgSprite;
}

void StartupScreen::destroyTexts() {
    delete m_badgeText;       m_badgeText       = nullptr;
    delete m_titleShadowText; m_titleShadowText  = nullptr;
    delete m_titleText;       m_titleText        = nullptr;
    delete m_subtitleText;    m_subtitleText     = nullptr;
    delete m_descText1;       m_descText1        = nullptr;
    delete m_descText2;       m_descText2        = nullptr;
    delete m_startButtonText; m_startButtonText  = nullptr;
    delete m_footerText;      m_footerText       = nullptr;
}

bool StartupScreen::loadFont(const std::string& fontPath) {
    if (!fontPath.empty() && fileExists(fontPath) && m_font.loadFromFile(fontPath)) m_fontLoaded = true;
    if (!m_fontLoaded) {
        const char* fallbackPaths[] = {
            "assets/Fonts/SuperShiny-0v0rG.ttf", "SuperShiny-0v0rG.ttf", "assets/font.ttf",
            "arial.ttf", "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf"
        };
        for (const char* path : fallbackPaths) {
            if (fileExists(path) && m_font.loadFromFile(path)) { m_fontLoaded = true; break; }
        }
    }
    if (!m_fontLoaded) {
        cerr << "[StartupScreen] Warning: no font could be loaded. Text will not be displayed." << endl;
        return false;
    }

    destroyTexts();

    auto createText = [&](const std::string& str, unsigned int charSize, sf::Color color, bool bold = false) -> sf::Text* {
        sf::Text* t = new sf::Text(str, m_font, charSize);
        t->setFillColor(color);
        if (bold) t->setStyle(sf::Text::Bold);
        return t;
    };

    const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
    const sf::Font& body = (bodyFont != nullptr) ? *bodyFont : m_font;

    m_badgeText       = new sf::Text("SYSTEM ACCESS * NODE ONLINE", body, GameFonts::scaleFont(12));
    m_badgeText->setFillColor(sf::Color(170, 185, 220, 200));
    m_badgeText->setStyle(sf::Text::Bold);
    m_titleShadowText = createText("VAULT HEIST", GameFonts::scaleFont(76), sf::Color(140, 66, 157, 130), true);
    m_titleText       = createText("VAULT HEIST", GameFonts::scaleFont(76), sf::Color(250, 156, 223), true);

    m_subtitleText    = new sf::Text("CYBER INFILTRATION SYSTEM", body, GameFonts::scaleFont(15));
    m_subtitleText->setFillColor(sf::Color(160, 180, 225, 200));
    m_descText1       = new sf::Text("Infiltrate encrypted data vaults, bypass laser security,", body, GameFonts::scaleFont(17));
    m_descText1->setFillColor(sf::Color(185, 195, 225, 200));
    m_descText2       = new sf::Text("and recover classified cores before lockdown.", body, GameFonts::scaleFont(17));
    m_descText2->setFillColor(sf::Color(185, 195, 225, 200));

    m_startButtonText = new sf::Text("START GAME", body, GameFonts::scaleFont(22));
    m_startButtonText->setFillColor(sf::Color::White);
    m_startButtonText->setStyle(sf::Text::Bold);
    m_footerText      = new sf::Text("PRESS START TO ENTER THE MAIN MENU", body, GameFonts::scaleFont(11));
    m_footerText->setFillColor(sf::Color(120, 135, 170, 180));

    updateLayout(m_windowSize.x, m_windowSize.y);
    return true;
}

bool StartupScreen::loadBackground(const std::string& texturePath) {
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
                    m_windowSize.x / (float)texSize.x,
                    m_windowSize.y / (float)texSize.y
                );
            }
            return true;
        }
    }
    cerr << "[StartupScreen] Warning: background '" << texturePath << "' not found. Using solid colour." << endl;
    m_hasBgTexture = false;
    return false;
}

void StartupScreen::updateLayout(float windowWidth, float windowHeight) {
    m_windowSize = sf::Vector2f(windowWidth, windowHeight);
    m_solidBackground.setSize(m_windowSize);
    m_solidBackground.setPosition(0.0f, 0.0f);

    if (m_hasBgTexture && m_bgSprite) {
        sf::Vector2u texSize = m_bgTexture.getSize();
        if (texSize.x > 0 && texSize.y > 0) {
            m_bgSprite->setScale(
                windowWidth / (float)texSize.x,
                windowHeight / (float)texSize.y
            );
        }
    }

    // --- Task 1: card moved to LEFT side ---
    m_cardWidth  = numMin(650.0f, windowWidth * 0.9f);
    m_cardHeight = numMin(740.0f, windowHeight * 0.9f);
    m_cardRadius = 28.0f;
    m_cardX      = numMin(86.0f, windowWidth * 0.055f);
    m_cardY      = (windowHeight - m_cardHeight) * 0.5f;

    // --- Horizontal gradient tint overlay ---
    {
        float winW = windowWidth;
        float winH = windowHeight;
        float midX = m_cardX + m_cardWidth + 60.0f;
        sf::Color c0(10, 13, 28, 205);
        sf::Color c1(10, 13, 28, 110);
        sf::Color c2(10, 13, 28, 15);

        m_tintVA.clear();
        m_tintVA.setPrimitiveType(sf::Triangles);

        // Left quad (x=0 .. midX)
        m_tintVA.append(sf::Vertex(sf::Vector2f(0.0f, 0.0f ), c0));
        m_tintVA.append(sf::Vertex(sf::Vector2f(midX, 0.0f ), c1));
        m_tintVA.append(sf::Vertex(sf::Vector2f(0.0f, winH ), c0));
        m_tintVA.append(sf::Vertex(sf::Vector2f(midX, 0.0f ), c1));
        m_tintVA.append(sf::Vertex(sf::Vector2f(midX, winH ), c1));
        m_tintVA.append(sf::Vertex(sf::Vector2f(0.0f, winH ), c0));
        // Right quad (x=midX .. winW)
        m_tintVA.append(sf::Vertex(sf::Vector2f(midX, 0.0f ), c1));
        m_tintVA.append(sf::Vertex(sf::Vector2f(winW, 0.0f ), c2));
        m_tintVA.append(sf::Vertex(sf::Vector2f(midX, winH ), c1));
        m_tintVA.append(sf::Vertex(sf::Vector2f(winW, 0.0f ), c2));
        m_tintVA.append(sf::Vertex(sf::Vector2f(winW, winH ), c2));
        m_tintVA.append(sf::Vertex(sf::Vector2f(midX, winH ), c1));
    }

    m_divider.setSize(sf::Vector2f(m_cardWidth * 0.72f, 1.5f));
    m_divider.setOrigin(m_divider.getSize().x * 0.5f, 0.0f);
    m_divider.setPosition(m_cardX + m_cardWidth * 0.5f, m_cardY + 275.0f);

    float glowExpand = 5.0f;
    UIProcedural::buildRoundedRectangleOutline(m_cardGlowVA, m_cardX - glowExpand, m_cardY - glowExpand, m_cardWidth + glowExpand * 2.0f, m_cardHeight + glowExpand * 2.0f, m_cardRadius + glowExpand, 5.0f, sf::Color(250, 156, 223, 35), sf::Color(140, 66, 157, 30), 12);
    UIProcedural::buildRoundedRectangle(m_cardBodyVA, m_cardX, m_cardY, m_cardWidth, m_cardHeight, m_cardRadius, sf::Color(30, 35, 60, 150), sf::Color(30, 35, 60, 150), 12);
    UIProcedural::buildRoundedRectangle(m_cardSheenVA, m_cardX + 2.0f, m_cardY + 2.0f, m_cardWidth - 4.0f, m_cardHeight * 0.35f, m_cardRadius - 2.0f, sf::Color(255, 255, 255, 20), sf::Color(255, 255, 255, 8), 12);
    UIProcedural::buildRoundedRectangleOutline(m_cardOutlineVA, m_cardX, m_cardY, m_cardWidth, m_cardHeight, m_cardRadius, 2.0f, sf::Color(255, 230, 245, 180), sf::Color(250, 156, 223, 170), 12);

    m_btnWidth  = numMin(360.0f, m_cardWidth * 0.75f);
    m_btnHeight = 74.0f;
    m_btnRadius = m_btnHeight * 0.5f;
    m_btnX      = m_cardX + (m_cardWidth - m_btnWidth) * 0.5f;
    m_btnY      = m_cardY + m_cardHeight - 196.0f;

    updateButtonVisuals();

    if (m_fontLoaded && m_titleText) {
        auto centerTextX = [](sf::Text* txt, float centerX, float topY) {
            if (!txt) return;
            sf::FloatRect bounds = txt->getLocalBounds();
            txt->setOrigin(bounds.left + bounds.width * 0.5f, bounds.top);
            txt->setPosition(centerX, topY);
        };

        float cardCenterX = m_cardX + m_cardWidth * 0.5f;
        centerTextX(m_badgeText,       cardCenterX, m_cardY +  62.0f);
        centerTextX(m_titleShadowText, cardCenterX, m_cardY + 132.0f);
        centerTextX(m_titleText,       cardCenterX, m_cardY + 128.0f);
        centerTextX(m_subtitleText,    cardCenterX, m_cardY + 228.0f);
        centerTextX(m_descText1,       cardCenterX, m_cardY + 312.0f);
        centerTextX(m_descText2,       cardCenterX, m_cardY + 348.0f);

        if (m_startButtonText) {
            sf::FloatRect btnBounds = m_startButtonText->getLocalBounds();
            m_startButtonText->setOrigin(
                btnBounds.left + btnBounds.width  * 0.5f,
                btnBounds.top  + btnBounds.height * 0.5f
            );
            m_startButtonText->setPosition(
                m_btnX + m_btnWidth  * 0.5f,
                m_btnY + m_btnHeight * 0.5f
            );
        }

        centerTextX(m_footerText, cardCenterX, m_cardY + m_cardHeight - 58.0f);
    }
}

void StartupScreen::updateButtonVisuals() {
    const sf::Color normalLeft(140, 66, 157);
    const sf::Color normalRight(211, 100, 197);
    const sf::Color hoverLeft(170, 85, 192);
    const sf::Color hoverRight(235, 125, 222);

    sf::Color currentLeft  = UIProcedural::lerpColor(normalLeft,  hoverLeft,  m_hoverProgress);
    sf::Color currentRight = UIProcedural::lerpColor(normalRight, hoverRight, m_hoverProgress);

    float scaleOffset = m_isPressed ? 1.5f : 0.0f;
    float curX = m_btnX + scaleOffset;
    float curY = m_btnY + scaleOffset;
    float curW = m_btnWidth  - scaleOffset * 2.0f;
    float curH = m_btnHeight - scaleOffset * 2.0f;
    float curR = curH * 0.5f;

    UIProcedural::buildRoundedRectangle(m_btnBodyVA, curX, curY, curW, curH, curR, currentLeft, currentRight, 14);

    sf::Color outlineNormal(255, 235, 248, 80);
    sf::Color outlineHover(255, 240, 250, 240);
    sf::Color currentOutline = UIProcedural::lerpColor(outlineNormal, outlineHover, m_hoverProgress);

    float outlineThickness = 2.0f + 1.0f * m_hoverProgress;
    UIProcedural::buildRoundedRectangleOutline(m_btnOutlineVA, curX, curY, curW, curH, curR, outlineThickness, currentOutline, currentOutline, 14);

    if (m_hoverProgress > 0.01f) {
        float glowPad = 6.0f * m_hoverProgress;
        sf::Uint8 glowAlpha = static_cast<sf::Uint8>(85.0f * m_hoverProgress);
        sf::Color glowCol(220, 110, 205, glowAlpha);
        UIProcedural::buildRoundedRectangleOutline(m_btnGlowVA, curX - glowPad, curY - glowPad, curW + glowPad * 2.0f, curH + glowPad * 2.0f, curR + glowPad, glowPad, glowCol, glowCol, 14);
    }
    else {
        m_btnGlowVA.clear();
    }
}

void StartupScreen::update(float dt) {
    m_animTime += dt;

    float targetProgress = m_isHovered ? 1.0f : 0.0f;
    float speed = 10.0f;
    float prevProgress = m_hoverProgress;
    m_hoverProgress += (targetProgress - m_hoverProgress) * numMin(dt * speed, 1.0f);

    if (numAbs(targetProgress - m_hoverProgress) < 0.002f) {
        m_hoverProgress = targetProgress;
    }

    if (m_hoverProgress != prevProgress) {
        updateButtonVisuals();
    }

    float pulse = (std::sin(m_animTime * 2.2f) + 1.0f) * 0.5f;
    sf::Uint8 cardOutlineAlpha = static_cast<sf::Uint8>(160 + 55 * pulse);

    UIProcedural::buildRoundedRectangleOutline(m_cardOutlineVA, m_cardX, m_cardY, m_cardWidth, m_cardHeight, m_cardRadius, 2.0f, sf::Color(255, 230, 245, cardOutlineAlpha), sf::Color(250, 156, 223, cardOutlineAlpha), 12);
}

void StartupScreen::setMousePosition(const sf::Vector2f& mousePos) {
    m_isHovered = UIProcedural::isPointInPill(mousePos.x, mousePos.y, m_btnX, m_btnY, m_btnWidth, m_btnHeight, m_btnRadius);
}

void StartupScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    if (event.type == sf::Event::MouseMoved) {
        setMousePosition(window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y)));
    }
    else if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mousePos = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            setMousePosition(mousePos);
            if (m_isHovered) {
                m_isPressed = true;
                updateButtonVisuals();
            }
        }
    }
    else if (event.type == sf::Event::MouseButtonReleased) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mousePos = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            setMousePosition(mousePos);
            if (m_isPressed && m_isHovered) {
                m_transitionTriggered = true;
                cout << "[StartupScreen] START GAME clicked! Requesting transition to CampaignMap..." << endl;
            }
            m_isPressed = false;
            updateButtonVisuals();
        }
    }
    else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Return || event.key.code == sf::Keyboard::Space) {
            m_transitionTriggered = true;
            cout << "[StartupScreen] Start triggered via keyboard! Requesting transition..." << endl;
        }
        else if (event.key.code == sf::Keyboard::Escape) {
            m_quitRequested = true;
            cout << "[StartupScreen] Escape pressed. Quit requested." << endl;
        }
    }
}

int StartupScreen::getNextScreen() const {
    if (m_transitionTriggered) return ScreenID::MAIN_MENU;
    return ScreenID::NONE;
}

void StartupScreen::resetNextScreen() {
    m_transitionTriggered = false;
}

void StartupScreen::onEnter() {
    m_isHovered = false;
    m_isPressed = false;
    m_transitionTriggered = false;
    m_hoverProgress = 0.0f;
    updateButtonVisuals();
}

void StartupScreen::draw(sf::RenderWindow& window) {
    sf::Vector2u curSize = window.getSize();
    if (numAbs(static_cast<float>(curSize.x) - m_windowSize.x) > 1.0f ||
        numAbs(static_cast<float>(curSize.y) - m_windowSize.y) > 1.0f) {
        updateLayout(static_cast<float>(curSize.x), static_cast<float>(curSize.y));
    }

    window.draw(m_solidBackground);
    if (m_hasBgTexture && m_bgSprite) {
        window.draw(*m_bgSprite);
        window.draw(m_tintVA);   // gradient tint instead of flat rect
    }

    window.draw(m_cardGlowVA);
    window.draw(m_cardBodyVA);
    window.draw(m_cardSheenVA);
    window.draw(m_cardOutlineVA);

    window.draw(m_divider);

    if (m_fontLoaded) {
        if (m_badgeText)       window.draw(*m_badgeText);
        if (m_titleShadowText) window.draw(*m_titleShadowText);
        if (m_titleText)       window.draw(*m_titleText);
        if (m_subtitleText)    window.draw(*m_subtitleText);
        if (m_descText1)       window.draw(*m_descText1);
        if (m_descText2)       window.draw(*m_descText2);
    }

    if (m_hoverProgress > 0.01f && m_btnGlowVA.getVertexCount() > 0) {
        window.draw(m_btnGlowVA);
    }
    window.draw(m_btnBodyVA);
    window.draw(m_btnOutlineVA);

    if (m_fontLoaded) {
        if (m_startButtonText) window.draw(*m_startButtonText);
        if (m_footerText)      window.draw(*m_footerText);
    }
}
