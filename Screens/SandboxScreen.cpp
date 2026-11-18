#include "SandboxScreen.h"
#include "GameFonts.h"
#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <string>

using namespace std;

static int strLenPlain(const char* s)
{
    int n = 0;
    while (s[n] != '\0') n++;
    return n;
}

// ---------------------------------------------------------------------------
// Anonymous-namespace utilities
// ---------------------------------------------------------------------------
namespace {

    inline float sbMin(float a, float b) { return (a < b) ? a : b; }
    inline float sbMax(float a, float b) { return (a > b) ? a : b; }
    inline float sbAbs(float a)          { return (a < 0.0f) ? -a : a; }
    inline float sbClampF(float v, float lo, float hi) {
        if (v < lo) return lo;
        if (v > hi) return hi;
        return v;
    }
    inline int sbClampInt(int v, int lo, int hi) {
        if (v < lo) return lo;
        if (v > hi) return hi;
        return v;
    }

    inline bool fileExists(const std::string& path) {
        std::ifstream f(path.c_str());
        return f.good();
    }

    // -----------------------------------------------------------------------
    // drawGlassPanel – populates three vertex arrays for a glass-effect panel
    // -----------------------------------------------------------------------
    static void drawGlassPanel(sf::VertexArray& vaGlow,
                                sf::VertexArray& vaBody,
                                sf::VertexArray& vaOutline,
                                float x, float y, float w, float h,
                                float radius)
    {
        // Outer glow
        UIProcedural::buildRoundedRectangleOutline(
            vaGlow,
            x - 5.f, y - 5.f, w + 10.f, h + 10.f,
            radius + 5.f, 5.f,
            sf::Color(250, 156, 223, 35),
            sf::Color(140,  66, 157, 30),
            12);

        // Frosted body
        UIProcedural::buildRoundedRectangle(
            vaBody,
            x, y, w, h, radius,
            sf::Color(30, 35, 60, 150),
            sf::Color(30, 35, 60, 150),
            12);

        // Bright outline
        UIProcedural::buildRoundedRectangleOutline(
            vaOutline,
            x, y, w, h, radius, 2.f,
            sf::Color(255, 230, 245, 180),
            sf::Color(250, 156, 223, 170),
            12);
    }

    // -----------------------------------------------------------------------
    // drawPillButton – populates body / outline / glow VAs for one button
    // -----------------------------------------------------------------------
    static void drawPillButton(sf::VertexArray& vaBody,
                                sf::VertexArray& vaOutline,
                                sf::VertexArray& vaGlow,
                                float x, float y, float w, float h,
                                float hoverProgress,
                                bool  pressed,
                                bool  enabled)
    {
        // Base colour stops
        sf::Color normalL(140,  66, 157);
        sf::Color normalR(211, 100, 197);
        sf::Color hoverL (170,  85, 192);
        sf::Color hoverR (235, 125, 222);

        if (!enabled) {
            // Dim by 0.45
            normalL = sf::Color(
                static_cast<sf::Uint8>(normalL.r * 0.45f),
                static_cast<sf::Uint8>(normalL.g * 0.45f),
                static_cast<sf::Uint8>(normalL.b * 0.45f));
            normalR = sf::Color(
                static_cast<sf::Uint8>(normalR.r * 0.45f),
                static_cast<sf::Uint8>(normalR.g * 0.45f),
                static_cast<sf::Uint8>(normalR.b * 0.45f));
            hoverL  = normalL;
            hoverR  = normalR;
        }

        sf::Color currentL = UIProcedural::lerpColor(normalL, hoverL, hoverProgress);
        sf::Color currentR = UIProcedural::lerpColor(normalR, hoverR, hoverProgress);

        if (pressed) {
            x += 1.5f;
            y += 1.5f;
            w -= 3.0f;
            h -= 3.0f;
        }

        float radius = h * 0.5f;

        UIProcedural::buildRoundedRectangle(vaBody, x, y, w, h, radius,
                                             currentL, currentR, 14);

        // Outline
        sf::Color outlineNormal(255, 235, 248, enabled ? 80  : 40);
        sf::Color outlineHover (255, 240, 250, enabled ? 240 : 120);
        sf::Color currentOutline = UIProcedural::lerpColor(outlineNormal, outlineHover, hoverProgress);

        float outlineThick = 2.0f + hoverProgress;
        UIProcedural::buildRoundedRectangleOutline(vaOutline, x, y, w, h, radius,
                                                    outlineThick,
                                                    currentOutline, currentOutline, 14);

        // Glow (only when hovering)
        if (hoverProgress > 0.01f) {
            float glowPad = 6.0f * hoverProgress;
            sf::Uint8 glowAlpha = static_cast<sf::Uint8>(85.0f * hoverProgress);
            sf::Color glowCol(220, 110, 205, glowAlpha);
            UIProcedural::buildRoundedRectangleOutline(
                vaGlow,
                x - glowPad, y - glowPad,
                w + glowPad * 2.0f, h + glowPad * 2.0f,
                radius + glowPad, glowPad,
                glowCol, glowCol, 14);
        } else {
            vaGlow.clear();
        }
    }

} // anonymous namespace

// ---------------------------------------------------------------------------
// Constructor / Destructor
// ---------------------------------------------------------------------------
SandboxScreen::SandboxScreen()
    : m_windowSize(static_cast<float>(GameFonts::UI_WINDOW_WIDTH), static_cast<float>(GameFonts::UI_WINDOW_HEIGHT)),
      m_bgSprite(nullptr), m_hasBgTexture(false),
      m_fontLoaded(false),
      m_leftPanelX(0.f), m_leftPanelY(0.f), m_leftPanelW(380.f), m_leftPanelH(820.f),
      m_rightPanelX(0.f), m_rightPanelY(0.f), m_rightPanelW(1120.f), m_rightPanelH(820.f),
      m_modeBtnW(164.f), m_modeBtnH(50.f),
      m_actionBtnX(0.f), m_actionBtnW(0.f), m_actionBtnH(48.f),
      m_rotBtnY(0.f), m_rotBtnW(164.f), m_rotBtnH(48.f),
      m_backBtnX(0.f), m_backBtnY(0.f), m_backBtnW(190.f), m_backBtnH(46.f),
      m_activeMode(Mode::AVL),
      m_inputFocused(false),
      m_returnToMenu(false),
      m_avlTree(new AVLTree()),
      m_hasUndoSnapshot(false),
      m_zoomFactor(1.0f),
      m_isPanning(false),
      m_panStartMouse(0, 0),
      m_panStartCenter(800.f, 360.f),
      m_selectedNodeId(0),
      m_hoveredNodeId(0),
      m_lastMousePos(0.f, 0.f),
      m_duplicateRejected(false),
      m_statusBanner("AVL Sandbox: Click a node then click Rotate Left / Rotate Right (or [L]/[P]). [K]=kth [R]=rank [G]=200 [Z]=Undo [F]=Fit"),
      m_titleText(nullptr), m_subtitleText(nullptr),
      m_modeLabelText(nullptr), m_valueLabelText(nullptr),
      m_previewText(nullptr), m_footerText(nullptr),
      m_backBtnText(nullptr), m_inputText(nullptr)
{
    for (int i = 0; i < 4; ++i) {
        m_modeBtnX[i] = 0.f;
        m_modeBtnY[i] = 0.f;
        m_modeBtnText[i] = nullptr;
    }
    for (int i = 0; i < 5; ++i) {
        m_actionBtnY[i] = 0.f;
        m_actionBtnText[i] = nullptr;
    }
    for (int i = 0; i < 2; ++i) {
        m_rotBtnX[i] = 0.f;
        m_rotBtnText[i] = nullptr;
    }
    for (int i = 0; i < 12; ++i) {
        m_hoverProgress[i] = 0.f;
        m_isHovered[i]     = false;
        m_isPressed[i]     = false;
    }
    m_inputBuffer[0] = '\0';
    m_undoSnapshot[0] = '\0';

    m_solidBackground.setFillColor(sf::Color(10, 13, 28));
    m_tintRect.setFillColor(sf::Color(10, 13, 28, 175));

    // Seed initial AVL sandbox tree
    int starterKeys[7] = { 50, 30, 70, 20, 40, 60, 80 };
    for (int i = 0; i < 7; ++i) {
        m_avlTree->insert(starterKeys[i]);
    }

    loadFont("");
    loadBackground("sandbox_bg.jpg");
    updateLayout(m_windowSize.x, m_windowSize.y);
    refreshAvlLayout(false);
    fitAvlView();
}

