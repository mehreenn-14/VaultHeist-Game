#include "screens/StartupScreen.h"
#include "engine/Renderer.h"
#include "engine/GameFonts.h"
#include <iostream>
#include <fstream>
#include <cmath>

using namespace std;

namespace {
    const float PI_F = 3.14159265358979323846f;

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
    inline float smoothstep(float edge0, float edge1, float x) {
        float t = numClampF((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    }
    inline float easeOutCubic(float t) {
        t = numClampF(t, 0.0f, 1.0f);
        float inv = 1.0f - t;
        return 1.0f - inv * inv * inv;
    }
    inline bool fileExists(const std::string& path) {
        std::ifstream f(path.c_str());
        return f.good();
    }

    inline sf::Color scaleAlpha(sf::Color c, float mul) {
        c.a = static_cast<sf::Uint8>(numClampF(static_cast<float>(c.a) * mul, 0.0f, 255.0f));
        return c;
    }

    inline float hash01(unsigned int n) {
        n = (n << 13u) ^ n;
        unsigned int m = (n * (n * n * 15731u + 789221u) + 1376312589u) & 0x7fffffffu;
        return static_cast<float>(m) / 2147483647.0f;
    }

    inline float hash2D(int x, int y, unsigned int seed) {
        unsigned int h = static_cast<unsigned int>(x) * 374761393u
                       + static_cast<unsigned int>(y) * 668265263u
                       + seed * 1442695041u;
        h = (h ^ (h >> 13u)) * 1274126177u;
        h = h ^ (h >> 16u);
        return static_cast<float>(h & 0x00ffffffu) / 16777215.0f;
    }

    // Periodic 2D value noise so fog tiles seamlessly horizontally
    inline float periodicNoise(float u, float v, int freqX, int freqY, unsigned int seed) {
        float px = u * static_cast<float>(freqX);
        float py = v * static_cast<float>(freqY);
        int x0 = static_cast<int>(std::floor(px));
        int y0 = static_cast<int>(std::floor(py));
        float fx = px - static_cast<float>(x0);
        float fy = py - static_cast<float>(y0);
        fx = fx * fx * (3.0f - 2.0f * fx);
        fy = fy * fy * (3.0f - 2.0f * fy);

        int ix0 = ((x0 % freqX) + freqX) % freqX;
        int ix1 = (ix0 + 1) % freqX;
        int iy0 = ((y0 % freqY) + freqY) % freqY;
        int iy1 = (iy0 + 1) % freqY;

        float n00 = hash2D(ix0, iy0, seed);
        float n10 = hash2D(ix1, iy0, seed);
        float n01 = hash2D(ix0, iy1, seed);
        float n11 = hash2D(ix1, iy1, seed);

        float nx0 = n00 + (n10 - n00) * fx;
        float nx1 = n01 + (n11 - n01) * fx;
        return nx0 + (nx1 - nx0) * fy;
    }

    inline void appendQuad(sf::VertexArray& va, float x, float y, float w, float h, sf::Color colL, sf::Color colR) {
        va.append(sf::Vertex(sf::Vector2f(x,     y),     colL));
        va.append(sf::Vertex(sf::Vector2f(x + w, y),     colR));
        va.append(sf::Vertex(sf::Vector2f(x + w, y + h), colR));
        va.append(sf::Vertex(sf::Vector2f(x,     y),     colL));
        va.append(sf::Vertex(sf::Vector2f(x + w, y + h), colR));
        va.append(sf::Vertex(sf::Vector2f(x,     y + h), colL));
    }

    inline void drawTextShifted(sf::RenderWindow& window, sf::Text* text, float dy, float alphaMul) {
        if (!text || alphaMul <= 0.005f) return;
        sf::Color fill = text->getFillColor();
        sf::Color out  = text->getOutlineColor();
        sf::Vector2f pos = text->getPosition();

        text->setFillColor(scaleAlpha(fill, alphaMul));
        text->setOutlineColor(scaleAlpha(out, alphaMul));
        text->setPosition(pos.x, pos.y + dy);
        window.draw(*text);

        text->setFillColor(fill);
        text->setOutlineColor(out);
        text->setPosition(pos);
    }

    // Realistic non-linear game loading progression (~2.65s total)
    inline float evaluateLoadCurve(float elapsed) {
        struct Keyframe { float t; float p; };
        static const Keyframe keys[] = {
            { 0.00f, 0.00f },
            { 0.48f, 0.24f },
            { 0.68f, 0.28f },
            { 1.32f, 0.63f },
            { 1.56f, 0.69f },
            { 2.22f, 0.93f },
            { 2.65f, 1.00f }
        };
        const int count = static_cast<int>(sizeof(keys) / sizeof(keys[0]));
        if (elapsed <= 0.0f) return 0.0f;
        if (elapsed >= keys[count - 1].t) return 1.0f;
        for (int i = 0; i < count - 1; ++i) {
            if (elapsed <= keys[i + 1].t) {
                float u = (elapsed - keys[i].t) / (keys[i + 1].t - keys[i].t);
                u = u * u * (3.0f - 2.0f * u);
                return keys[i].p + (keys[i + 1].p - keys[i].p) * u;
            }
        }
        return 1.0f;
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
        va.clear();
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
        va.clear();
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
    : m_windowSize(static_cast<float>(GameFonts::UI_WINDOW_WIDTH), static_cast<float>(GameFonts::UI_WINDOW_HEIGHT))
    , m_bgSprite(nullptr)
    , m_hasBgTexture(false)
    , m_bgBaseScale(1.0f)
    , m_bgBasePos(0.0f, 0.0f)
    , m_heroCenterX(380.0f)
    , m_titleY(350.0f)
    , m_btnX(0.0f), m_btnY(0.0f), m_btnWidth(340.0f), m_btnHeight(66.0f), m_btnRadius(33.0f)
    , m_fontLoaded(false)
    , m_titleTopShadow(nullptr)
    , m_titleTopText(nullptr)
    , m_titleBotShadow(nullptr)
    , m_titleBotText(nullptr)
    , m_startButtonText(nullptr)
    , m_loadElapsed(0.0f)
    , m_loadProgress(0.0f)
    , m_loadingComplete(false)
    , m_readyReveal(0.0f)
    , m_mouseNorm(0.0f, 0.0f)
    , m_parallaxOffset(0.0f, 0.0f)
    , m_isHovered(false)
    , m_isPressed(false)
    , m_transitionTriggered(false)
    , m_hoverProgress(0.0f)
    , m_animTime(0.0f)
{
    m_solidBackground.setFillColor(sf::Color(7, 10, 22));
    m_dotShape.setPointCount(20);

    initBackdrop();
    initAtmosphere();
    loadFont("");
    loadBackground("startup_bg.jpg");
    updateLayout(m_windowSize.x, m_windowSize.y);
}

StartupScreen::~StartupScreen() {
    destroyTexts();
    delete m_bgSprite;
}

void StartupScreen::destroyTexts() {
    delete m_titleTopShadow;  m_titleTopShadow  = nullptr;
    delete m_titleTopText;    m_titleTopText    = nullptr;
    delete m_titleBotShadow;  m_titleBotShadow  = nullptr;
    delete m_titleBotText;    m_titleBotText    = nullptr;
    delete m_startButtonText; m_startButtonText = nullptr;
}

void StartupScreen::buildFogTexture(sf::Texture& outTex, unsigned int width, unsigned int height, unsigned int seedOffset) {
    sf::Image img;
    img.create(width, height, sf::Color(255, 255, 255, 0));

    for (unsigned int y = 0; y < height; ++y) {
        float v = static_cast<float>(y) / static_cast<float>(height - 1u);
        // Smooth vertical bell fading strictly to 0 at BOTH top and bottom rows
        // so setRepeated(true) + linear filtering never leaks a horizontal seam.
        float topFade = smoothstep(0.05f, 0.52f, v);
        float botFade = 1.0f - smoothstep(0.86f, 0.98f, v);
        float vertEnv = (y == 0u || y == height - 1u) ? 0.0f : (topFade * botFade);

        for (unsigned int x = 0; x < width; ++x) {
            float u = static_cast<float>(x) / static_cast<float>(width);

            // 4-octave periodic fBm for natural billowing subterranean mist
            float n = 0.0f;
            n += 0.50f * periodicNoise(u, v,  3, 2, seedOffset + 11u);
            n += 0.27f * periodicNoise(u, v,  6, 4, seedOffset + 29u);
            n += 0.15f * periodicNoise(u, v, 12, 8, seedOffset + 53u);
            n += 0.08f * periodicNoise(u, v, 24, 16, seedOffset + 97u);

            // Billowy cloud wisps with clear cavern gaps between tendrils
            float density = smoothstep(0.24f, 0.72f, n) * vertEnv;
            sf::Uint8 a = static_cast<sf::Uint8>(numClampF(density * 255.0f, 0.0f, 255.0f));
            img.setPixel(x, y, sf::Color(255, 255, 255, a));
        }
    }

    outTex.loadFromImage(img);
    outTex.setSmooth(true);
    outTex.setRepeated(true);
}

void StartupScreen::initBackdrop() {
    VaultBackdrop::buildVignetteTexture(m_vignetteTexture);
    VaultBackdrop::buildRadialGlowTexture(m_glowTexture, sf::Color::White, 255u);
    buildFogTexture(m_fogTexFar,  256u, 128u, 101u);
    buildFogTexture(m_fogTexNear, 256u, 128u, 409u);

    m_vignetteTexture.setSmooth(true);
    m_glowTexture.setSmooth(true);

    m_vignetteSprite.setTexture(m_vignetteTexture);
    m_vignetteSprite.setColor(sf::Color(255, 255, 255, 195));

    m_glowSprite.setTexture(m_glowTexture);
    m_glowSprite.setOrigin(128.0f, 128.0f);
}

void StartupScreen::initAtmosphere() {
    // Delicate, filmic dust motes catching the cavern moonlight
    for (int i = 0; i < MAX_MOTES; ++i) {
        unsigned int seed = static_cast<unsigned int>(i + 1) * 31u;
        DustMote& m = m_motes[i];
        float rx = hash01(seed + 1u);
        // Concentrate gently through the cavern air and moonlight shaft
        m.x = (i % 4 == 0) ? (0.04f + rx * 0.40f) * m_windowSize.x
                           : (0.42f + rx * 0.54f) * m_windowSize.x;
        m.y         = hash01(seed + 2u) * m_windowSize.y;
        m.depth     = 0.35f + hash01(seed + 3u) * 0.65f;
        m.speedY    = (6.5f + hash01(seed + 4u) * 14.0f) * m.depth;
        m.driftAmp  = 6.0f + hash01(seed + 5u) * 18.0f;
        m.driftFreq = 0.35f + hash01(seed + 6u) * 0.85f;
        m.phase     = hash01(seed + 7u) * PI_F * 2.0f;
        m.radius    = (0.9f + hash01(seed + 8u) * 1.45f) * (0.7f + 0.35f * m.depth);

        float tPick = hash01(seed + 9u);
        if      (tPick < 0.52f) m.tint = 0; // pale moonlight cyan
        else if (tPick < 0.80f) m.tint = 1; // soft orchid
        else                    m.tint = 2; // subtle lantern gold
    }

    // Subtle horizontal water ripples over the subterranean reflecting pool
    for (int i = 0; i < MAX_RIPPLES; ++i) {
        unsigned int seed = static_cast<unsigned int>(i + 7) * 53u;
        WaterRipple& r = m_ripples[i];
        r.nx     = 0.50f + hash01(seed + 1u) * 0.36f;
        r.ny     = 0.765f + hash01(seed + 2u) * 0.195f;
        r.width  = 34.0f + hash01(seed + 3u) * 68.0f;
        r.speed  = 0.55f + hash01(seed + 4u) * 0.90f;
        r.phase  = hash01(seed + 5u) * PI_F * 2.0f;
        r.isPink = (i % 2 == 0);
    }
}

bool StartupScreen::loadFont(const std::string& fontPath) {
    if (!fontPath.empty() && fileExists(fontPath) && m_font.loadFromFile(fontPath)) m_fontLoaded = true;
    if (!m_fontLoaded) {
        const char* fallbackPaths[] = {
            "assets/Fonts/SuperShiny-0v0rG.ttf", "SuperShiny-0v0rG.ttf",
            "../assets/Fonts/SuperShiny-0v0rG.ttf", "../../assets/Fonts/SuperShiny-0v0rG.ttf",
            "assets/font.ttf", "arial.ttf", "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf"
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

    const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
    const sf::Font& body = (bodyFont != nullptr) ? *bodyFont : m_font;

    // Signature stacked VAULT (orchid-pink) / HEIST (lantern-gold) title
    m_titleTopShadow = new sf::Text("VAULT", m_font, GameFonts::scaleFont(80));
    m_titleTopShadow->setStyle(sf::Text::Bold);
    m_titleTopShadow->setLetterSpacing(1.12f);
    m_titleTopShadow->setFillColor(sf::Color(86, 20, 110, 180));

    m_titleTopText = new sf::Text("VAULT", m_font, GameFonts::scaleFont(80));
    m_titleTopText->setStyle(sf::Text::Bold);
    m_titleTopText->setLetterSpacing(1.12f);
    m_titleTopText->setFillColor(sf::Color(255, 168, 232));
    m_titleTopText->setOutlineThickness(2.2f);
    m_titleTopText->setOutlineColor(sf::Color(74, 20, 90, 235));

    m_titleBotShadow = new sf::Text("HEIST", m_font, GameFonts::scaleFont(80));
    m_titleBotShadow->setStyle(sf::Text::Bold);
    m_titleBotShadow->setLetterSpacing(1.18f);
    m_titleBotShadow->setFillColor(sf::Color(102, 56, 14, 185));

    m_titleBotText = new sf::Text("HEIST", m_font, GameFonts::scaleFont(80));
    m_titleBotText->setStyle(sf::Text::Bold);
    m_titleBotText->setLetterSpacing(1.18f);
    m_titleBotText->setFillColor(sf::Color(250, 212, 110));
    m_titleBotText->setOutlineThickness(2.2f);
    m_titleBotText->setOutlineColor(sf::Color(64, 34, 16, 235));

    // Hero START GAME pill label (Gartux Grid Trial for button text)
    const sf::Font* gartuxFont = GameFonts::gartuxGridFont();
    const sf::Font& btnFont = (gartuxFont != nullptr) ? *gartuxFont : body;
    m_startButtonText = new sf::Text("START GAME", btnFont, GameFonts::scaleFont(20));
    m_startButtonText->setStyle(sf::Text::Bold);
    m_startButtonText->setLetterSpacing(1.12f);
    m_startButtonText->setFillColor(sf::Color(255, 250, 255));

    updateLayout(m_windowSize.x, m_windowSize.y);
    return true;
}

bool StartupScreen::loadBackground(const std::string& texturePath) {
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
            updateLayout(m_windowSize.x, m_windowSize.y);
            return true;
        }
    }
    cerr << "[StartupScreen] Warning: background '" << texturePath << "' not found. Using solid colour." << endl;
    m_hasBgTexture = false;
    return false;
}

void StartupScreen::buildAtmosphericOverlays() {
    float winW = m_windowSize.x;
    float winH = m_windowSize.y;

    // Soft natural left-side darkening scrim so the title & button float cleanly in cavern shadow
    {
        float midX = winW * 0.48f;
        sf::Color c0(6, 9, 22, 195);
        sf::Color c1(8, 12, 26, 62);
        sf::Color c2(8, 12, 26, 0);

        m_tintVA.clear();
        m_tintVA.setPrimitiveType(sf::Triangles);
        m_tintVA.append(sf::Vertex(sf::Vector2f(0.0f, 0.0f), c0));
        m_tintVA.append(sf::Vertex(sf::Vector2f(midX, 0.0f), c1));
        m_tintVA.append(sf::Vertex(sf::Vector2f(0.0f, winH), c0));
        m_tintVA.append(sf::Vertex(sf::Vector2f(midX, 0.0f), c1));
        m_tintVA.append(sf::Vertex(sf::Vector2f(midX, winH), c1));
        m_tintVA.append(sf::Vertex(sf::Vector2f(0.0f, winH), c0));

        m_tintVA.append(sf::Vertex(sf::Vector2f(midX, 0.0f), c1));
        m_tintVA.append(sf::Vertex(sf::Vector2f(winW, 0.0f), c2));
        m_tintVA.append(sf::Vertex(sf::Vector2f(midX, winH), c1));
        m_tintVA.append(sf::Vertex(sf::Vector2f(winW, 0.0f), c2));
        m_tintVA.append(sf::Vertex(sf::Vector2f(winW, winH), c2));
        m_tintVA.append(sf::Vertex(sf::Vector2f(midX, winH), c1));
    }

    // Subtle filmic moonlight shafts falling onto the cavern tree & subterranean pool
    m_godRaysVA.clear();
    m_godRaysVA.setPrimitiveType(sf::Triangles);

    auto appendBeam = [&](float topX, float topW, float botX, float botW, float botY,
                          sf::Color colTop, sf::Color colBot) {
        sf::Vector2f tl(topX, 0.0f);
        sf::Vector2f tr(topX + topW, 0.0f);
        sf::Vector2f br(botX + botW, botY);
        sf::Vector2f bl(botX, botY);
        m_godRaysVA.append(sf::Vertex(tl, colTop));
        m_godRaysVA.append(sf::Vertex(tr, colTop));
        m_godRaysVA.append(sf::Vertex(br, colBot));
        m_godRaysVA.append(sf::Vertex(tl, colTop));
        m_godRaysVA.append(sf::Vertex(br, colBot));
        m_godRaysVA.append(sf::Vertex(bl, colBot));
    };

    appendBeam(winW * 0.68f, winW * 0.065f, winW * 0.51f, winW * 0.15f, winH * 0.90f,
               sf::Color(145, 190, 255, 22), sf::Color(180, 130, 245, 0));
    appendBeam(winW * 0.76f, winW * 0.050f, winW * 0.62f, winW * 0.14f, winH * 0.85f,
               sf::Color(210, 160, 245, 18), sf::Color(240, 150, 220, 0));

    // Single razor-thin fading gold hairline under VAULT / HEIST (classy, understated)
    m_titleLineVA.clear();
    m_titleLineVA.setPrimitiveType(sf::Triangles);
    float lineY = m_btnY - 32.0f;
    float halfW = numMin(195.0f, m_btnWidth * 0.54f);
    sf::Color goldMid(245, 206, 108, 175);
    sf::Color goldFade(245, 206, 108, 0);
    appendQuad(m_titleLineVA, m_heroCenterX - halfW, lineY, halfW, 1.5f, goldFade, goldMid);
    appendQuad(m_titleLineVA, m_heroCenterX,         lineY, halfW, 1.5f, goldMid,  goldFade);

    // Full-screen rounded golden boundary line framing the startup screen
    float pad = numClampF(numMin(winW, winH) * 0.024f, 16.0f, 26.0f);
    float frameW = winW - pad * 2.0f;
    float frameH = winH - pad * 2.0f;
    float frameR = numClampF(numMin(winW, winH) * 0.028f, 16.0f, 28.0f);

    UIProcedural::buildRoundedRectangleOutline(
        m_frameGlowVA, pad - 4.0f, pad - 4.0f, frameW + 8.0f, frameH + 8.0f,
        frameR + 4.0f, 5.5f,
        sf::Color(245, 200, 90, 48), sf::Color(255, 222, 128, 48), 16);

    UIProcedural::buildRoundedRectangleOutline(
        m_frameBorderVA, pad, pad, frameW, frameH,
        frameR, 2.4f,
        sf::Color(242, 198, 92, 225), sf::Color(255, 224, 134, 235), 16);
}

void StartupScreen::updateLayout(float windowWidth, float windowHeight) {
    m_windowSize = sf::Vector2f(windowWidth, windowHeight);
    m_solidBackground.setSize(m_windowSize);
    m_solidBackground.setPosition(0.0f, 0.0f);

    // Keep the wallpaper completely still (exact 1.0x cover-fit, zero drift/parallax)
    if (m_hasBgTexture && m_bgSprite) {
        sf::Vector2u texSize = m_bgTexture.getSize();
        if (texSize.x > 0u && texSize.y > 0u) {
            m_bgBaseScale = numMax(windowWidth / static_cast<float>(texSize.x),
                                   windowHeight / static_cast<float>(texSize.y));
            m_bgBasePos = sf::Vector2f(
                (windowWidth  - static_cast<float>(texSize.x) * m_bgBaseScale) * 0.5f,
                (windowHeight - static_cast<float>(texSize.y) * m_bgBaseScale) * 0.5f
            );
            m_bgSprite->setScale(m_bgBaseScale, m_bgBaseScale);
            m_bgSprite->setPosition(m_bgBasePos);
        }
    }

    sf::Vector2u vigSz = m_vignetteTexture.getSize();
    if (vigSz.x > 0u && vigSz.y > 0u) {
        m_vignetteSprite.setScale(windowWidth / static_cast<float>(vigSz.x),
                                  windowHeight / static_cast<float>(vigSz.y));
        m_vignetteSprite.setPosition(0.0f, 0.0f);
    }

    // Commanding left-side focal axis — oversized VAULT/HEIST + START GAME pill
    m_heroCenterX = numClampF(windowWidth * 0.252f, 250.0f, 440.0f);
    m_titleY      = windowHeight * 0.355f;

    m_btnWidth  = numClampF(windowWidth  * 0.235f, 300.0f, 388.0f);
    m_btnHeight = numClampF(windowHeight * 0.076f, 58.0f,  72.0f);
    m_btnRadius = m_btnHeight * 0.5f;
    m_btnX      = m_heroCenterX - m_btnWidth * 0.5f;
    m_btnY      = windowHeight * 0.625f;

    buildAtmosphericOverlays();

    // Idle breathing halo around START GAME pill
    float idlePad = 8.0f;
    UIProcedural::buildRoundedRectangleOutline(
        m_btnIdlePulseVA, m_btnX - idlePad, m_btnY - idlePad,
        m_btnWidth + idlePad * 2.0f, m_btnHeight + idlePad * 2.0f,
        m_btnRadius + idlePad, 7.0f,
        sf::Color(250, 156, 223, 46), sf::Color(245, 200, 90, 46), 14);

    // Bigger, sleeker pill-rounded loading bar track with luminous border
    float barW = numClampF(m_btnWidth * 1.18f, 340.0f, 460.0f);
    float barH = 13.0f;
    float barX = m_heroCenterX - barW * 0.5f;
    float barY = m_btnY + m_btnHeight * 0.50f;
    UIProcedural::buildRoundedRectangle(
        m_loadTrackVA, barX, barY, barW, barH, barH * 0.5f,
        sf::Color(20, 25, 50, 225), sf::Color(16, 20, 42, 225), 10);
    UIProcedural::buildRoundedRectangleOutline(
        m_loadTrackOutlineVA, barX - 1.5f, barY - 1.5f, barW + 3.0f, barH + 3.0f,
        (barH + 3.0f) * 0.5f, 1.5f,
        sf::Color(245, 204, 100, 165), sf::Color(250, 156, 223, 165), 10);

    updateButtonVisuals();

    if (m_fontLoaded && m_titleTopText && m_titleBotText) {
        // Large, monumental VAULT / HEIST title sized to fill the left hero space
        unsigned int titleSz = static_cast<unsigned int>(numClampF(windowHeight * 0.182f, 96.0f, 174.0f));
        unsigned int btnSz   = static_cast<unsigned int>(numClampF(m_btnHeight  * 0.38f,  18.0f, 26.0f));

        float lineGap = static_cast<float>(titleSz) * 0.84f;
        float topY = m_titleY - lineGap * 0.50f;
        float botY = m_titleY + lineGap * 0.50f;

        auto centerText = [](sf::Text* t, unsigned int sz, float cx, float cy) {
            if (!t) return;
            t->setCharacterSize(sz);
            sf::FloatRect b = t->getLocalBounds();
            t->setOrigin(b.left + b.width * 0.5f, b.top + b.height * 0.5f);
            t->setPosition(cx, cy);
        };

        centerText(m_titleTopText,   titleSz, m_heroCenterX,        topY);
        centerText(m_titleTopShadow, titleSz, m_heroCenterX + 6.0f, topY + 8.0f);
        centerText(m_titleBotText,   titleSz, m_heroCenterX,        botY);
        centerText(m_titleBotShadow, titleSz, m_heroCenterX + 6.0f, botY + 8.0f);

        centerText(m_startButtonText, btnSz, m_btnX + m_btnWidth * 0.5f, m_btnY + m_btnHeight * 0.5f);
    }
}

void StartupScreen::updateButtonVisuals() {
    // Glassmorphic orchid-magenta pill matching the rest of Vault Heist
    const sf::Color normalLeft (132, 56, 152, 224);
    const sf::Color normalRight(208, 92, 194, 228);
    const sf::Color hoverLeft  (166, 78, 190, 246);
    const sf::Color hoverRight (242, 128, 226, 248);

    sf::Color currentLeft  = UIProcedural::lerpColor(normalLeft,  hoverLeft,  m_hoverProgress);
    sf::Color currentRight = UIProcedural::lerpColor(normalRight, hoverRight, m_hoverProgress);

    float hoverLift  = -2.5f * m_hoverProgress;
    float pressInset = m_isPressed ? 2.0f : 0.0f;
    float curX = m_btnX + pressInset;
    float curY = m_btnY + hoverLift + pressInset;
    float curW = m_btnWidth  - pressInset * 2.0f;
    float curH = m_btnHeight - pressInset * 2.0f;
    float curR = curH * 0.5f;

    UIProcedural::buildRoundedRectangle(
        m_btnShadowVA, curX + 2.0f, curY + 7.0f - hoverLift * 0.6f, curW, curH, curR,
        sf::Color(4, 6, 16, 155), sf::Color(4, 6, 16, 155), 14);

    UIProcedural::buildRoundedRectangle(
        m_btnBodyVA, curX, curY, curW, curH, curR, currentLeft, currentRight, 14);

    float sheenPadX = numMin(curH * 0.24f, 16.0f);
    float sheenH = curH * 0.44f;
    sf::Color sheenL(255, 245, 255, static_cast<sf::Uint8>(44.0f + 22.0f * m_hoverProgress));
    sf::Color sheenR(255, 232, 248, static_cast<sf::Uint8>(26.0f + 16.0f * m_hoverProgress));
    UIProcedural::buildRoundedRectangle(
        m_btnSheenVA, curX + sheenPadX, curY + 2.5f,
        curW - sheenPadX * 2.0f, sheenH, sheenH * 0.5f, sheenL, sheenR, 12);

    sf::Color outlineNormal(255, 224, 248, 165);
    sf::Color outlineHover (250, 210, 102, 255);
    sf::Color currentOutline = UIProcedural::lerpColor(outlineNormal, outlineHover, m_hoverProgress);

    float outlineThickness = 2.0f + 1.1f * m_hoverProgress;
    UIProcedural::buildRoundedRectangleOutline(
        m_btnOutlineVA, curX, curY, curW, curH, curR, outlineThickness,
        currentOutline, UIProcedural::lerpColor(sf::Color(250, 156, 223, 185), outlineHover, m_hoverProgress), 14);

    if (m_hoverProgress > 0.01f) {
        float glowPad = 9.0f * m_hoverProgress;
        sf::Uint8 glowAlpha = static_cast<sf::Uint8>(115.0f * m_hoverProgress);
        sf::Color glowL(250, 208, 96, glowAlpha);
        sf::Color glowR(250, 156, 223, glowAlpha);
        UIProcedural::buildRoundedRectangleOutline(
            m_btnGlowVA, curX - glowPad, curY - glowPad,
            curW + glowPad * 2.0f, curH + glowPad * 2.0f,
            curR + glowPad, glowPad, glowL, glowR, 14);
    }
    else {
        m_btnGlowVA.clear();
    }

    if (m_startButtonText) {
        m_startButtonText->setPosition(curX + curW * 0.5f, curY + curH * 0.5f);
    }
}

void StartupScreen::drawFogLayers(sf::RenderWindow& window, float alphaMul) {
    if (alphaMul <= 0.01f) return;

    float winW = m_windowSize.x;
    float winH = m_windowSize.y;

    auto drawFogBand = [&](const sf::Texture& tex, float scaleX, float scaleY,
                           float yPos, float scrollSpeed, float parallaxMul,
                           sf::Color tint, sf::BlendMode blend) {
        sf::Vector2u tsz = tex.getSize();
        if (tsz.x == 0u || tsz.y == 0u) return;

        int scrollPx = static_cast<int>(std::fmod(m_animTime * scrollSpeed, static_cast<float>(tsz.x)));
        if (scrollPx < 0) scrollPx += static_cast<int>(tsz.x);

        int rectW = static_cast<int>((winW + 120.0f) / scaleX);
        m_fogSprite.setTexture(tex, false);
        m_fogSprite.setTextureRect(sf::IntRect(scrollPx, 0, rectW, static_cast<int>(tsz.y)));
        m_fogSprite.setScale(scaleX, scaleY);
        m_fogSprite.setPosition(-60.0f + m_parallaxOffset.x * parallaxMul,
                                yPos   + m_parallaxOffset.y * (parallaxMul * 0.45f));
        m_fogSprite.setColor(scaleAlpha(tint, alphaMul));
        window.draw(m_fogSprite, blend);
    };

    // Layer 1: Rich subterranean blue-silver mist rolling across the lower cavern & pool
    drawFogBand(m_fogTexFar,  4.0f, (winH * 0.56f) / 128.0f, winH * 0.49f,
                14.0f, 0.0f, sf::Color(115, 146, 212, 165), sf::BlendAlpha);

    // Layer 2: Luminous lavender-orchid vapor counter-drifting smoothly over the water & left mist
    drawFogBand(m_fogTexNear, 3.4f, (winH * 0.48f) / 128.0f, winH * 0.56f,
                -21.0f, 0.0f, sf::Color(186, 140, 240, 118), sf::BlendAdd);

    // Layer 3: Foreground pale moonlit mist rolling briskly across the bottom floor
    drawFogBand(m_fogTexFar,  2.9f, (winH * 0.40f) / 128.0f, winH * 0.66f,
                30.0f, 0.0f, sf::Color(168, 198, 248, 142), sf::BlendAlpha);
}

void StartupScreen::drawWaterRipples(sf::RenderWindow& window, float alphaMul) {
    if (alphaMul <= 0.01f) return;

    float winW = m_windowSize.x;
    float winH = m_windowSize.y;

    m_shimmerVA.clear();
    m_shimmerVA.setPrimitiveType(sf::Triangles);

    for (int i = 0; i < MAX_RIPPLES; ++i) {
        const WaterRipple& r = m_ripples[i];
        float wave = 0.5f + 0.5f * std::sin(m_animTime * r.speed + r.phase);
        float drift = std::sin(m_animTime * (r.speed * 0.55f) + r.phase * 1.4f) * 14.0f;

        float cx = winW * r.nx + drift + m_parallaxOffset.x * 0.95f;
        float cy = winH * r.ny + m_parallaxOffset.y * 0.85f;
        float halfW = r.width * (0.75f + 0.35f * wave) * 0.5f;
        float h = 1.6f;

        sf::Uint8 a = static_cast<sf::Uint8>((10.0f + 26.0f * wave) * alphaMul);
        sf::Color mid = r.isPink ? sf::Color(225, 150, 235, a) : sf::Color(125, 192, 250, a);
        sf::Color end(mid.r, mid.g, mid.b, 0);

        appendQuad(m_shimmerVA, cx - halfW, cy - h * 0.5f, halfW, h, end, mid);
        appendQuad(m_shimmerVA, cx,         cy - h * 0.5f, halfW, h, mid, end);
    }

    window.draw(m_shimmerVA, sf::BlendAdd);
}

void StartupScreen::drawDustMotes(sf::RenderWindow& window, float alphaMul) {
    if (alphaMul <= 0.01f) return;

    m_dotShape.setOutlineThickness(0.0f);
    for (int i = 0; i < MAX_MOTES; ++i) {
        const DustMote& m = m_motes[i];
        float sway = std::sin(m_animTime * m.driftFreq + m.phase) * m.driftAmp;
        float px = m.x + sway + m_parallaxOffset.x * (0.35f + 1.0f * m.depth);
        float py = m.y        + m_parallaxOffset.y * (0.35f + 1.0f * m.depth);

        float edgeFade = 1.0f;
        if (py < 80.0f) edgeFade = numClampF(py / 80.0f, 0.0f, 1.0f);
        else if (py > m_windowSize.y - 80.0f) edgeFade = numClampF((m_windowSize.y - py) / 80.0f, 0.0f, 1.0f);

        float twinkle = 0.35f + 0.65f * (0.5f + 0.5f * std::sin(m_animTime * (1.5f + m.driftFreq) + m.phase * 1.9f));
        float finalA = alphaMul * edgeFade * twinkle * (0.35f + 0.55f * m.depth);
        if (finalA <= 0.02f) continue;

        sf::Color col;
        if      (m.tint == 0) col = sf::Color(120, 208, 255, 185);
        else if (m.tint == 1) col = sf::Color(242, 162, 226, 170);
        else                  col = sf::Color(248, 212, 120, 175);

        m_glowSprite.setPosition(px, py);
        float haloS = (m.radius * 6.0f) / 256.0f;
        m_glowSprite.setScale(haloS, haloS);
        m_glowSprite.setColor(scaleAlpha(sf::Color(col.r, col.g, col.b, 95), finalA));
        window.draw(m_glowSprite, sf::BlendAdd);

        m_dotShape.setRadius(m.radius);
        m_dotShape.setOrigin(m.radius, m.radius);
        m_dotShape.setPosition(px, py);
        m_dotShape.setFillColor(scaleAlpha(col, finalA));
        window.draw(m_dotShape, sf::BlendAdd);
    }
}

void StartupScreen::drawSpinnerArc(sf::RenderWindow& window, float cx, float cy, float radius,
                                   float startAngle, float sweepAngle, float thickness, sf::Color col) {
    const int SEGS = 22;
    m_spinnerVA.clear();
    m_spinnerVA.setPrimitiveType(sf::TriangleStrip);

    for (int s = 0; s <= SEGS; ++s) {
        float frac  = static_cast<float>(s) / static_cast<float>(SEGS);
        float ang   = startAngle + sweepAngle * frac;
        float taper = std::sin(frac * PI_F);
        float halfW = thickness * 0.5f * (0.2f + 0.8f * taper);
        sf::Uint8 a = static_cast<sf::Uint8>(static_cast<float>(col.a) * (0.12f + 0.88f * taper));
        sf::Color vc(col.r, col.g, col.b, a);
        float c = std::cos(ang);
        float sn = std::sin(ang);
        m_spinnerVA.append(sf::Vertex(sf::Vector2f(cx + (radius + halfW) * c, cy + (radius + halfW) * sn), vc));
        m_spinnerVA.append(sf::Vertex(sf::Vector2f(cx + (radius - halfW) * c, cy + (radius - halfW) * sn), vc));
    }
    window.draw(m_spinnerVA, sf::BlendAdd);
}

void StartupScreen::drawLoadingSimulation(sf::RenderWindow& window, float alphaMul) {
    if (alphaMul <= 0.01f) return;

    float barW = numClampF(m_btnWidth * 1.18f, 340.0f, 460.0f);
    float barH = 13.0f;
    float barX = m_heroCenterX - barW * 0.5f;
    float barY = m_btnY + m_btnHeight * 0.50f;

    // 1. Dark glass progress track + luminous pill rim
    for (size_t i = 0; i < m_loadTrackVA.getVertexCount(); ++i) {
        m_loadTrackVA[i].color.a = static_cast<sf::Uint8>(220.0f * alphaMul);
    }
    window.draw(m_loadTrackVA);
    for (size_t i = 0; i < m_loadTrackOutlineVA.getVertexCount(); ++i) {
        m_loadTrackOutlineVA[i].color.a = static_cast<sf::Uint8>(165.0f * alphaMul);
    }
    window.draw(m_loadTrackOutlineVA);

    // 2. Luminous orchid-pink -> lantern-gold capsule fill
    float fillW = numMax(barH, barW * m_loadProgress);
    if (m_loadProgress > 0.005f) {
        UIProcedural::buildRoundedRectangle(
            m_loadFillVA, barX, barY, fillW, barH, barH * 0.5f,
            scaleAlpha(sf::Color(225, 106, 212, 248), alphaMul),
            scaleAlpha(sf::Color(255, 214, 108, 255), alphaMul), 10);
        window.draw(m_loadFillVA);

        // Soft glowing spark riding the leading edge of the progress bar
        float tipX = barX + fillW;
        float tipY = barY + barH * 0.5f;
        m_glowSprite.setPosition(tipX, tipY);
        m_glowSprite.setScale(72.0f / 256.0f, 48.0f / 256.0f);
        m_glowSprite.setColor(scaleAlpha(sf::Color(255, 224, 130, 195), alphaMul));
        window.draw(m_glowSprite, sf::BlendAdd);
    }

    // 3. Minimal spinning dual-arc vault loader + status whisper + percentage
    float textY = barY - 26.0f;
    float spinX = barX + 12.0f;
    float spinR = 10.0f;
    drawSpinnerArc(window, spinX, textY, spinR,  m_animTime * 4.2f,       2.4f, 2.4f,
                   scaleAlpha(sf::Color(250, 212, 108, 240), alphaMul));
    drawSpinnerArc(window, spinX, textY, spinR, -m_animTime * 3.1f + 1.2f, 1.8f, 2.0f,
                   scaleAlpha(sf::Color(250, 156, 223, 205), alphaMul));

    if (m_fontLoaded) {
        const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
        const sf::Font& fb = (bodyFont != nullptr) ? *bodyFont : m_font;

        const char* stageLabel = "WAKING THE CAVERN";
        if      (m_loadProgress >= 0.99f) stageLabel = "VAULT READY";
        else if (m_loadProgress >= 0.70f) stageLabel = "UNLOCKING THE ARCHIVE";
        else if (m_loadProgress >= 0.30f) stageLabel = "BALANCING VAULT CHAMBERS";

        unsigned int lblSz = static_cast<unsigned int>(numClampF(m_windowSize.y * 0.019f, 14.0f, 18.0f));
        GameFonts::drawGartuxText(
            window, stageLabel,
            barX + 32.0f, textY,
            lblSz, scaleAlpha(sf::Color(218, 226, 248, 232), alphaMul),
            sf::Text::Regular, fb, false, true, 0.0f, sf::Color::Transparent, 1.4f);

        int pct = static_cast<int>(m_loadProgress * 100.0f + 0.5f);
        std::string pctStr = std::to_string(pct) + "%";
        sf::Vector2f pctSz = GameFonts::measureGartuxText(pctStr, lblSz, sf::Text::Bold, fb, 1.1f);
        GameFonts::drawGartuxText(
            window, pctStr,
            barX + barW - pctSz.x, textY,
            lblSz, scaleAlpha(sf::Color(255, 216, 114, 245), alphaMul),
            sf::Text::Bold, fb, false, true, 0.0f, sf::Color::Transparent, 1.1f);
    }
}

void StartupScreen::drawSweepSheen(sf::RenderWindow& window, float x, float y, float w, float h,
                                   float progress01, sf::Color col) {
    if (progress01 <= 0.0f || progress01 >= 1.0f || col.a == 0u) return;

    float bandW = numMin(w * 0.22f, 76.0f);
    float skew  = h * 0.36f;
    float cx    = x + progress01 * w;
    float edgeFade = std::sin(progress01 * PI_F);
    sf::Color cMid = scaleAlpha(col, edgeFade);
    sf::Color cZero(col.r, col.g, col.b, 0);

    float xLTop = numClampF(cx - bandW * 0.5f + skew * 0.5f, x + 14.0f, x + w - 14.0f);
    float xMTop = numClampF(cx                + skew * 0.5f, x + 14.0f, x + w - 14.0f);
    float xRTop = numClampF(cx + bandW * 0.5f + skew * 0.5f, x + 14.0f, x + w - 14.0f);

    float xLBot = numClampF(cx - bandW * 0.5f - skew * 0.5f, x + 14.0f, x + w - 14.0f);
    float xMBot = numClampF(cx                - skew * 0.5f, x + 14.0f, x + w - 14.0f);
    float xRBot = numClampF(cx + bandW * 0.5f - skew * 0.5f, x + 14.0f, x + w - 14.0f);

    float yTop = y + 3.0f;
    float yBot = y + h - 3.0f;

    m_shimmerVA.clear();
    m_shimmerVA.setPrimitiveType(sf::Triangles);
    m_shimmerVA.append(sf::Vertex(sf::Vector2f(xLTop, yTop), cZero));
    m_shimmerVA.append(sf::Vertex(sf::Vector2f(xMTop, yTop), cMid));
    m_shimmerVA.append(sf::Vertex(sf::Vector2f(xMBot, yBot), cMid));
    m_shimmerVA.append(sf::Vertex(sf::Vector2f(xLTop, yTop), cZero));
    m_shimmerVA.append(sf::Vertex(sf::Vector2f(xMBot, yBot), cMid));
    m_shimmerVA.append(sf::Vertex(sf::Vector2f(xLBot, yBot), cZero));

    m_shimmerVA.append(sf::Vertex(sf::Vector2f(xMTop, yTop), cMid));
    m_shimmerVA.append(sf::Vertex(sf::Vector2f(xRTop, yTop), cZero));
    m_shimmerVA.append(sf::Vertex(sf::Vector2f(xRBot, yBot), cZero));
    m_shimmerVA.append(sf::Vertex(sf::Vector2f(xMTop, yTop), cMid));
    m_shimmerVA.append(sf::Vertex(sf::Vector2f(xRBot, yBot), cZero));
    m_shimmerVA.append(sf::Vertex(sf::Vector2f(xMBot, yBot), cMid));

    window.draw(m_shimmerVA, sf::BlendAdd);
}

void StartupScreen::update(float dt) {
    m_animTime += dt;

    // 1. Advance simulated loading sequence -> smooth handoff into interactive START GAME
    if (!m_loadingComplete) {
        m_loadElapsed += dt;
        m_loadProgress = evaluateLoadCurve(m_loadElapsed);
        if (m_loadProgress >= 1.0f) {
            m_loadProgress = 1.0f;
            m_loadingComplete = true;
        }
    }
    else if (m_readyReveal < 1.0f) {
        m_readyReveal = numMin(1.0f, m_readyReveal + dt / 0.52f);
    }

    // 2. Smooth button hover interpolation (active once loading completes)
    float targetHover = (m_loadingComplete && m_isHovered) ? 1.0f : 0.0f;
    float prevHover = m_hoverProgress;
    m_hoverProgress += (targetHover - m_hoverProgress) * numMin(dt * 11.0f, 1.0f);
    if (numAbs(targetHover - m_hoverProgress) < 0.002f) {
        m_hoverProgress = targetHover;
    }
    if (m_hoverProgress != prevHover) {
        updateButtonVisuals();
    }

    // 3. Keep wallpaper completely still (zero drift, zoom, or parallax)
    m_parallaxOffset = sf::Vector2f(0.0f, 0.0f);

    // 4. Advance cavern dust motes
    for (int i = 0; i < MAX_MOTES; ++i) {
        m_motes[i].y -= m_motes[i].speedY * dt;
        if (m_motes[i].y < -18.0f) {
            m_motes[i].y = m_windowSize.y + 18.0f;
        }
    }

    // 5. Breathing idle button halo & subtle golden frame shimmer (zero allocations)
    float pulse = 0.5f + 0.5f * std::sin(m_animTime * 2.1f);
    sf::Uint8 idleAlpha = static_cast<sf::Uint8>((16.0f + 42.0f * pulse) * (1.0f - m_hoverProgress * 0.55f));
    for (size_t i = 0; i < m_btnIdlePulseVA.getVertexCount(); ++i) {
        m_btnIdlePulseVA[i].color.a = idleAlpha;
    }

    sf::Uint8 frameAlpha = static_cast<sf::Uint8>(195.0f + 45.0f * pulse);
    for (size_t i = 0; i < m_frameBorderVA.getVertexCount(); ++i) {
        m_frameBorderVA[i].color.a = frameAlpha;
    }
}

void StartupScreen::setMousePosition(const sf::Vector2f& mousePos) {
    if (m_windowSize.x > 1.0f && m_windowSize.y > 1.0f) {
        m_mouseNorm.x = numClampF((mousePos.x / m_windowSize.x) * 2.0f - 1.0f, -1.0f, 1.0f);
        m_mouseNorm.y = numClampF((mousePos.y / m_windowSize.y) * 2.0f - 1.0f, -1.0f, 1.0f);
    }
    m_isHovered = UIProcedural::isPointInPill(
        mousePos.x, mousePos.y, m_btnX, m_btnY - 3.0f, m_btnWidth, m_btnHeight + 6.0f, m_btnRadius);
}

void StartupScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    if (event.type == sf::Event::MouseMoved) {
        setMousePosition(window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y)));
    }
    else if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mousePos = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            setMousePosition(mousePos);
            if (!m_loadingComplete) {
                // Clicking during loading smoothly skips straight to ready
                m_loadProgress = 1.0f;
                m_loadingComplete = true;
                return;
            }
            if (m_readyReveal > 0.35f && m_isHovered) {
                m_isPressed = true;
                updateButtonVisuals();
            }
        }
    }
    else if (event.type == sf::Event::MouseButtonReleased) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mousePos = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
            setMousePosition(mousePos);
            if (m_loadingComplete && m_readyReveal > 0.35f && m_isPressed && m_isHovered) {
                m_transitionTriggered = true;
                cout << "[StartupScreen] START GAME clicked! Entering Main Menu..." << endl;
            }
            m_isPressed = false;
            updateButtonVisuals();
        }
    }
    else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Return || event.key.code == sf::Keyboard::Space) {
            if (!m_loadingComplete) {
                m_loadProgress = 1.0f;
                m_loadingComplete = true;
            }
            else if (m_readyReveal > 0.35f) {
                m_transitionTriggered = true;
                cout << "[StartupScreen] Start triggered via keyboard! Entering Main Menu..." << endl;
            }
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
    m_animTime = 0.0f;
    m_loadElapsed = 0.0f;
    m_loadProgress = 0.0f;
    m_loadingComplete = false;
    m_readyReveal = 0.0f;
    updateButtonVisuals();
}

