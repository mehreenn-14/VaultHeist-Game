#pragma once

#include "Screen.h"
#include <SFML/Graphics.hpp>
#include <string>

namespace UIProcedural {
    void buildRoundedRectangle(sf::VertexArray& va, float x, float y, float width, float height, float radius, sf::Color colorLeft, sf::Color colorRight, int pointsPerCorner = 12);
    void buildRoundedRectangleOutline(sf::VertexArray& va, float x, float y, float width, float height, float radius, float thickness, sf::Color colorLeft, sf::Color colorRight, int pointsPerCorner = 12);
    bool isPointInPill(float px, float py, float x, float y, float w, float h, float r);
    sf::Color lerpColor(const sf::Color& c1, const sf::Color& c2, float t);
}

class StartupScreen : public Screen {
public:
    StartupScreen();
    ~StartupScreen() override;

    // Owns raw pointers: copying would cause double deletes.
    StartupScreen(const StartupScreen&) = delete;
    StartupScreen& operator=(const StartupScreen&) = delete;

    bool loadFont(const std::string& fontPath = "");
    bool loadBackground(const std::string& texturePath);

    void update(float dt) override;
    void draw(sf::RenderWindow& window) override;
    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;

    int getNextScreen() const override;
    void resetNextScreen() override;
    void onEnter() override;

private:
    static const int MAX_MOTES = 42;
    static const int MAX_RIPPLES = 14;

    struct DustMote {
        float x;
        float y;
        float speedY;
        float driftAmp;
        float driftFreq;
        float phase;
        float radius;
        float depth;
        int   tint; // 0=moonlight cyan, 1=pale orchid, 2=warm gold
    };

    struct WaterRipple {
        float nx;     // normalized x inside pool
        float ny;     // normalized y inside pool
        float width;
        float speed;
        float phase;
        bool  isPink;
    };

    void initBackdrop();
    void initAtmosphere();
    void buildFogTexture(sf::Texture& outTex, unsigned int width, unsigned int height, unsigned int seedOffset);
    void updateLayout(float windowWidth, float windowHeight);
    void buildAtmosphericOverlays();
    void updateButtonVisuals();
    void setMousePosition(const sf::Vector2f& mousePos);
    void destroyTexts();

    // Zero-allocation procedural render passes
    void drawFogLayers(sf::RenderWindow& window, float alphaMul);
    void drawWaterRipples(sf::RenderWindow& window, float alphaMul);
    void drawDustMotes(sf::RenderWindow& window, float alphaMul);
    void drawLoadingSimulation(sf::RenderWindow& window, float alphaMul);
    void drawSpinnerArc(sf::RenderWindow& window, float cx, float cy, float radius,
                        float startAngle, float sweepAngle, float thickness, sf::Color col);
    void drawSweepSheen(sf::RenderWindow& window, float x, float y, float w, float h,
                        float progress01, sf::Color col);

private:
    sf::Vector2f       m_windowSize;
    sf::RectangleShape m_solidBackground;
    sf::Texture        m_bgTexture;
    sf::Sprite*        m_bgSprite;
    bool               m_hasBgTexture;
    float              m_bgBaseScale;
    sf::Vector2f       m_bgBasePos;

    // Cached procedural textures (built once, zero per-frame allocations)
    sf::Texture m_vignetteTexture;
    sf::Sprite  m_vignetteSprite;
    sf::Texture m_glowTexture;
    sf::Sprite  m_glowSprite;
    sf::Texture m_fogTexFar;
    sf::Texture m_fogTexNear;
    sf::Sprite  m_fogSprite;

    // Reusable atmospheric geometry
    sf::VertexArray m_tintVA;
    sf::VertexArray m_godRaysVA;
    sf::VertexArray m_frameGlowVA;
    sf::VertexArray m_frameBorderVA;
    sf::VertexArray m_titleLineVA;
    sf::VertexArray m_shimmerVA;
    sf::VertexArray m_spinnerVA;
    sf::VertexArray m_loadTrackVA;
    sf::VertexArray m_loadTrackOutlineVA;
    sf::VertexArray m_loadFillVA;
    sf::CircleShape m_dotShape;

    DustMote    m_motes[MAX_MOTES];
    WaterRipple m_ripples[MAX_RIPPLES];

    // Focal layout anchors
    float m_heroCenterX;
    float m_titleY;

    // Single START GAME glassmorphic pill button
    float m_btnX, m_btnY, m_btnWidth, m_btnHeight, m_btnRadius;
    sf::VertexArray m_btnShadowVA;
    sf::VertexArray m_btnIdlePulseVA;
    sf::VertexArray m_btnGlowVA;
    sf::VertexArray m_btnBodyVA;
    sf::VertexArray m_btnSheenVA;
    sf::VertexArray m_btnOutlineVA;

    // Fonts & hero texts
    sf::Font  m_font;
    bool      m_fontLoaded;
    sf::Text* m_titleTopShadow;
    sf::Text* m_titleTopText;
    sf::Text* m_titleBotShadow;
    sf::Text* m_titleBotText;
    sf::Text* m_startButtonText;

    // Loading simulation state
    float m_loadElapsed;
    float m_loadProgress;      // 0.0 -> 1.0
    bool  m_loadingComplete;
    float m_readyReveal;       // 0.0 -> 1.0 smooth crossfade from loader into START GAME

    // Interaction & camera parallax
    sf::Vector2f m_mouseNorm;
    sf::Vector2f m_parallaxOffset;
    bool  m_isHovered;
    bool  m_isPressed;
    bool  m_transitionTriggered;
    float m_hoverProgress;
    float m_animTime;
};