SandboxScreen::~SandboxScreen() {
    destroyTexts();
    delete m_bgSprite;
    delete m_avlTree;
}

void SandboxScreen::refreshAvlLayout(bool animate) {
    if (animate) {
        m_animator.capturePreOperationPositions(m_layout);
    }
    float cx = m_rightPanelX + m_rightPanelW * 0.5f;
    float topY = m_rightPanelY + 80.f;
    m_layout.computeLayout(*m_avlTree, cx, topY, 56.f, 82.f);
    if (animate) {
        m_animator.startOperationAnimation(m_layout, m_avlTree->getEventLog());
    } else {
        m_animator.snapToTarget(m_layout);
    }
}

void SandboxScreen::fitAvlView() {
    float minX = 0.f, maxX = 0.f, minY = 0.f, maxY = 0.f;
    m_layout.getBounds(minX, maxX, minY, maxY);
    float treeW = (maxX - minX) + 120.f;
    float treeH = (maxY - minY) + 140.f;
    float scaleX = treeW / (m_rightPanelW > 200.f ? m_rightPanelW : 800.f);
    float scaleY = treeH / (m_rightPanelH > 200.f ? m_rightPanelH : 600.f);
    float scale = scaleX > scaleY ? scaleX : scaleY;
    if (scale < 0.85f) scale = 0.85f;
    if (scale > 6.5f) scale = 6.5f;
    m_zoomFactor = scale;
    m_treeView.setSize(m_windowSize.x * m_zoomFactor, m_windowSize.y * m_zoomFactor);
    m_treeView.setCenter((minX + maxX) * 0.5f, (minY + maxY) * 0.5f);
}

bool SandboxScreen::isRotateEnabled(bool leftDir) const {
    if (m_activeMode != Mode::AVL || m_selectedNodeId <= 0 || m_avlTree == nullptr)
        return false;
    AVLNode* node = m_avlTree->findNodeById(m_selectedNodeId);
    if (node == nullptr) return false;
    return leftDir ? (node->right != nullptr) : (node->left != nullptr);
}

void SandboxScreen::triggerManualRotation(bool leftDir) {
    if (!isRotateEnabled(leftDir)) {
        m_statusBanner = leftDir
            ? "Rotate Left disabled: select a node with a right child."
            : "Rotate Right disabled: select a node with a left child.";
        return;
    }
    int snapLen = 0;
    m_hasUndoSnapshot = m_saveManager.captureSnapshot(*m_avlTree, m_undoSnapshot, 2048, snapLen);
    m_animator.capturePreOperationPositions(m_layout);
    if (m_avlTree->rotateAtNode(m_selectedNodeId, leftDir)) {
        m_duplicateRejected = false;
        m_statusBanner = string("Manual Rotate ") + (leftDir ? "Left" : "Right") + " executed.";
        refreshAvlLayout(true);
        updateButtonVisuals(10);
        updateButtonVisuals(11);
    }
}

// ---------------------------------------------------------------------------
// destroyTexts
// ---------------------------------------------------------------------------
void SandboxScreen::destroyTexts() {
    delete m_titleText;      m_titleText      = nullptr;
    delete m_subtitleText;   m_subtitleText   = nullptr;
    delete m_modeLabelText;  m_modeLabelText  = nullptr;
    delete m_valueLabelText; m_valueLabelText = nullptr;
    delete m_previewText;    m_previewText    = nullptr;
    delete m_footerText;     m_footerText     = nullptr;
    delete m_backBtnText;    m_backBtnText    = nullptr;
    delete m_inputText;      m_inputText      = nullptr;

    for (int i = 0; i < 4; ++i) { delete m_modeBtnText[i];   m_modeBtnText[i]   = nullptr; }
    for (int i = 0; i < 5; ++i) { delete m_actionBtnText[i]; m_actionBtnText[i] = nullptr; }
    for (int i = 0; i < 2; ++i) { delete m_rotBtnText[i];    m_rotBtnText[i]    = nullptr; }
}