void StartupScreen::draw(sf::RenderWindow& window) {
    sf::Vector2u curSize = window.getSize();
    if (numAbs(static_cast<float>(curSize.x) - m_windowSize.x) > 1.0f ||
        numAbs(static_cast<float>(curSize.y) - m_windowSize.y) > 1.0f) {
        updateLayout(static_cast<float>(curSize.x), static_cast<float>(curSize.y));
    }

    float winW = m_windowSize.x;
    float winH = m_windowSize.y;

    float sceneFade = easeOutCubic(m_animTime / 0.70f);
    float titleFade = easeOutCubic((m_animTime - 0.20f) / 0.85f);
    float titleFloat = std::sin(m_animTime * 1.15f) * 3.0f;
    float titleDy = (1.0f - titleFade) * 14.0f + titleFloat;

    // 1. Living cavern background + natural shadow scrim
    window.draw(m_solidBackground);
    if (m_hasBgTexture && m_bgSprite) {
        window.draw(*m_bgSprite);
        window.draw(m_tintVA);
    }

    // 2. Animated water ripples + organic lantern flicker + root glow + moonlight shafts
    drawWaterRipples(window, sceneFade);

    {
        sf::RenderStates addShift;
        addShift.blendMode = sf::BlendAdd;
        addShift.transform.translate(m_parallaxOffset.x * 0.6f, m_parallaxOffset.y * 0.4f);
        if (sceneFade > 0.01f) {
            window.draw(m_godRaysVA, addShift);
        }

        // Organic dual-wave lantern flame flicker (not a uniform sine wave)
        float flickerL = 0.80f + 0.11f * std::sin(m_animTime * 5.3f)        + 0.09f * std::sin(m_animTime * 11.7f + 0.8f);
        float flickerR = 0.80f + 0.11f * std::sin(m_animTime * 4.9f + 2.1f) + 0.09f * std::sin(m_animTime * 10.9f + 1.9f);
        float rootPulse = 0.72f + 0.28f * std::sin(m_animTime * 1.55f);

        auto drawEnvLight = [&](float nx, float ny, float sizePx, sf::Color col, float intensity) {
            m_glowSprite.setPosition(winW * nx + m_parallaxOffset.x, winH * ny + m_parallaxOffset.y);
            m_glowSprite.setScale(sizePx / 256.0f, sizePx / 256.0f);
            m_glowSprite.setColor(scaleAlpha(col, sceneFade * intensity));
            window.draw(m_glowSprite, sf::BlendAdd);
        };

        // Pink root aura + two flickering treasure pod lanterns + gem glows + pool reflection
        drawEnvLight(0.685f, 0.37f, winH * 0.44f, sf::Color(250, 142, 224, 58), rootPulse);
        drawEnvLight(0.590f, 0.54f, winH * 0.24f, sf::Color(255, 198, 92,  52), flickerL);
        drawEnvLight(0.590f, 0.65f, winH * 0.15f, sf::Color(75,  228, 140, 48), 0.75f + 0.25f * std::sin(m_animTime * 2.1f));
        drawEnvLight(0.775f, 0.54f, winH * 0.24f, sf::Color(255, 186, 80,  52), flickerR);
        drawEnvLight(0.680f, 0.85f, winH * 0.36f, sf::Color(165, 118, 235, 34), rootPulse);
    }

    // 3. Soft vignette, then clearly visible rolling cavern fog + subtle dust motes
    window.draw(m_vignetteSprite);
    drawFogLayers(window, sceneFade);
    drawDustMotes(window, sceneFade);

    // 4. Clean, monumental VAULT / HEIST title (zero boxes, zero clutter)
    if (m_fontLoaded && titleFade > 0.01f) {
        float titlePulse = 0.80f + 0.20f * std::sin(m_animTime * 1.6f);
        m_glowSprite.setPosition(m_heroCenterX, m_titleY - 58.0f + titleDy);
        m_glowSprite.setScale((m_btnWidth * 1.65f) / 256.0f, (winH * 0.28f) / 256.0f);
        m_glowSprite.setColor(scaleAlpha(sf::Color(250, 145, 225, 56), titleFade * titlePulse));
        window.draw(m_glowSprite, sf::BlendAdd);

        m_glowSprite.setPosition(m_heroCenterX, m_titleY + 66.0f + titleDy);
        m_glowSprite.setScale((m_btnWidth * 1.55f) / 256.0f, (winH * 0.26f) / 256.0f);
        m_glowSprite.setColor(scaleAlpha(sf::Color(250, 200, 90, 50), titleFade * titlePulse));
        window.draw(m_glowSprite, sf::BlendAdd);

        drawTextShifted(window, m_titleTopShadow, titleDy, titleFade);
        drawTextShifted(window, m_titleTopText,   titleDy, titleFade);
        drawTextShifted(window, m_titleBotShadow, titleDy, titleFade);
        drawTextShifted(window, m_titleBotText,   titleDy, titleFade);

        // Single understated fading gold hairline beneath the title
        sf::RenderStates lineSt;
        lineSt.transform.translate(0.0f, (1.0f - titleFade) * 10.0f);
        window.draw(m_titleLineVA, lineSt);
    }

    // 5. Phase 1: Sleek Loading Simulation  --->  Phase 2: Hero START GAME pill button
    float loaderAlpha = sceneFade * (1.0f - easeOutCubic(m_readyReveal * 1.35f));
    if (loaderAlpha > 0.01f) {
        drawLoadingSimulation(window, loaderAlpha);
    }

    float btnEase = easeOutCubic(m_readyReveal);
    if (btnEase > 0.01f) {
        float btnDy = (1.0f - btnEase) * 12.0f;
        sf::RenderStates btnState;
        btnState.transform.translate(0.0f, btnDy);

        float hoverLift  = -2.5f * m_hoverProgress;
        float btnCenterY = m_btnY + hoverLift + m_btnHeight * 0.5f + btnDy;

        // Warm ambient backlight behind the CTA pill
        m_glowSprite.setPosition(m_heroCenterX, btnCenterY);
        m_glowSprite.setScale((m_btnWidth * (1.26f + 0.24f * m_hoverProgress)) / 256.0f,
                              (m_btnHeight * (2.20f + 0.55f * m_hoverProgress)) / 256.0f);
        m_glowSprite.setColor(scaleAlpha(
            UIProcedural::lerpColor(sf::Color(210, 92, 198, 54), sf::Color(250, 205, 95, 118), m_hoverProgress),
            btnEase));
        window.draw(m_glowSprite, sf::BlendAdd);

        // Fade button VAs smoothly during crossfade reveal
        auto applyAlphaToVA = [](sf::VertexArray& va, float mul) {
            for (size_t i = 0; i < va.getVertexCount(); ++i) {
                va[i].color.a = static_cast<sf::Uint8>(static_cast<float>(va[i].color.a) * mul);
            }
        };

        if (btnEase < 0.995f) {
            // Re-sync clean colors on next frame via updateButtonVisuals
            sf::VertexArray shadowTmp = m_btnShadowVA;
            sf::VertexArray bodyTmp   = m_btnBodyVA;
            sf::VertexArray sheenTmp  = m_btnSheenVA;
            sf::VertexArray outTmp    = m_btnOutlineVA;
            applyAlphaToVA(shadowTmp, btnEase);
            applyAlphaToVA(bodyTmp,   btnEase);
            applyAlphaToVA(sheenTmp,  btnEase);
            applyAlphaToVA(outTmp,    btnEase);
            window.draw(shadowTmp, btnState);
            window.draw(bodyTmp,   btnState);
            window.draw(sheenTmp,  btnState);
            window.draw(outTmp,    btnState);
        }
        else {
            window.draw(m_btnShadowVA,    btnState);
            window.draw(m_btnIdlePulseVA, btnState);
            if (m_hoverProgress > 0.01f && m_btnGlowVA.getVertexCount() > 0) {
                window.draw(m_btnGlowVA, btnState);
            }
            window.draw(m_btnBodyVA,  btnState);
            window.draw(m_btnSheenVA, btnState);

            float sweepPeriod = (m_hoverProgress > 0.25f) ? 1.85f : 3.6f;
            float btnCycle = std::fmod(m_animTime, sweepPeriod);
            if (btnCycle < 0.85f) {
                float pressInset = m_isPressed ? 2.0f : 0.0f;
                drawSweepSheen(window, m_btnX + pressInset, m_btnY + hoverLift + pressInset + btnDy,
                               m_btnWidth - pressInset * 2.0f, m_btnHeight - pressInset * 2.0f,
                               btnCycle / 0.85f, sf::Color(255, 245, 255, static_cast<sf::Uint8>(54.0f + 42.0f * m_hoverProgress)));
            }
            window.draw(m_btnOutlineVA, btnState);
        }

        if (m_fontLoaded && m_startButtonText) {
            drawTextShifted(window, m_startButtonText, btnDy, btnEase);
        }

        // Understated, classy key hint
        if (m_fontLoaded) {
            float promptPulse = 0.62f + 0.38f * std::sin(m_animTime * 2.0f);
            unsigned int promptSz = static_cast<unsigned int>(numClampF(winH * 0.0145f, 11.0f, 14.0f));
            const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
            const sf::Font& fb = (bodyFont != nullptr) ? *bodyFont : m_font;
            GameFonts::drawGartuxText(
                window, "PRESS ENTER TO PLAY",
                m_heroCenterX, m_btnY + m_btnHeight + 24.0f + btnDy,
                promptSz, scaleAlpha(sf::Color(190, 204, 234, static_cast<sf::Uint8>(195.0f * promptPulse)), btnEase),
                sf::Text::Regular, fb, true, true, 0.0f, sf::Color::Transparent, 2.0f);
        }
    }

    // 6. Full-screen rounded golden boundary line framing the startup screen
    window.draw(m_frameGlowVA, sf::BlendAdd);
    window.draw(m_frameBorderVA);
}