// ---------------------------------------------------------------------------
// loadFont
// ---------------------------------------------------------------------------
bool SandboxScreen::loadFont(const std::string& fontPath) {
    if (!fontPath.empty() && fileExists(fontPath) && m_font.loadFromFile(fontPath))
        m_fontLoaded = true;

    if (!m_fontLoaded) {
        const char* fallbacks[] = {
            "assets/Fonts/SuperShiny-0v0rG.ttf",
            "SuperShiny-0v0rG.ttf",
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
        cerr << "[SandboxScreen] Warning: no font could be loaded. Text will not be displayed." << endl;
        return false;
    }

    destroyTexts();

    const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
    const sf::Font& body = (bodyFont != nullptr) ? *bodyFont : m_font;

    // Helper lambda
    auto makeText = [&](const std::string& str, unsigned int sz,
                        sf::Color col, bool bold = false) -> sf::Text* {
        sf::Text* t = new sf::Text(str, body, sz);
        t->setFillColor(col);
        if (bold) t->setStyle(sf::Text::Bold);
        return t;
    };

    m_titleText      = new sf::Text("SANDBOX", m_font, GameFonts::scaleFont(30));
    m_titleText->setFillColor(sf::Color(250,156,223));
    m_titleText->setStyle(sf::Text::Bold);
    m_subtitleText   = makeText("FREE-PLAY DATA STRUCTURE LAB",         GameFonts::scaleFont(11), sf::Color(160,180,225,200), false);
    m_modeLabelText  = makeText("MODE",                                  GameFonts::scaleFont(12), sf::Color(250,156,223),     true);
    m_valueLabelText = makeText("VALUE",                                 GameFonts::scaleFont(12), sf::Color(250,156,223),     true);
    m_footerText     = makeText("AVL Sandbox active -- Z:Undo  F:Fit  G:200-Node Stress",
                                GameFonts::scaleFont(10), sf::Color(160,180,225,200), false);
    m_previewText    = makeText("TREE PREVIEW -- MODEL HOOKUP PENDING", GameFonts::scaleFont(14), sf::Color(160,180,225,120), false);

    // Mode button labels
    const char* modeLabels[4] = { "Binary Tree", "BST", "AVL", "Max Heap" };
    for (int i = 0; i < 4; ++i)
        m_modeBtnText[i] = makeText(modeLabels[i], GameFonts::scaleFont(14), sf::Color::White, true);

    // Action button labels
    const char* actionLabels[5] = { "Insert", "Delete", "Search", "Random Gen", "Clear" };
    for (int i = 0; i < 5; ++i)
        m_actionBtnText[i] = makeText(actionLabels[i], GameFonts::scaleFont(14), sf::Color::White, true);

    // Rotation button labels
    m_rotBtnText[0] = makeText("Rotate Left",  GameFonts::scaleFont(13), sf::Color::White, true);
    m_rotBtnText[1] = makeText("Rotate Right", GameFonts::scaleFont(13), sf::Color::White, true);

    m_backBtnText = makeText("< MAIN MENU", GameFonts::scaleFont(13), sf::Color::White, true);
    m_inputText   = makeText("enter number", GameFonts::scaleFont(14), sf::Color(160,180,225,180), false);

    updateLayout(m_windowSize.x, m_windowSize.y);
    return true;
}

// ---------------------------------------------------------------------------
// loadBackground
// ---------------------------------------------------------------------------
bool SandboxScreen::loadBackground(const std::string& texturePath) {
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
                    m_windowSize.x / static_cast<float>(texSize.x),
                    m_windowSize.y / static_cast<float>(texSize.y));
            }
            return true;
        }
    }
    cerr << "[SandboxScreen] Warning: background '" << texturePath
         << "' not found. Using solid colour." << endl;
    m_hasBgTexture = false;
    return false;
}

// ---------------------------------------------------------------------------
// updateLayout
// ---------------------------------------------------------------------------
void SandboxScreen::updateLayout(float winW, float winH) {
    m_windowSize = sf::Vector2f(winW, winH);

    // Solid background + tint
    m_solidBackground.setSize(sf::Vector2f(winW, winH));
    m_solidBackground.setPosition(0.f, 0.f);
    m_tintRect.setSize(sf::Vector2f(winW, winH));
    m_tintRect.setPosition(0.f, 0.f);

    // Background sprite rescale
    if (m_hasBgTexture && m_bgSprite) {
        sf::Vector2u texSize = m_bgTexture.getSize();
        if (texSize.x > 0 && texSize.y > 0) {
            m_bgSprite->setScale(
                winW / static_cast<float>(texSize.x),
                winH / static_cast<float>(texSize.y));
        }
    }

    // ---- Panels ----
    m_leftPanelX = 32.f;
    m_leftPanelY = 40.f;
    m_leftPanelW = 380.f;
    m_leftPanelH = winH - 80.f;

    m_rightPanelX = m_leftPanelX + m_leftPanelW + 24.f;
    m_rightPanelY = 40.f;
    m_rightPanelW = winW - m_rightPanelX - 32.f;
    m_rightPanelH = winH - 80.f;

    drawGlassPanel(m_leftPanelGlowVA,  m_leftPanelBodyVA,  m_leftPanelOutlineVA,
                   m_leftPanelX,  m_leftPanelY,  m_leftPanelW,  m_leftPanelH,  18.f);
    drawGlassPanel(m_rightPanelGlowVA, m_rightPanelBodyVA, m_rightPanelOutlineVA,
                   m_rightPanelX, m_rightPanelY, m_rightPanelW, m_rightPanelH, 18.f);

    // ---- Mode buttons (2x2 grid) ----
    const float modeGap = 12.f;
    m_modeBtnW = (m_leftPanelW - 40.f - modeGap) * 0.5f;
    m_modeBtnH = 50.f;

    m_modeBtnX[0] = m_leftPanelX + 20.f;
    m_modeBtnX[1] = m_leftPanelX + 20.f + m_modeBtnW + modeGap;
    m_modeBtnY[0] = m_leftPanelY + 150.f;
    m_modeBtnY[1] = m_modeBtnY[0];
    m_modeBtnY[2] = m_modeBtnY[0] + m_modeBtnH + modeGap;
    m_modeBtnY[3] = m_modeBtnY[2];
    m_modeBtnX[2] = m_modeBtnX[0];
    m_modeBtnX[3] = m_modeBtnX[1];

    // ---- Text input box ----
    float rowY = m_leftPanelY + 308.f;
    m_textBox.setSize(sf::Vector2f(236.f, 48.f));
    m_textBox.setFillColor(sf::Color(30, 35, 60, 150));
    m_textBox.setOutlineThickness(2.f);
    m_textBox.setOutlineColor(sf::Color(250, 156, 223, 170));
    m_textBox.setPosition(m_leftPanelX + 20.f, rowY);

    m_textBoxGlow.setSize(sf::Vector2f(246.f, 58.f));
    m_textBoxGlow.setFillColor(sf::Color(0, 0, 0, 0));
    m_textBoxGlow.setOutlineThickness(4.f);
    m_textBoxGlow.setOutlineColor(sf::Color(250, 156, 223, 100));
    m_textBoxGlow.setPosition(m_leftPanelX + 15.f, rowY - 5.f);

    // ---- Insert button (index 0 in action arrays) ----
    m_actionBtnX = m_leftPanelX + 266.f;         // next to text box
    m_actionBtnY[0] = rowY;
    m_actionBtnW = m_leftPanelW - 40.f;
    m_actionBtnH = 48.f;

    const float insertBtnW  = 94.f;
    const float actionBtnWide = m_leftPanelW - 40.f;
    const float actionGap   = 12.f;
    float curActionY = rowY + 64.f;
    for (int i = 1; i < 5; ++i) {
        m_actionBtnY[i] = curActionY;
        curActionY += m_actionBtnH + actionGap;
    }

    // ---- Manual Rotation buttons (side-by-side below Clear) ----
    const float rotGap = 12.f;
    m_rotBtnW = (actionBtnWide - rotGap) * 0.5f;
    m_rotBtnH = 48.f;
    m_rotBtnY = curActionY + 4.f;
    m_rotBtnX[0] = m_leftPanelX + 20.f;
    m_rotBtnX[1] = m_rotBtnX[0] + m_rotBtnW + rotGap;

    // ---- Back button ----
    m_backBtnX = winW - 210.f;
    m_backBtnY = 20.f;
    m_backBtnW = 190.f;
    m_backBtnH = 46.f;

    // ---- Grid lines for right panel ----
    // 3 horizontal lines
    for (int i = 0; i < 3; ++i) {
        float y = m_rightPanelY + m_rightPanelH * (static_cast<float>(i + 1) / 4.f);
        m_gridLines[i].setSize(sf::Vector2f(m_rightPanelW, 1.f));
        m_gridLines[i].setPosition(m_rightPanelX, y);
        m_gridLines[i].setFillColor(sf::Color(255, 255, 255, 15));
    }
    // 3 vertical lines
    for (int i = 0; i < 3; ++i) {
        float x = m_rightPanelX + m_rightPanelW * (static_cast<float>(i + 1) / 4.f);
        m_gridLines[3 + i].setSize(sf::Vector2f(1.f, m_rightPanelH));
        m_gridLines[3 + i].setPosition(x, m_rightPanelY);
        m_gridLines[3 + i].setFillColor(sf::Color(255, 255, 255, 15));
    }

    // ---- Rebuild all button visuals ----
    // We need to pass the per-button geometry; updateButtonVisuals reads the members,
    // so we update the Insert dimensions first.
    m_actionBtnW = insertBtnW;   // insert width
    for (int i = 0; i < 12; ++i)
        updateButtonVisuals(i);

    // Restore wide width for action buttons in future calls
    m_actionBtnW = actionBtnWide;
    // (updateButtonVisuals uses m_actionBtnW differently per index — see below)

    // ---- Position text labels ----
    if (!m_fontLoaded) return;

    auto centerInRect = [](sf::Text* txt, float cx, float cy) {
        if (!txt) return;
        sf::FloatRect b = txt->getLocalBounds();
        txt->setOrigin(b.left + b.width * 0.5f, b.top + b.height * 0.5f);
        txt->setPosition(cx, cy);
    };
    auto leftAlign = [](sf::Text* txt, float lx, float ty) {
        if (!txt) return;
        sf::FloatRect b = txt->getLocalBounds();
        txt->setOrigin(b.left, b.top);
        txt->setPosition(lx, ty);
    };

    // Title / subtitle at top of left panel
    leftAlign(m_titleText,    m_leftPanelX + 20.f, m_leftPanelY + 20.f);
    leftAlign(m_subtitleText, m_leftPanelX + 20.f, m_leftPanelY + 58.f);

    // MODE label
    leftAlign(m_modeLabelText, m_leftPanelX + 20.f, m_leftPanelY + 110.f);

    // VALUE label
    leftAlign(m_valueLabelText, m_leftPanelX + 20.f, rowY - 22.f);

    // Footer at bottom of left panel
    leftAlign(m_footerText, m_leftPanelX + 10.f, m_leftPanelY + m_leftPanelH - 28.f);

    // Preview text centered in right panel
    centerInRect(m_previewText,
                 m_rightPanelX + m_rightPanelW * 0.5f,
                 m_rightPanelY + m_rightPanelH * 0.5f);

    // Mode button texts (centered in each button)
    for (int i = 0; i < 4; ++i)
        centerInRect(m_modeBtnText[i],
                     m_modeBtnX[i] + m_modeBtnW * 0.5f,
                     m_modeBtnY[i] + m_modeBtnH * 0.5f);

    // Insert button text
    centerInRect(m_actionBtnText[0],
                 m_actionBtnX + insertBtnW * 0.5f,
                 m_actionBtnY[0] + m_actionBtnH * 0.5f);

    // Wide action button texts
    float wideX   = m_leftPanelX + 20.f;
    float wideHalf = actionBtnWide * 0.5f;
    for (int i = 1; i < 5; ++i)
        centerInRect(m_actionBtnText[i],
                     wideX + wideHalf,
                     m_actionBtnY[i] + m_actionBtnH * 0.5f);

    // Rotation button texts
    for (int i = 0; i < 2; ++i)
        centerInRect(m_rotBtnText[i],
                     m_rotBtnX[i] + m_rotBtnW * 0.5f,
                     m_rotBtnY + m_rotBtnH * 0.5f);

    // Back button text
    centerInRect(m_backBtnText,
                 m_backBtnX + m_backBtnW * 0.5f,
                 m_backBtnY + m_backBtnH * 0.5f);

    // Input text (left-aligned inside text box)
    if (m_inputText) {
        sf::FloatRect b = m_inputText->getLocalBounds();
        m_inputText->setOrigin(b.left, b.top + b.height * 0.5f);
        m_inputText->setPosition(m_leftPanelX + 28.f, rowY + m_actionBtnH * 0.5f);
    }
}

// ---------------------------------------------------------------------------
// updateButtonVisuals
// ---------------------------------------------------------------------------
void SandboxScreen::updateButtonVisuals(int idx) {
    // Local geometry helpers
    const float insertBtnW   = 94.f;
    const float actionBtnWide = m_leftPanelW - 40.f;
    float rowY = m_leftPanelY + 308.f;

    if (idx >= 0 && idx <= 3) {
        // --- Mode buttons ---
        bool isActive = (static_cast<int>(m_activeMode) == idx);
        float progress = isActive ? 1.0f : m_hoverProgress[idx];
        bool  pressed  = m_isPressed[idx];
        drawPillButton(m_modeBtnBodyVA[idx], m_modeBtnOutlineVA[idx], m_modeBtnGlowVA[idx],
                       m_modeBtnX[idx], m_modeBtnY[idx],
                       m_modeBtnW, m_modeBtnH,
                       progress, pressed, true);

        // Active mode button: add a 3px white/gold indicator outline on top
        if (isActive) {
            sf::VertexArray tmp;
            UIProcedural::buildRoundedRectangleOutline(
                tmp,
                m_modeBtnX[idx], m_modeBtnY[idx],
                m_modeBtnW, m_modeBtnH,
                m_modeBtnH * 0.5f, 3.f,
                sf::Color(255, 240, 200, 240),
                sf::Color(255, 220, 100, 220),
                14);
            // Append the extra outline into the button's outline VA
            int oldCount = static_cast<int>(m_modeBtnOutlineVA[idx].getVertexCount());
            m_modeBtnOutlineVA[idx].resize(oldCount + tmp.getVertexCount());
            for (unsigned int v = 0; v < tmp.getVertexCount(); ++v)
                m_modeBtnOutlineVA[idx][oldCount + v] = tmp[v];
        }
    }
    else if (idx == 4) {
        // --- Insert button ---
        drawPillButton(m_actionBtnBodyVA[0], m_actionBtnOutlineVA[0], m_actionBtnGlowVA[0],
                       m_actionBtnX, m_actionBtnY[0],
                       insertBtnW, m_actionBtnH,
                       m_hoverProgress[4], m_isPressed[4], true);
    }
    else if (idx >= 5 && idx <= 8) {
        // --- Delete / Search / RandomGen / Clear buttons ---
        int ai = idx - 4;  // action array index 1..4
        float wideX = m_leftPanelX + 20.f;
        drawPillButton(m_actionBtnBodyVA[ai], m_actionBtnOutlineVA[ai], m_actionBtnGlowVA[ai],
                       wideX, m_actionBtnY[ai],
                       actionBtnWide, m_actionBtnH,
                       m_hoverProgress[idx], m_isPressed[idx], true);
    }
    else if (idx == 9) {
        // --- Back button ---
        drawPillButton(m_backBtnBodyVA, m_backBtnOutlineVA, m_backBtnGlowVA,
                       m_backBtnX, m_backBtnY,
                       m_backBtnW, m_backBtnH,
                       m_hoverProgress[9], m_isPressed[9], true);
    }
    else if (idx == 10 || idx == 11) {
        // --- Rotate Left (10) / Rotate Right (11) ---
        int ri = idx - 10;
        bool enabled = isRotateEnabled(ri == 0);
        drawPillButton(m_rotBtnBodyVA[ri], m_rotBtnOutlineVA[ri], m_rotBtnGlowVA[ri],
                       m_rotBtnX[ri], m_rotBtnY,
                       m_rotBtnW, m_rotBtnH,
                       enabled ? m_hoverProgress[idx] : 0.f,
                       enabled && m_isPressed[idx],
                       enabled);
        if (m_rotBtnText[ri]) {
            m_rotBtnText[ri]->setFillColor(enabled ? sf::Color::White : sf::Color(150, 155, 175));
        }
    }
}

// ---------------------------------------------------------------------------
// update
// ---------------------------------------------------------------------------
void SandboxScreen::update(float dt) {
    m_animator.update(dt, m_avlTree->getEventLog());

    for (int i = 0; i < 12; ++i) {
        float target = m_isHovered[i] ? 1.0f : 0.0f;
        float prev   = m_hoverProgress[i];
        m_hoverProgress[i] += (target - m_hoverProgress[i]) *
                               sbMin(dt * 10.0f, 1.0f);
        if (sbAbs(target - m_hoverProgress[i]) < 0.002f)
            m_hoverProgress[i] = target;

        if (m_hoverProgress[i] != prev)
            updateButtonVisuals(i);
    }
}

// ---------------------------------------------------------------------------
// handleEvent
// ---------------------------------------------------------------------------
void SandboxScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {

    // Helper to decode Mode constant to a string for logging
    auto modeName = [](int m) -> const char* {
        switch (m) {
        case Mode::BinaryTree: return "BinaryTree";
        case Mode::BST:        return "BST";
        case Mode::AVL:        return "AVL";
        case Mode::MaxHeap:    return "MaxHeap";
        default:               return "Unknown";
        }
    };

    const float insertBtnW    = 94.f;
    const float actionBtnWide = m_leftPanelW - 40.f;
    float rowY = m_leftPanelY + 308.f;

    // Pill hit-test helpers
    auto inModeBtnPill = [&](int i, float px, float py) -> bool {
        return UIProcedural::isPointInPill(px, py,
            m_modeBtnX[i], m_modeBtnY[i], m_modeBtnW, m_modeBtnH, m_modeBtnH * 0.5f);
    };
    auto inInsertPill = [&](float px, float py) -> bool {
        return UIProcedural::isPointInPill(px, py,
            m_actionBtnX, m_actionBtnY[0], insertBtnW, m_actionBtnH, m_actionBtnH * 0.5f);
    };
    auto inActionPill = [&](int ai, float px, float py) -> bool {
        float wideX = m_leftPanelX + 20.f;
        return UIProcedural::isPointInPill(px, py,
            wideX, m_actionBtnY[ai], actionBtnWide, m_actionBtnH, m_actionBtnH * 0.5f);
    };
    auto inBackPill = [&](float px, float py) -> bool {
        return UIProcedural::isPointInPill(px, py,
            m_backBtnX, m_backBtnY, m_backBtnW, m_backBtnH, m_backBtnH * 0.5f);
    };
    auto inRotPill = [&](int ri, float px, float py) -> bool {
        return UIProcedural::isPointInPill(px, py,
            m_rotBtnX[ri], m_rotBtnY, m_rotBtnW, m_rotBtnH, m_rotBtnH * 0.5f);
    };
    auto inTextBox = [&](float px, float py) -> bool {
        sf::FloatRect tb(m_leftPanelX + 20.f, rowY, 236.f, 48.f);
        return tb.contains(px, py);
    };

    // ---- Mouse Moved ----
    if (event.type == sf::Event::MouseMoved) {
        sf::Vector2f mp = window.mapPixelToCoords(
            sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
        m_lastMousePos = mp;

        for (int i = 0; i < 4; ++i)
            m_isHovered[i] = inModeBtnPill(i, mp.x, mp.y);
        m_isHovered[4] = inInsertPill(mp.x, mp.y);
        for (int i = 1; i < 5; ++i)
            m_isHovered[4 + i] = inActionPill(i, mp.x, mp.y);
        m_isHovered[9]  = inBackPill(mp.x, mp.y);
        m_isHovered[10] = isRotateEnabled(true)  && inRotPill(0, mp.x, mp.y);
        m_isHovered[11] = isRotateEnabled(false) && inRotPill(1, mp.x, mp.y);

        if (m_isPanning) {
            int dx = event.mouseMove.x - m_panStartMouse.x;
            int dy = event.mouseMove.y - m_panStartMouse.y;
            m_treeView.setCenter(
                m_panStartCenter.x - static_cast<float>(dx) * m_zoomFactor,
                m_panStartCenter.y - static_cast<float>(dy) * m_zoomFactor);
        } else if (m_activeMode == Mode::AVL) {
            sf::Vector2f wp = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y), m_treeView);
            m_hoveredNodeId = m_layout.hitTestNode(wp.x, wp.y);
        }
    }
    // ---- Mouse Wheel Zoom ----
    else if (event.type == sf::Event::MouseWheelScrolled) {
        if (event.mouseWheelScroll.delta > 0) m_zoomFactor *= 0.88f;
        else if (event.mouseWheelScroll.delta < 0) m_zoomFactor *= 1.14f;
        if (m_zoomFactor < 0.35f) m_zoomFactor = 0.35f;
        if (m_zoomFactor > 7.5f) m_zoomFactor = 7.5f;
        m_treeView.setSize(m_windowSize.x * m_zoomFactor, m_windowSize.y * m_zoomFactor);
    }
    // ---- Mouse Button Pressed ----
    else if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f mp = window.mapPixelToCoords(
                sf::Vector2i(event.mouseButton.x, event.mouseButton.y));

            // Click on text box
            if (inTextBox(mp.x, mp.y)) {
                m_inputFocused = true;
            } else {
                m_inputFocused = false;
            }

            for (int i = 0; i < 4; ++i)
                if (inModeBtnPill(i, mp.x, mp.y)) { m_isPressed[i] = true; updateButtonVisuals(i); }
            if (inInsertPill(mp.x, mp.y))          { m_isPressed[4] = true; updateButtonVisuals(4); }
            for (int i = 1; i < 5; ++i)
                if (inActionPill(i, mp.x, mp.y))   { m_isPressed[4+i] = true; updateButtonVisuals(4+i); }
            if (inBackPill(mp.x, mp.y))             { m_isPressed[9] = true; updateButtonVisuals(9); }
            if (inRotPill(0, mp.x, mp.y) && isRotateEnabled(true))  { m_isPressed[10] = true; updateButtonVisuals(10); }
            if (inRotPill(1, mp.x, mp.y) && isRotateEnabled(false)) { m_isPressed[11] = true; updateButtonVisuals(11); }

            if (mp.x >= m_rightPanelX && mp.x <= m_rightPanelX + m_rightPanelW &&
                mp.y >= m_rightPanelY && mp.y <= m_rightPanelY + m_rightPanelH) {
                sf::Vector2f wp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y), m_treeView);
                int hit = m_layout.hitTestNode(wp.x, wp.y);
                if (hit > 0) {
                    m_selectedNodeId = hit;
                    const NodeVisualLayout* nl = m_layout.findNodeById(hit);
                    if (nl != nullptr) {
                        m_statusBanner = "Selected Room [" + to_string(nl->key) + "] (ID #" + to_string(nl->id) +
                            ", BF=" + to_string(nl->balanceFactor) + ", sz=" + to_string(nl->size) + "). Click Rotate Left / Rotate Right.";
                    }
                    updateButtonVisuals(10);
                    updateButtonVisuals(11);
                } else {
                    m_selectedNodeId = 0;
                    updateButtonVisuals(10);
                    updateButtonVisuals(11);
                    m_isPanning = true;
                    m_panStartMouse = sf::Vector2i(event.mouseButton.x, event.mouseButton.y);
                    m_panStartCenter = m_treeView.getCenter();
                }
            }
        }
    }
    // ---- Mouse Button Released ----
    else if (event.type == sf::Event::MouseButtonReleased) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            m_isPanning = false;
            sf::Vector2f mp = window.mapPixelToCoords(
                sf::Vector2i(event.mouseButton.x, event.mouseButton.y));

            // Mode buttons
            for (int i = 0; i < 4; ++i) {
                if (m_isPressed[i] && inModeBtnPill(i, mp.x, mp.y)) {
                    m_activeMode = i;
                    cout << "[SandboxScreen] Mode set to " << modeName(m_activeMode) << endl;
                    for (int j = 0; j < 4; ++j) { m_isPressed[j] = false; updateButtonVisuals(j); }
                } else {
                    m_isPressed[i] = false;
                    updateButtonVisuals(i);
                }
            }

            // Insert
            if (m_isPressed[4]) {
                m_isPressed[4] = false;
                if (inInsertPill(mp.x, mp.y) && m_inputBuffer[0] != '\0') {
                    int val = atoi(m_inputBuffer);
                    if (m_activeMode == Mode::AVL) {
                        int snapLen = 0;
                        m_hasUndoSnapshot = m_saveManager.captureSnapshot(*m_avlTree, m_undoSnapshot, 2048, snapLen);
                        m_animator.capturePreOperationPositions(m_layout);
                        bool ok = m_avlTree->insert(val);
                        m_duplicateRejected = !ok;
                        if (!ok) {
                            m_statusBanner = "DUPLICATE REJECTED: Key " + to_string(val) + " already exists in the AVL tree!";
                        } else {
                            m_statusBanner = "Inserted " + to_string(val) + " | Rotation: " +
                                m_avlTree->rotationName(m_avlTree->getLastRotation());
                        }
                        refreshAvlLayout(true);
                    } else {
                        // TEAMMATE HOOK: BinaryTree / BST / MaxHeap Insert operation
                    }
                    m_inputBuffer[0] = '\0';
                    if (m_inputText) {
                        m_inputText->setString("enter number");
                        m_inputText->setFillColor(sf::Color(160, 180, 225, 180));
                        float iy = m_leftPanelY + 308.f;
                        sf::FloatRect b = m_inputText->getLocalBounds();
                        m_inputText->setOrigin(b.left, b.top + b.height * 0.5f);
                        m_inputText->setPosition(m_leftPanelX + 28.f, iy + m_actionBtnH * 0.5f);
                    }
                }
                updateButtonVisuals(4);
            }

            // Delete
            if (m_isPressed[5]) {
                m_isPressed[5] = false;
                if (inActionPill(1, mp.x, mp.y)) {
                    if (m_activeMode == Mode::AVL) {
                        int val = (m_inputBuffer[0] != '\0') ? atoi(m_inputBuffer) : 0;
                        if (m_inputBuffer[0] == '\0' && m_selectedNodeId > 0) {
                            const NodeVisualLayout* nl = m_layout.findNodeById(m_selectedNodeId);
                            if (nl != nullptr) val = nl->key;
                        }
                        int snapLen = 0;
                        m_hasUndoSnapshot = m_saveManager.captureSnapshot(*m_avlTree, m_undoSnapshot, 2048, snapLen);
                        m_animator.capturePreOperationPositions(m_layout);
                        bool removed = m_avlTree->remove(val);
                        m_duplicateRejected = false;
                        if (removed) {
                            m_statusBanner = "Removed key " + to_string(val) + " | Rotation: " +
                                m_avlTree->rotationName(m_avlTree->getLastRotation());
                        } else {
                            m_statusBanner = "Key " + to_string(val) + " not found in AVL tree — nothing removed.";
                        }
                        m_inputBuffer[0] = '\0';
                        refreshAvlLayout(true);
                    } else {
                        // TEAMMATE HOOK: BinaryTree / BST / MaxHeap Delete operation
                    }
                }
                updateButtonVisuals(5);
            }
            // Search
            if (m_isPressed[6]) {
                m_isPressed[6] = false;
                if (inActionPill(2, mp.x, mp.y)) {
                    if (m_activeMode == Mode::AVL && m_inputBuffer[0] != '\0') {
                        int val = atoi(m_inputBuffer);
                        m_avlTree->resetStepCount();
                        AVLNode* found = m_avlTree->search(val);
                        m_statusBanner = (found != nullptr)
                            ? ("Search(" + to_string(val) + "): FOUND at ID #" + to_string(found->id) + " in " + to_string(m_avlTree->getStepCount()) + " steps.")
                            : ("Search(" + to_string(val) + "): NOT FOUND (" + to_string(m_avlTree->getStepCount()) + " steps).");
                        m_animator.startOperationAnimation(m_layout, m_avlTree->getEventLog());
                    } else {
                        // TEAMMATE HOOK: BinaryTree / BST / MaxHeap Search operation
                    }
                }
                updateButtonVisuals(6);
            }
            // RandomGen
            if (m_isPressed[7]) {
                m_isPressed[7] = false;
                if (inActionPill(3, mp.x, mp.y)) {
                    if (m_activeMode == Mode::AVL) {
                        int snapLen = 0;
                        m_hasUndoSnapshot = m_saveManager.captureSnapshot(*m_avlTree, m_undoSnapshot, 2048, snapLen);
                        m_avlTree->clear();
                        for (int k = 0; k < 15; ++k) {
                            m_avlTree->insert(10 + (rand() % 90));
                        }
                        m_duplicateRejected = false;
                        m_statusBanner = "Generated random AVL tree (" + to_string(m_avlTree->getSize(m_avlTree->getRoot())) + " nodes). Press G for 200-node stress test!";
                        refreshAvlLayout(false);
                        fitAvlView();
                    } else {
                        // TEAMMATE HOOK: BinaryTree / BST / MaxHeap Random Generator
                    }
                }
                updateButtonVisuals(7);
            }
            // Clear
            if (m_isPressed[8]) {
                m_isPressed[8] = false;
                if (inActionPill(4, mp.x, mp.y)) {
                    if (m_activeMode == Mode::AVL) {
                        int snapLen = 0;
                        m_hasUndoSnapshot = m_saveManager.captureSnapshot(*m_avlTree, m_undoSnapshot, 2048, snapLen);
                        m_avlTree->clear();
                        m_duplicateRejected = false;
                        m_statusBanner = "Cleared AVL tree.";
                        refreshAvlLayout(false);
                    }
                    m_inputBuffer[0] = '\0';
                    if (m_inputText) {
                        m_inputText->setString("enter number");
                        m_inputText->setFillColor(sf::Color(160, 180, 225, 180));
                    }
                }
                updateButtonVisuals(8);
            }
            // Back
            if (m_isPressed[9]) {
                m_isPressed[9] = false;
                if (inBackPill(mp.x, mp.y))
                    m_returnToMenu = true;
                updateButtonVisuals(9);
            }
            // Rotate Left (10)
            if (m_isPressed[10]) {
                m_isPressed[10] = false;
                if (inRotPill(0, mp.x, mp.y))
                    triggerManualRotation(true);
                updateButtonVisuals(10);
            }
            // Rotate Right (11)
            if (m_isPressed[11]) {
                m_isPressed[11] = false;
                if (inRotPill(1, mp.x, mp.y))
                    triggerManualRotation(false);
                updateButtonVisuals(11);
            }
            updateButtonVisuals(10);
            updateButtonVisuals(11);
        }
    }
    // ---- Key Pressed ----
    else if (event.type == sf::Event::KeyPressed) {
        if (m_inputFocused) {
            sf::Keyboard::Key key = event.key.code;
            int len = strLenPlain(m_inputBuffer);

            // Digit or minus
            bool isDigit = (key >= sf::Keyboard::Num0 && key <= sf::Keyboard::Num9) ||
                           (key >= sf::Keyboard::Numpad0 && key <= sf::Keyboard::Numpad9);
            bool isMinus = (key == sf::Keyboard::Hyphen);

            if ((isDigit || isMinus) && len < 31) {
                char ch = '\0';
                if (key >= sf::Keyboard::Num0 && key <= sf::Keyboard::Num9)
                    ch = static_cast<char>('0' + (key - sf::Keyboard::Num0));
                else if (key >= sf::Keyboard::Numpad0 && key <= sf::Keyboard::Numpad9)
                    ch = static_cast<char>('0' + (key - sf::Keyboard::Numpad0));
                else if (isMinus && len == 0)
                    ch = '-';

                if (ch != '\0') {
                    m_inputBuffer[len]     = ch;
                    m_inputBuffer[len + 1] = '\0';
                    if (m_inputText) {
                        m_inputText->setString(m_inputBuffer);
                        m_inputText->setFillColor(sf::Color::White);
                        float iy = m_leftPanelY + 308.f;
                        sf::FloatRect b = m_inputText->getLocalBounds();
                        m_inputText->setOrigin(b.left, b.top + b.height * 0.5f);
                        m_inputText->setPosition(m_leftPanelX + 28.f, iy + m_actionBtnH * 0.5f);
                    }
                }
            }
            else if (key == sf::Keyboard::BackSpace && len > 0) {
                m_inputBuffer[len - 1] = '\0';
                if (m_inputText) {
                    if (m_inputBuffer[0] == '\0') {
                        m_inputText->setString("enter number");
                        m_inputText->setFillColor(sf::Color(160, 180, 225, 180));
                    } else {
                        m_inputText->setString(m_inputBuffer);
                        m_inputText->setFillColor(sf::Color::White);
                    }
                    float iy = m_leftPanelY + 308.f;
                    sf::FloatRect b = m_inputText->getLocalBounds();
                    m_inputText->setOrigin(b.left, b.top + b.height * 0.5f);
                    m_inputText->setPosition(m_leftPanelX + 28.f, iy + m_actionBtnH * 0.5f);
                }
            }
            else if (key == sf::Keyboard::Return) {
                if (m_inputBuffer[0] != '\0' && m_activeMode == Mode::AVL) {
                    int val = atoi(m_inputBuffer);
                    int snapLen = 0;
                    m_hasUndoSnapshot = m_saveManager.captureSnapshot(*m_avlTree, m_undoSnapshot, 2048, snapLen);
                    m_animator.capturePreOperationPositions(m_layout);
                    bool ok = m_avlTree->insert(val);
                    m_duplicateRejected = !ok;
                    m_statusBanner = ok
                        ? ("Inserted " + to_string(val) + " | Rotation: " + m_avlTree->rotationName(m_avlTree->getLastRotation()))
                        : ("DUPLICATE REJECTED: Key " + to_string(val) + " already exists!");
                    refreshAvlLayout(true);
                    m_inputBuffer[0] = '\0';
                    if (m_inputText) {
                        m_inputText->setString("enter number");
                        m_inputText->setFillColor(sf::Color(160, 180, 225, 180));
                    }
                }
            }
            else if (key == sf::Keyboard::Escape) {
                m_inputFocused = false;
            }
        }
        else {
            sf::Keyboard::Key key = event.key.code;
            if (key == sf::Keyboard::Escape) {
                m_returnToMenu = true;
            }
            else if (key == sf::Keyboard::F && m_activeMode == Mode::AVL) {
                fitAvlView();
            }
            else if (key == sf::Keyboard::Z && m_activeMode == Mode::AVL && m_hasUndoSnapshot) {
                if (m_saveManager.restoreSnapshot(*m_avlTree, m_undoSnapshot)) {
                    m_duplicateRejected = false;
                    m_statusBanner = "Undid last operation via snapshot.";
                    refreshAvlLayout(false);
                }
            }
            else if (key == sf::Keyboard::G && m_activeMode == Mode::AVL) {
                // 200-node tree generator for Section 9.2 GUI check (zoom, pan, fit at 60 fps)
                m_avlTree->clear();
                m_avlTree->setEventRecording(false);
                for (int i = 1; i <= 200; ++i) {
                    m_avlTree->insert(i * 5);
                }
                m_avlTree->setEventRecording(true);
                m_duplicateRejected = false;
                m_statusBanner = "Generated 200-node AVL tree (height=" + to_string(m_avlTree->getHeight(m_avlTree->getRoot())) +
                    ", valid=" + string(m_avlTree->isValid() ? "YES" : "NO") + "). Scroll to zoom, drag to pan, F to fit!";
                refreshAvlLayout(false);
                fitAvlView();
            }
            else if (key == sf::Keyboard::K && m_activeMode == Mode::AVL) {
                int k = (m_inputBuffer[0] != '\0') ? atoi(m_inputBuffer) : 1;
                AVLNode* res = m_avlTree->kth(k);
                m_statusBanner = (res != nullptr)
                    ? ("kth(" + to_string(k) + ") = key " + to_string(res->key) + " (ID #" + to_string(res->id) + ")")
                    : ("kth(" + to_string(k) + ") is out of range!");
                m_animator.startOperationAnimation(m_layout, m_avlTree->getEventLog());
            }
            else if (key == sf::Keyboard::R && m_activeMode == Mode::AVL) {
                int q = (m_inputBuffer[0] != '\0') ? atoi(m_inputBuffer) : 50;
                int r = m_avlTree->rank(q);
                m_statusBanner = "rank(" + to_string(q) + ") = " + to_string(r) + " keys <= " + to_string(q);
                m_animator.startOperationAnimation(m_layout, m_avlTree->getEventLog());
            }
            else if ((key == sf::Keyboard::L || key == sf::Keyboard::P) && m_activeMode == Mode::AVL && m_selectedNodeId > 0) {
                triggerManualRotation(key == sf::Keyboard::L);
            }
            else if (key == sf::Keyboard::Space && m_activeMode == Mode::AVL) {
                m_animator.togglePause();
            }
            else if (key == sf::Keyboard::Left && m_activeMode == Mode::AVL) {
                m_animator.stepBackward(m_avlTree->getEventLog());
            }
            else if (key == sf::Keyboard::Right && m_activeMode == Mode::AVL) {
                m_animator.stepForward(m_avlTree->getEventLog());
            }
        }
    }
}

// ---------------------------------------------------------------------------
// draw
// ---------------------------------------------------------------------------
void SandboxScreen::draw(sf::RenderWindow& window) {
    // Resize check
    sf::Vector2u curSize = window.getSize();
    if (sbAbs(static_cast<float>(curSize.x) - m_windowSize.x) > 1.0f ||
        sbAbs(static_cast<float>(curSize.y) - m_windowSize.y) > 1.0f) {
        updateLayout(static_cast<float>(curSize.x),
                     static_cast<float>(curSize.y));
    }

    // Background
    window.draw(m_solidBackground);
    if (m_hasBgTexture && m_bgSprite) {
        window.draw(*m_bgSprite);
        window.draw(m_tintRect);
    }

    // Panels
    window.draw(m_leftPanelGlowVA);
    window.draw(m_leftPanelBodyVA);
    window.draw(m_leftPanelOutlineVA);

    window.draw(m_rightPanelGlowVA);
    window.draw(m_rightPanelBodyVA);
    window.draw(m_rightPanelOutlineVA);

    // Grid lines
    for (int i = 0; i < 6; ++i)
        window.draw(m_gridLines[i]);

    // Mode buttons
    for (int i = 0; i < 4; ++i) {
        if (m_modeBtnGlowVA[i].getVertexCount() > 0)
            window.draw(m_modeBtnGlowVA[i]);
        window.draw(m_modeBtnBodyVA[i]);
        window.draw(m_modeBtnOutlineVA[i]);
    }

    // Text box
    if (m_inputFocused)
        window.draw(m_textBoxGlow);
    window.draw(m_textBox);

    // Action buttons (Insert + Delete/Search/RandomGen/Clear)
    for (int i = 0; i < 5; ++i) {
        if (m_actionBtnGlowVA[i].getVertexCount() > 0)
            window.draw(m_actionBtnGlowVA[i]);
        window.draw(m_actionBtnBodyVA[i]);
        window.draw(m_actionBtnOutlineVA[i]);
    }

    // Manual Rotation buttons (Rotate Left / Rotate Right)
    for (int i = 0; i < 2; ++i) {
        if (m_rotBtnGlowVA[i].getVertexCount() > 0)
            window.draw(m_rotBtnGlowVA[i]);
        window.draw(m_rotBtnBodyVA[i]);
        window.draw(m_rotBtnOutlineVA[i]);
    }

    // Back button
    if (m_backBtnGlowVA.getVertexCount() > 0)
        window.draw(m_backBtnGlowVA);
    window.draw(m_backBtnBodyVA);
    window.draw(m_backBtnOutlineVA);

    // Text labels
    if (m_fontLoaded) {
        if (m_titleText)      window.draw(*m_titleText);
        if (m_subtitleText)   window.draw(*m_subtitleText);
        if (m_modeLabelText)  window.draw(*m_modeLabelText);
        if (m_valueLabelText) window.draw(*m_valueLabelText);
        if (m_footerText)     window.draw(*m_footerText);
        if (m_activeMode != Mode::AVL && m_previewText) window.draw(*m_previewText);

        for (int i = 0; i < 4; ++i)
            if (m_modeBtnText[i]) window.draw(*m_modeBtnText[i]);
        for (int i = 0; i < 5; ++i)
            if (m_actionBtnText[i]) window.draw(*m_actionBtnText[i]);
        for (int i = 0; i < 2; ++i)
            if (m_rotBtnText[i]) window.draw(*m_rotBtnText[i]);
        if (m_backBtnText)    window.draw(*m_backBtnText);

        // Input text (placeholder or typed value)
        if (m_inputText)      window.draw(*m_inputText);
    }

    // Draw interactive AVL tree inside right panel when in AVL mode
    if (m_activeMode == Mode::AVL && m_fontLoaded) {
        window.setView(m_treeView);
        m_renderer.drawTree(window, m_font, m_layout, m_animator, nullptr,
            m_selectedNodeId, m_hoveredNodeId, false, 0, sf::Vector2f(0.f, 0.f));
        window.setView(window.getDefaultView());

        const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
        const sf::Font& body = (bodyFont != nullptr) ? *bodyFont : m_font;
        sf::Text statusTxt(m_statusBanner, body, GameFonts::scaleFont(12u));
        statusTxt.setFillColor(m_duplicateRejected ? sf::Color(255, 100, 100) : sf::Color(255, 225, 110));
        statusTxt.setPosition(m_rightPanelX + 16.f, m_rightPanelY + 14.f);
        window.draw(statusTxt);

        if (m_hoveredNodeId > 0) {
            const NodeVisualLayout* hov = m_layout.findNodeById(m_hoveredNodeId);
            m_renderer.drawHoverTooltip(window, m_font, hov, m_lastMousePos, m_windowSize);
        }
    }
}

// ---------------------------------------------------------------------------
// getNextScreen / resetNextScreen / onEnter
// ---------------------------------------------------------------------------
int SandboxScreen::getNextScreen() const {
    return m_returnToMenu ? ScreenID::MAIN_MENU : ScreenID::NONE;
}

void SandboxScreen::resetNextScreen() {
    m_returnToMenu = false;
}

void SandboxScreen::onEnter() {
    m_returnToMenu = false;
    m_inputFocused = false;
    m_inputBuffer[0] = '\0';

    for (int i = 0; i < 12; ++i) {
        m_hoverProgress[i] = 0.f;
        m_isHovered[i]     = false;
        m_isPressed[i]     = false;
    }

    // Restore placeholder in input text
    if (m_inputText) {
        m_inputText->setString("enter number");
        m_inputText->setFillColor(sf::Color(160, 180, 225, 180));
    }

    updateLayout(m_windowSize.x, m_windowSize.y);

    for (int i = 0; i < 12; ++i)
        updateButtonVisuals(i);
}
