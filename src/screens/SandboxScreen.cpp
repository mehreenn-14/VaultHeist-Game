#include "screens/SandboxScreen.h"
#include "engine/GameFonts.h"
#include "core/queue.h"
#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <string>

static int strLenPlain(const char* s)
{
    int n = 0;
    while (s[n] != '\0') n++;
    return n;
}

static void copySnapshotBuffer(char* dst, const char* src, int cap)
{
    if (!dst || !src || cap <= 0) return;
    int i = 0;
    while (i < cap - 1 && src[i] != '\0') {
        dst[i] = src[i];
        ++i;
    }
    dst[i] = '\0';
}

static bool parseStrictInt(const char* s, int& outVal)
{
    if (!s || s[0] == '\0') return false;
    int i = 0;
    while (s[i] == ' ' || s[i] == '\t') ++i;
    bool neg = false;
    if (s[i] == '-' || s[i] == '+') {
        neg = (s[i] == '-');
        ++i;
    }
    if (s[i] < '0' || s[i] > '9') return false;
    long long acc = 0;
    while (s[i] >= '0' && s[i] <= '9') {
        acc = acc * 10 + (s[i] - '0');
        if (!neg && acc > 2147483647LL) return false;
        if (neg && acc > 2147483648LL) return false;
        ++i;
    }
    while (s[i] == ' ' || s[i] == '\t') ++i;
    if (s[i] != '\0') return false;
    outVal = neg ? static_cast<int>(-acc) : static_cast<int>(acc);
    return true;
}

static bool parseRangeInts(const char* s, int& outLo, int& outHi)
{
    if (!s || s[0] == '\0') {
        outLo = 30;
        outHi = 70;
        return true;
    }
    // Check if there is a comma "lo,hi"
    int commaPos = -1;
    for (int i = 0; s[i] != '\0'; ++i) {
        if (s[i] == ',') {
            commaPos = i;
            break;
        }
    }
    if (commaPos < 0) {
        int center = 50;
        if (!parseStrictInt(s, center)) return false;
        outLo = center - 20;
        outHi = center + 20;
        return true;
    }
    char leftBuf[32];
    char rightBuf[32];
    int li = 0;
    for (int i = 0; i < commaPos && li < 31; ++i) leftBuf[li++] = s[i];
    leftBuf[li] = '\0';
    int ri = 0;
    for (int i = commaPos + 1; s[i] != '\0' && ri < 31; ++i) rightBuf[ri++] = s[i];
    rightBuf[ri] = '\0';

    if (!parseStrictInt(leftBuf, outLo) || !parseStrictInt(rightBuf, outHi))
        return false;
    return outLo <= outHi;
}

namespace {

    inline float sbAbs(float a) { return (a < 0.0f) ? -a : a; }

    inline bool fileExists(const std::string& path) {
        std::ifstream f(path.c_str());
        return f.good();
    }

    const int DOCK_INSERT       = 1;
    const int DOCK_DELETE       = 2;
    const int DOCK_SEARCH       = 3;
    const int DOCK_RANDOM       = 4;
    const int DOCK_CLEAR        = 5;
    const int DOCK_ROT_LEFT     = 6;
    const int DOCK_ROT_RIGHT    = 7;
    const int DOCK_UNDO         = 8;
    const int DOCK_FIT          = 9;
    const int DOCK_HEAP_BUILD   = 10;
    const int DOCK_HEAPIFY      = 11;
    const int DOCK_HEAP_EXTRACT = 12;
    const int DOCK_HEAP_SORT    = 13;
    const int DOCK_BT_MIRROR    = 14;
    const int DOCK_BT_TRAVERSE  = 15;
    const int DOCK_BT_METRICS   = 16;
    const int DOCK_BST_RANGE    = 17;
    const int DOCK_BST_MINMAX   = 18;
    const int DOCK_AVL_KTH      = 19;
    const int DOCK_AVL_RANK     = 20;
    const int DOCK_AVL_RANGE    = 21;
    const int DOCK_HEAP_SIFTUP  = 22;
    const int DOCK_BST_KTH      = 23;

    static const char* modeDisplayName(int m) {
        switch (m) {
        case Mode::BinaryTree: return "Binary Tree";
        case Mode::BST:        return "BST";
        case Mode::AVL:        return "AVL";
        case Mode::MaxHeap:    return "Max Heap";
        default:               return "Unknown";
        }
    }

    static void drawPill(sf::RenderWindow& window,
                         sf::VertexArray& vaGlow,
                         sf::VertexArray& vaBody,
                         sf::VertexArray& vaOutline,
                         float x, float y, float w, float h,
                         bool hovered, bool pressed, bool enabled,
                         bool activeAccent = false)
    {
        sf::Color normalL = activeAccent ? sf::Color(158, 72, 180) : sf::Color(92, 46, 132);
        sf::Color normalR = activeAccent ? sf::Color(225, 112, 210) : sf::Color(152, 68, 175);
        sf::Color hoverL  = sf::Color(178, 88, 204);
        sf::Color hoverR  = sf::Color(240, 128, 226);

        if (!enabled) {
            normalL = sf::Color(42, 46, 70, 150);
            normalR = sf::Color(34, 38, 60, 165);
            hoverL  = normalL;
            hoverR  = normalR;
        }

        sf::Color curL = (hovered && enabled) ? hoverL : normalL;
        sf::Color curR = (hovered && enabled) ? hoverR : normalR;

        if (pressed && enabled) {
            x += 1.5f;
            y += 1.5f;
            w -= 3.0f;
            h -= 3.0f;
        }

        float radius = h * 0.5f;

        if (hovered && enabled) {
            UIProcedural::buildRoundedRectangleOutline(
                vaGlow, x - 4.0f, y - 4.0f, w + 8.0f, h + 8.0f,
                radius + 4.0f, 4.5f,
                sf::Color(240, 140, 225, 78), sf::Color(255, 210, 100, 72), 12);
            window.draw(vaGlow);
        }

        UIProcedural::buildRoundedRectangle(vaBody, x, y, w, h, radius, curL, curR, 12);
        window.draw(vaBody);

        sf::Color outCol = !enabled
            ? sf::Color(125, 135, 168, 95)
            : (activeAccent ? sf::Color(255, 222, 105, 245)
                            : (hovered ? sf::Color(255, 240, 252, 245) : sf::Color(245, 168, 228, 185)));
        float outThick = (activeAccent || (hovered && enabled)) ? 2.4f : 1.5f;
        UIProcedural::buildRoundedRectangleOutline(vaOutline, x, y, w, h, radius, outThick, outCol, outCol, 12);
        window.draw(vaOutline);
    }

} 
SandboxScreen::SandboxScreen()
    : m_windowSize(static_cast<float>(GameFonts::UI_WINDOW_WIDTH), static_cast<float>(GameFonts::UI_WINDOW_HEIGHT)),
      m_bgSprite(nullptr), m_hasBgTexture(false),
      m_fontLoaded(false),
      m_topBarH(74.0f), m_bottomBarH(96.0f),
      m_canvasX(0.0f), m_canvasY(74.0f), m_canvasW(1600.0f), m_canvasH(730.0f),
      m_modeToggleX(240.0f), m_modeToggleY(15.0f), m_modeToggleW(255.0f), m_modeToggleH(44.0f),
      m_modeToggleHovered(false), m_modePanelOpen(false),
      m_modePopupX(240.0f), m_modePopupY(66.0f), m_modePopupW(255.0f), m_modePopupH(224.0f),
      m_modeBtnW(227.0f), m_modeBtnH(42.0f),
      m_backBtnX(1390.0f), m_backBtnY(15.0f), m_backBtnW(190.0f), m_backBtnH(44.0f),
      m_backBtnHovered(false), m_backBtnPressed(false),
      m_textBoxX(16.0f), m_textBoxY(816.0f), m_textBoxW(146.0f), m_textBoxH(42.0f),
      m_dockButtonCount(0),
      m_activeMode(Mode::AVL),
      m_btTraversalMode(0),
      m_inputFocused(false),
      m_returnToMenu(false),
      m_avlTree(new AVLTree()),
      m_hasUndoSnapshot(false),
      m_binaryTree(new BinaryTree()),
      m_hasBtUndoSnapshot(false),
      m_bstTree(new BST()),
      m_hasBstUndoSnapshot(false),
      m_maxHeap(new MaxHeap()),
      m_hasHeapUndoSnapshot(false),
      m_selectedHeapIndex(-1),
      m_hoveredHeapIndex(-1),
      m_zoomFactor(1.0f),
      m_isPanning(false),
      m_panStartMouse(0, 0),
      m_panStartCenter(800.0f, 360.0f),
      m_selectedNodeId(0),
      m_hoveredNodeId(0),
      m_lastMousePos(0.0f, 0.0f),
      m_duplicateRejected(false),
      m_statusBanner("AVL Sandbox ready - click a node to rotate, or click STRUCTURE to switch to Max Heap / BST / Binary Tree."),
      m_titleText(nullptr), m_previewText(nullptr), m_inputText(nullptr)
{
    for (int i = 0; i < 4; ++i) {
        m_modeBtnX[i] = 0.0f;
        m_modeBtnY[i] = 0.0f;
        m_modeBtnHovered[i] = false;
    }
    for (int i = 0; i < MAX_DOCK_BUTTONS; ++i) {
        m_dockButtons[i] = { 0, "", 0.f, 0.f, 0.f, 0.f, true, false, false };
    }
    m_inputBuffer[0] = '\0';
    m_undoSnapshot[0] = '\0';
    m_btUndoSnapshot[0] = '\0';
    m_bstUndoSnapshot[0] = '\0';
    m_heapUndoSnapshot[0] = '\0';

    m_solidBackground.setFillColor(sf::Color(10, 13, 28));
    m_tintRect.setFillColor(sf::Color(10, 13, 28, 185));

    // Seed initial AVL & BST sandbox trees
    int starterKeys[7] = { 50, 30, 70, 20, 40, 60, 80 };
    for (int i = 0; i < 7; ++i) {
        m_avlTree->insert(starterKeys[i]);
        m_bstTree->insert(starterKeys[i]);
    }
    // Seed initial BinaryTree sandbox (level-order complete tree)
    {
        TreeNode* nodes[7];
        for (int i = 0; i < 7; ++i) nodes[i] = new TreeNode(m_binaryTree->getNextId(), starterKeys[i]);
        for (int i = 0; i < 7; ++i) {
            int l = 2 * i + 1, r = 2 * i + 2;
            if (l < 7) { nodes[i]->left = nodes[l]; nodes[l]->parent = nodes[i]; }
            if (r < 7) { nodes[i]->right = nodes[r]; nodes[r]->parent = nodes[i]; }
        }
        m_binaryTree->setRoot(nodes[0]);
    }

    // Seed initial MaxHeap sandbox array
    int starterHeap[7] = { 42, 18, 65, 27, 90, 54, 12 };
    m_maxHeap->buildMaxHeap(starterHeap, 7);

    loadFont("");
    loadBackground("act3.jpg");
    updateLayout(m_windowSize.x, m_windowSize.y);
    refreshAvlLayout(false);
    refreshHeapLayout(false);
    fitActiveView();
}

SandboxScreen::~SandboxScreen() {
    destroyTexts();
    delete m_bgSprite;
    delete m_avlTree;
    delete m_binaryTree;
    delete m_bstTree;
    delete m_maxHeap;
}

void SandboxScreen::refreshAvlLayout(bool animate) {
    if (animate) {
        m_animator.capturePreOperationPositions(m_layout);
    }
    float cx = m_windowSize.x * 0.5f;
    float topY = 90.0f;
    m_layout.computeLayout(*m_avlTree, cx, topY, 64.0f, 88.0f);
    if (animate) {
        m_animator.startOperationAnimation(m_layout, m_avlTree->getEventLog());
    } else {
        m_animator.snapToTarget(m_layout);
    }
}

void SandboxScreen::refreshBinaryLayout(bool animate) {
    if (animate) {
        m_animator.capturePreOperationPositions(m_layout);
    }
    float cx = m_windowSize.x * 0.5f;
    float topY = 90.0f;
    m_layout.computeLayout(m_binaryTree->getRoot(), cx, topY, 64.0f, 88.0f);
    if (animate) {
        m_animator.startOperationAnimation(m_layout, m_binaryTree->getEventLog());
    } else {
        m_animator.snapToTarget(m_layout);
    }
}

void SandboxScreen::refreshBstLayout(bool animate) {
    if (animate) {
        m_animator.capturePreOperationPositions(m_layout);
    }
    float cx = m_windowSize.x * 0.5f;
    float topY = 90.0f;
    m_layout.computeLayout(m_bstTree->getRoot(), cx, topY, 64.0f, 88.0f);
    if (animate) {
        m_animator.startOperationAnimation(m_layout, m_bstTree->getEventLog());
    } else {
        m_animator.snapToTarget(m_layout);
    }
}

void SandboxScreen::fitAvlView() {
    float minX = 0.0f, maxX = 0.0f, minY = 0.0f, maxY = 0.0f;
    m_layout.getBounds(minX, maxX, minY, maxY);
    float treeW = (maxX - minX) + 140.0f;
    float treeH = (maxY - minY) + 140.0f;
    float scaleX = treeW / (m_canvasW > 200.0f ? m_canvasW : 1200.0f);
    float scaleY = treeH / (m_canvasH > 200.0f ? m_canvasH : 600.0f);
    float scale = (scaleX > scaleY) ? scaleX : scaleY;
    if (scale < 0.75f) scale = 0.75f;
    if (scale > 25.0f) scale = 25.0f;
    m_zoomFactor = scale;
    m_treeView.setSize(m_canvasW * m_zoomFactor, m_canvasH * m_zoomFactor);
    m_treeView.setCenter((minX + maxX) * 0.5f, (minY + maxY) * 0.5f);
}

void SandboxScreen::refreshHeapLayout(bool animate) {
    if (animate && m_maxHeap->getEventLog().getCount() > 0) {
        m_heapAnimator.startOperationAnimation(*m_maxHeap, m_maxHeap->getEventLog());
    } else {
        m_heapAnimator.snapToFinal(*m_maxHeap);
    }
    m_heapLayout.computeLayout(
        m_heapAnimator.getDisplayValues(),
        m_heapAnimator.getDisplayTotalSize(),
        m_heapAnimator.getDisplayHeapSize(),
        m_windowSize.x * 0.5f, 95.0f, m_canvasW * 0.72f);
}

void SandboxScreen::fitHeapView() {
    float minX = 0.0f, maxX = 0.0f, minY = 0.0f, maxY = 0.0f;
    m_heapLayout.getBounds(minX, maxX, minY, maxY);
    float heapW = (maxX - minX) + 150.0f;
    float heapH = (maxY - minY) + 140.0f;
    float scaleX = heapW / (m_canvasW > 200.0f ? m_canvasW : 1200.0f);
    float scaleY = heapH / (m_canvasH > 200.0f ? m_canvasH : 600.0f);
    float scale = (scaleX > scaleY) ? scaleX : scaleY;
    if (scale < 0.75f) scale = 0.75f;
    if (scale > 25.0f) scale = 25.0f;
    m_zoomFactor = scale;
    m_treeView.setSize(m_canvasW * m_zoomFactor, m_canvasH * m_zoomFactor);
    m_treeView.setCenter((minX + maxX) * 0.5f, (minY + maxY) * 0.5f);
}

void SandboxScreen::fitActiveView() {
    if (m_activeMode == Mode::MaxHeap) {
        fitHeapView();
    } else {
        fitAvlView();
    }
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
    char tempSnap[SB_SNAPSHOT_CAPACITY];
    int snapLen = 0;
    bool snapOk = m_saveManager.captureSnapshot(*m_avlTree, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen);
    m_animator.capturePreOperationPositions(m_layout);
    if (m_avlTree->rotateAtNode(m_selectedNodeId, leftDir)) {
        if (snapOk) {
            copySnapshotBuffer(m_undoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
            m_hasUndoSnapshot = true;
        }
        m_duplicateRejected = false;
        m_statusBanner = std::string("Manual Rotate ") + (leftDir ? "Left" : "Right") + " executed.";
        refreshAvlLayout(true);
        rebuildDockButtons();
    }
}

void SandboxScreen::switchMode(int newMode) {
    m_activeMode = newMode;
    m_modePanelOpen = false;
    m_duplicateRejected = false;
    m_selectedNodeId = 0;
    m_hoveredNodeId = 0;
    m_selectedHeapIndex = -1;
    m_hoveredHeapIndex = -1;
    m_isPanning = false;

    if (m_activeMode == Mode::AVL) {
        m_statusBanner = "AVL Sandbox: Click a node to rotate, insert/delete/search, k-th/rank/range, or press [G] for 200-node stress test.";
        refreshAvlLayout(false);
        fitAvlView();
    } else if (m_activeMode == Mode::MaxHeap) {
        m_statusBanner = "Max Heap Sandbox: Synchronised Tree + Array View! Click 2 active nodes/cells to swap, or use bottom controls.";
        refreshHeapLayout(false);
        fitHeapView();
    } else if (m_activeMode == Mode::BinaryTree) {
        m_statusBanner = "Binary Tree Sandbox: Insert (level-order), Traverse (cycles Pre/In/Post/Level), Mirror, Height/Diameter, Random, or Undo!";
        refreshBinaryLayout(false);
        fitAvlView();
    } else if (m_activeMode == Mode::BST) {
        m_statusBanner = "BST Sandbox: Insert (no duplicates), Delete, Search, Range [lo,hi], Min/Max, k-th, Random, or Undo!";
        refreshBstLayout(false);
        fitAvlView();
    }
    updateInputTextDisplay();
    rebuildDockButtons();
}

void SandboxScreen::updateInputTextDisplay() {
    if (!m_inputText) return;
    if (m_inputBuffer[0] == '\0') {
        const char* placeholder = (m_activeMode == Mode::BST || m_activeMode == Mode::AVL)
            ? "key or lo,hi"
            : "enter number";
        m_inputText->setString(placeholder);
        m_inputText->setFillColor(sf::Color(160, 180, 225, 180));
    } else {
        m_inputText->setString(m_inputBuffer);
        m_inputText->setFillColor(sf::Color::White);
    }
    sf::FloatRect b = m_inputText->getLocalBounds();
    m_inputText->setOrigin(b.left, b.top + b.height * 0.5f);
    m_inputText->setPosition(m_textBoxX + 10.0f, m_textBoxY + m_textBoxH * 0.5f);
}

void SandboxScreen::destroyTexts() {
    delete m_titleText;   m_titleText   = nullptr;
    delete m_previewText; m_previewText = nullptr;
    delete m_inputText;   m_inputText   = nullptr;
}

bool SandboxScreen::loadFont(const std::string& fontPath) {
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
        std::cerr << "[SandboxScreen] Warning: no font could be loaded." << std::endl;
        return false;
    }

    destroyTexts();

    const sf::Font* subFontPtr = GameFonts::manlineSlabsFont();
    const sf::Font& body = (subFontPtr != nullptr) ? *subFontPtr : m_font;

    m_titleText = new sf::Text("SANDBOX", m_font, GameFonts::scaleFont(24u));
    m_titleText->setFillColor(sf::Color(250, 156, 223));
    m_titleText->setStyle(sf::Text::Bold);

    m_previewText = new sf::Text("STRUCTURE PREVIEW -- MODEL HOOKUP PENDING", body, GameFonts::scaleFont(16u));
    m_previewText->setFillColor(sf::Color(180, 198, 238, 175));

    m_inputText = new sf::Text("key or lo,hi", body, GameFonts::scaleFont(12u));
    m_inputText->setFillColor(sf::Color(160, 180, 225, 180));

    updateLayout(m_windowSize.x, m_windowSize.y);
    return true;
}

bool SandboxScreen::loadBackground(const std::string& texturePath) {
    std::string candidates[6] = {
        texturePath,
        "assets/Backgrounds/" + texturePath,
        "../assets/Backgrounds/" + texturePath,
        "../../assets/Backgrounds/" + texturePath,
        "act3.jpg",
        "assets/Backgrounds/act3.jpg"
    };
    for (int i = 0; i < 6; ++i) {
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
    m_hasBgTexture = false;
    return false;
}

void SandboxScreen::rebuildDockButtons() {
    m_dockButtonCount = 0;

    auto addBtn = [&](int id, const char* lbl, bool en) {
        if (m_dockButtonCount >= MAX_DOCK_BUTTONS) return;
        DockButton& b = m_dockButtons[m_dockButtonCount++];
        b.id = id;
        b.label = lbl;
        b.enabled = en;
        b.hovered = false;
        b.pressed = false;
    };

    if (m_activeMode == Mode::MaxHeap) {
        addBtn(DOCK_INSERT,       "Insert",      true);
        addBtn(DOCK_HEAP_BUILD,   "Build Heap",  m_maxHeap->getHeapSize() > 0 && !m_maxHeap->isMaxHeap());
        addBtn(DOCK_HEAPIFY,      "Sift Down",   m_maxHeap->getHeapSize() > 0);
        addBtn(DOCK_HEAP_SIFTUP,  "Sift Up",     m_maxHeap->getHeapSize() > 0);
        addBtn(DOCK_HEAP_EXTRACT, "Extract Max", m_maxHeap->getHeapSize() > 0);
        addBtn(DOCK_HEAP_SORT,    "Heap Sort",   m_maxHeap->getTotalSize() > 0);
        addBtn(DOCK_RANDOM,       "Random",      true);
        addBtn(DOCK_CLEAR,        "Clear",       true);
        addBtn(DOCK_UNDO,         "Undo",        m_hasHeapUndoSnapshot);
        addBtn(DOCK_FIT,          "Fit",         true);
    } else if (m_activeMode == Mode::AVL) {
        addBtn(DOCK_INSERT,    "Insert",    true);
        addBtn(DOCK_DELETE,    "Delete",    true);
        addBtn(DOCK_SEARCH,    "Search",    true);
        addBtn(DOCK_ROT_LEFT,  "Rot Left",  isRotateEnabled(true));
        addBtn(DOCK_ROT_RIGHT, "Rot Right", isRotateEnabled(false));
        addBtn(DOCK_AVL_KTH,   "k-th",      m_avlTree->getRoot() != nullptr);
        addBtn(DOCK_AVL_RANK,  "Rank",      m_avlTree->getRoot() != nullptr);
        addBtn(DOCK_AVL_RANGE, "Range",     m_avlTree->getRoot() != nullptr);
        addBtn(DOCK_RANDOM,    "Random",    true);
        addBtn(DOCK_CLEAR,     "Clear",     true);
        addBtn(DOCK_UNDO,      "Undo",      m_hasUndoSnapshot);
        addBtn(DOCK_FIT,       "Fit",       true);
    } else if (m_activeMode == Mode::BinaryTree) {
        const char* travLabels[4] = { "Trav: Pre", "Trav: In", "Trav: Post", "Trav: Lvl" };
        addBtn(DOCK_INSERT,      "Insert",   true);
        addBtn(DOCK_BT_TRAVERSE, travLabels[m_btTraversalMode & 3], m_binaryTree->getRoot() != nullptr);
        addBtn(DOCK_BT_MIRROR,   "Mirror",   m_binaryTree->getRoot() != nullptr);
        addBtn(DOCK_BT_METRICS,  "H / Diam", m_binaryTree->getRoot() != nullptr);
        addBtn(DOCK_RANDOM,      "Random",   true);
        addBtn(DOCK_CLEAR,       "Clear",    true);
        addBtn(DOCK_UNDO,        "Undo",     m_hasBtUndoSnapshot);
        addBtn(DOCK_FIT,         "Fit",      true);
    } else if (m_activeMode == Mode::BST) {
        addBtn(DOCK_INSERT,     "Insert",   true);
        addBtn(DOCK_DELETE,     "Delete",   true);
        addBtn(DOCK_SEARCH,     "Search",   true);
        addBtn(DOCK_BST_RANGE,  "Range",    m_bstTree->getRoot() != nullptr);
        addBtn(DOCK_BST_MINMAX, "Min/Max",  m_bstTree->getRoot() != nullptr);
        addBtn(DOCK_BST_KTH,    "k-th",     m_bstTree->getRoot() != nullptr);
        addBtn(DOCK_RANDOM,     "Random",   true);
        addBtn(DOCK_CLEAR,      "Clear",    true);
        addBtn(DOCK_UNDO,       "Undo",     m_hasBstUndoSnapshot);
        addBtn(DOCK_FIT,        "Fit",      true);
    }

    // Lay out bottom dock buttons cleanly to the right of the input box
    float startX = m_textBoxX + m_textBoxW + 12.0f;
    float availW = m_windowSize.x - startX - 16.0f;
    float gap = 8.0f;
    float btnW = (m_dockButtonCount > 0)
        ? ((availW - gap * static_cast<float>(m_dockButtonCount - 1)) / static_cast<float>(m_dockButtonCount))
        : 120.0f;
    if (btnW > 142.0f) btnW = 142.0f;
    if (btnW < 68.0f)  btnW = 68.0f;
    float btnH = 42.0f;
    float btnY = m_textBoxY;

    for (int i = 0; i < m_dockButtonCount; ++i) {
        m_dockButtons[i].x = startX + static_cast<float>(i) * (btnW + gap);
        m_dockButtons[i].y = btnY;
        m_dockButtons[i].w = btnW;
        m_dockButtons[i].h = btnH;
    }
}

void SandboxScreen::updateLayout(float winW, float winH) {
    m_windowSize = sf::Vector2f(winW, winH);

    m_solidBackground.setSize(sf::Vector2f(winW, winH));
    m_solidBackground.setPosition(0.0f, 0.0f);
    m_tintRect.setSize(sf::Vector2f(winW, winH));
    m_tintRect.setPosition(0.0f, 0.0f);

    if (m_hasBgTexture && m_bgSprite) {
        sf::Vector2u texSize = m_bgTexture.getSize();
        if (texSize.x > 0 && texSize.y > 0) {
            m_bgSprite->setScale(
                winW / static_cast<float>(texSize.x),
                winH / static_cast<float>(texSize.y));
        }
    }

    // Top bar & Bottom control dock (full-width canvas in between — NO side panel!)
    m_topBarH = 74.0f;
    m_bottomBarH = 96.0f;

    m_canvasX = 0.0f;
    m_canvasY = m_topBarH;
    m_canvasW = winW;
    m_canvasH = winH - m_topBarH - m_bottomBarH;
    if (m_canvasH < 200.0f) m_canvasH = 200.0f;

    // Clipped full-width canvas viewport so zooming never bleeds over top/bottom panels
    m_treeView.setViewport(sf::FloatRect(
        0.0f,
        m_canvasY / winH,
        1.0f,
        m_canvasH / winH));
    m_treeView.setSize(m_canvasW * m_zoomFactor, m_canvasH * m_zoomFactor);

    // Top bar elements
    m_modeToggleW = 264.0f;
    m_modeToggleH = 44.0f;
    m_modeToggleX = 215.0f;
    m_modeToggleY = (m_topBarH - m_modeToggleH) * 0.5f;

    m_backBtnW = 186.0f;
    m_backBtnH = 44.0f;
    m_backBtnX = winW - m_backBtnW - 18.0f;
    m_backBtnY = (m_topBarH - m_backBtnH) * 0.5f;

    // Structure Picker popup panel below toggle button
    m_modePopupW = m_modeToggleW;
    m_modeBtnW = m_modePopupW - 24.0f;
    m_modeBtnH = 42.0f;
    float modeGap = 10.0f;
    m_modePopupH = 24.0f + 4.0f * m_modeBtnH + 3.0f * modeGap;
    m_modePopupX = m_modeToggleX;
    m_modePopupY = m_topBarH + 6.0f;

    for (int i = 0; i < 4; ++i) {
        m_modeBtnX[i] = m_modePopupX + 12.0f;
        m_modeBtnY[i] = m_modePopupY + 12.0f + static_cast<float>(i) * (m_modeBtnH + modeGap);
    }

    UIProcedural::buildRoundedRectangleOutline(
        m_popupGlowVA, m_modePopupX - 5.0f, m_modePopupY - 5.0f,
        m_modePopupW + 10.0f, m_modePopupH + 10.0f, 20.0f, 5.0f,
        sf::Color(250, 156, 223, 55), sf::Color(140, 66, 157, 45), 12);
    UIProcedural::buildRoundedRectangle(
        m_popupBodyVA, m_modePopupX, m_modePopupY,
        m_modePopupW, m_modePopupH, 16.0f,
        sf::Color(16, 20, 44, 246), sf::Color(24, 28, 58, 246), 12);
    UIProcedural::buildRoundedRectangleOutline(
        m_popupOutlineVA, m_modePopupX, m_modePopupY,
        m_modePopupW, m_modePopupH, 16.0f, 2.0f,
        sf::Color(250, 156, 223, 225), sf::Color(245, 200, 90, 210), 12);

    // Bottom dock input box
    m_textBoxX = 18.0f;
    m_textBoxY = winH - m_bottomBarH + 14.0f;
    m_textBoxW = 148.0f;
    m_textBoxH = 42.0f;

    m_textBox.setSize(sf::Vector2f(m_textBoxW, m_textBoxH));
    m_textBox.setPosition(m_textBoxX, m_textBoxY);
    m_textBox.setFillColor(sf::Color(24, 30, 56, 220));
    m_textBox.setOutlineThickness(2.0f);
    m_textBox.setOutlineColor(sf::Color(250, 156, 223, 185));

    m_textBoxGlow.setSize(sf::Vector2f(m_textBoxW + 8.0f, m_textBoxH + 8.0f));
    m_textBoxGlow.setPosition(m_textBoxX - 4.0f, m_textBoxY - 4.0f);
    m_textBoxGlow.setFillColor(sf::Color::Transparent);
    m_textBoxGlow.setOutlineThickness(3.5f);
    m_textBoxGlow.setOutlineColor(sf::Color(250, 156, 223, 110));

    rebuildDockButtons();

    if (!m_fontLoaded) return;

    if (m_titleText) {
        sf::FloatRect tb = m_titleText->getLocalBounds();
        m_titleText->setOrigin(tb.left, tb.top + tb.height * 0.5f);
        m_titleText->setPosition(22.0f, m_topBarH * 0.5f);
    }
    if (m_previewText) {
        sf::FloatRect pb = m_previewText->getLocalBounds();
        m_previewText->setOrigin(pb.left + pb.width * 0.5f, pb.top + pb.height * 0.5f);
        m_previewText->setPosition(winW * 0.5f, m_canvasY + m_canvasH * 0.5f);
    }
    updateInputTextDisplay();
}

void SandboxScreen::executeDockButton(int btnId) {
    char tempSnap[SB_SNAPSHOT_CAPACITY];
    int snapLen = 0;

    if (m_activeMode == Mode::AVL) {
        if (btnId == DOCK_INSERT) {
            int val = 0;
            if (!parseStrictInt(m_inputBuffer, val)) {
                m_statusBanner = "Type a valid integer in the bottom-left box first, then click Insert.";
                return;
            }
            bool snapOk = m_saveManager.captureSnapshot(*m_avlTree, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen);
            m_animator.capturePreOperationPositions(m_layout);
            bool ok = m_avlTree->insert(val);
            if (ok && snapOk) {
                copySnapshotBuffer(m_undoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasUndoSnapshot = true;
            }
            m_duplicateRejected = !ok;
            m_statusBanner = ok
                ? ("Inserted " + std::to_string(val) + " | Rotation: " + m_avlTree->rotationName(m_avlTree->getLastRotation()))
                : ("DUPLICATE REJECTED: Key " + std::to_string(val) + " already exists in the AVL tree!");
            refreshAvlLayout(true);
            m_inputBuffer[0] = '\0';
            updateInputTextDisplay();
        }
        else if (btnId == DOCK_DELETE) {
            int val = 0;
            if (m_inputBuffer[0] != '\0') {
                if (!parseStrictInt(m_inputBuffer, val)) {
                    m_statusBanner = "Invalid integer format — enter a valid integer key to delete.";
                    return;
                }
            } else if (m_selectedNodeId > 0) {
                const NodeVisualLayout* nl = m_layout.findNodeById(m_selectedNodeId);
                if (nl == nullptr) {
                    m_selectedNodeId = 0;
                    m_statusBanner = "Selected node no longer exists; enter a key or select a node.";
                    rebuildDockButtons();
                    return;
                }
                val = nl->key;
            } else {
                m_statusBanner = "Type a key or click a node first, then click Delete.";
                return;
            }
            bool snapOk = m_saveManager.captureSnapshot(*m_avlTree, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen);
            m_animator.capturePreOperationPositions(m_layout);
            bool removed = m_avlTree->remove(val);
            if (removed && snapOk) {
                copySnapshotBuffer(m_undoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasUndoSnapshot = true;
            }
            m_selectedNodeId = 0;
            m_duplicateRejected = false;
            m_statusBanner = removed
                ? ("Removed key " + std::to_string(val) + " | Rotation: " + m_avlTree->rotationName(m_avlTree->getLastRotation()))
                : ("Key " + std::to_string(val) + " not found in AVL tree.");
            m_inputBuffer[0] = '\0';
            updateInputTextDisplay();
            refreshAvlLayout(true);
        }
        else if (btnId == DOCK_SEARCH) {
            int val = 0;
            if (!parseStrictInt(m_inputBuffer, val)) {
                m_statusBanner = "Type a valid integer key to search first.";
                return;
            }
            m_avlTree->resetStepCount();
            AVLNode* found = m_avlTree->search(val);
            m_statusBanner = (found != nullptr)
                ? ("Search(" + std::to_string(val) + "): FOUND at ID #" + std::to_string(found->id) + " in " + std::to_string(m_avlTree->getStepCount()) + " steps.")
                : ("Search(" + std::to_string(val) + "): NOT FOUND (" + std::to_string(m_avlTree->getStepCount()) + " steps).");
            m_animator.startOperationAnimation(m_layout, m_avlTree->getEventLog());
        }
        else if (btnId == DOCK_AVL_KTH) {
            int k = 1;
            if (m_inputBuffer[0] != '\0' && !parseStrictInt(m_inputBuffer, k)) {
                m_statusBanner = "Enter a valid 1-based index k for k-th order statistic.";
                return;
            }
            AVLNode* res = m_avlTree->kth(k);
            m_statusBanner = (res != nullptr)
                ? ("kth(" + std::to_string(k) + ") = key " + std::to_string(res->key) + " (ID #" + std::to_string(res->id) + ")")
                : ("kth(" + std::to_string(k) + ") is out of range [1.." + std::to_string(m_avlTree->getSize(m_avlTree->getRoot())) + "]!");
            m_animator.startOperationAnimation(m_layout, m_avlTree->getEventLog());
        }
        else if (btnId == DOCK_AVL_RANK) {
            int q = 50;
            if (m_inputBuffer[0] != '\0') {
                if (!parseStrictInt(m_inputBuffer, q)) {
                    m_statusBanner = "Enter a valid integer key x for rank(x).";
                    return;
                }
            } else if (m_selectedNodeId > 0) {
                const NodeVisualLayout* nl = m_layout.findNodeById(m_selectedNodeId);
                if (nl) q = nl->key;
            }
            int r = m_avlTree->rank(q);
            m_statusBanner = "rank(" + std::to_string(q) + ") = " + std::to_string(r) + " keys <= " + std::to_string(q);
            m_animator.startOperationAnimation(m_layout, m_avlTree->getEventLog());
        }
        else if (btnId == DOCK_AVL_RANGE) {
            int lo = 30, hi = 70;
            if (!parseRangeInts(m_inputBuffer, lo, hi)) {
                m_statusBanner = "Invalid range! Enter 'lo,hi' (with lo <= hi) or a center integer.";
                return;
            }
            int cnt = m_avlTree->countInRange(lo, hi);
            m_statusBanner = "AVL countInRange([" + std::to_string(lo) + ", " + std::to_string(hi) + "]) = " + std::to_string(cnt) + " keys (O(log n) rank difference).";
            m_animator.startOperationAnimation(m_layout, m_avlTree->getEventLog());
        }
        else if (btnId == DOCK_RANDOM) {
            if (m_saveManager.captureSnapshot(*m_avlTree, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                copySnapshotBuffer(m_undoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasUndoSnapshot = true;
            }
            m_avlTree->clear();
            m_selectedNodeId = 0;
            for (int k = 0; k < 15; ++k) m_avlTree->insert(10 + (std::rand() % 90));
            m_duplicateRejected = false;
            m_statusBanner = "Generated random AVL tree (" + std::to_string(m_avlTree->getSize(m_avlTree->getRoot())) + " nodes). Press [G] for 200-node test.";
            refreshAvlLayout(false);
            fitAvlView();
        }
        else if (btnId == DOCK_CLEAR) {
            if (m_avlTree->getRoot() != nullptr &&
                m_saveManager.captureSnapshot(*m_avlTree, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                copySnapshotBuffer(m_undoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasUndoSnapshot = true;
            }
            m_avlTree->clear();
            m_selectedNodeId = 0;
            m_duplicateRejected = false;
            m_statusBanner = "Cleared AVL tree.";
            refreshAvlLayout(false);
        }
        else if (btnId == DOCK_ROT_LEFT)  { triggerManualRotation(true); }
        else if (btnId == DOCK_ROT_RIGHT) { triggerManualRotation(false); }
        else if (btnId == DOCK_UNDO && m_hasUndoSnapshot) {
            if (m_saveManager.restoreSnapshotUnchecked(*m_avlTree, m_undoSnapshot)) {
                m_selectedNodeId = 0;
                m_duplicateRejected = false;
                m_statusBanner = "Undid last AVL operation via snapshot.";
                refreshAvlLayout(false);
            }
        }
        else if (btnId == DOCK_FIT) { fitAvlView(); }
    }
    else if (m_activeMode == Mode::MaxHeap) {
        if (btnId == DOCK_INSERT) {
            int val = 0;
            if (!parseStrictInt(m_inputBuffer, val)) {
                m_statusBanner = "Type a valid integer in the bottom-left box, then click Insert.";
                return;
            }
            bool snapOk = m_saveManager.captureHeapSnapshot(*m_maxHeap, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen);
            m_heapAnimator.capturePreOperationState(*m_maxHeap);
            if (!m_maxHeap->insert(val)) {
                m_statusBanner = "Max Heap is full (capacity reached) — cannot insert.";
                return;
            }
            if (snapOk) {
                copySnapshotBuffer(m_heapUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasHeapUndoSnapshot = true;
            }
            m_selectedHeapIndex = -1;
            m_statusBanner = "Inserted " + std::to_string(val) + " into Max Heap (active size = " + std::to_string(m_maxHeap->getHeapSize()) + ").";
            m_inputBuffer[0] = '\0';
            updateInputTextDisplay();
            refreshHeapLayout(true);
        }
        else if (btnId == DOCK_HEAP_BUILD) {
            if (m_saveManager.captureHeapSnapshot(*m_maxHeap, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                copySnapshotBuffer(m_heapUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasHeapUndoSnapshot = true;
            }
            m_heapAnimator.capturePreOperationState(*m_maxHeap);
            int prevSwaps = m_maxHeap->getSwapCount();
            m_maxHeap->buildMaxHeap();
            m_statusBanner = "Bottom-up Build Max Heap finished (" + std::to_string(m_maxHeap->getSwapCount() - prevSwaps) + " swaps).";
            m_selectedHeapIndex = -1;
            refreshHeapLayout(true);
        }
        else if (btnId == DOCK_HEAPIFY) {
            if (m_maxHeap->getHeapSize() <= 0) return;
            int idx = (m_selectedHeapIndex >= 0 && m_selectedHeapIndex < m_maxHeap->getHeapSize())
                ? m_selectedHeapIndex : m_maxHeap->findFirstViolation();
            if (idx < 0) idx = 0;
            if (m_saveManager.captureHeapSnapshot(*m_maxHeap, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                copySnapshotBuffer(m_heapUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasHeapUndoSnapshot = true;
            }
            m_heapAnimator.capturePreOperationState(*m_maxHeap);
            m_maxHeap->heapify(idx);
            m_statusBanner = "Sift Down (heapify) at index [" + std::to_string(idx) + "] (valid=" + std::string(m_maxHeap->isMaxHeap() ? "YES" : "NO") + ").";
            m_selectedHeapIndex = -1;
            refreshHeapLayout(true);
        }
        else if (btnId == DOCK_HEAP_SIFTUP) {
            if (m_maxHeap->getHeapSize() <= 0) return;
            int idx = (m_selectedHeapIndex >= 0 && m_selectedHeapIndex < m_maxHeap->getHeapSize())
                ? m_selectedHeapIndex : (m_maxHeap->getHeapSize() - 1);
            if (m_saveManager.captureHeapSnapshot(*m_maxHeap, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                copySnapshotBuffer(m_heapUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasHeapUndoSnapshot = true;
            }
            m_heapAnimator.capturePreOperationState(*m_maxHeap);
            m_maxHeap->siftUpWithEvents(idx);
            m_statusBanner = "Sift Up executed from index [" + std::to_string(idx) + "] (valid=" + std::string(m_maxHeap->isMaxHeap() ? "YES" : "NO") + ").";
            m_selectedHeapIndex = -1;
            refreshHeapLayout(true);
        }
        else if (btnId == DOCK_HEAP_EXTRACT) {
            if (m_maxHeap->getHeapSize() <= 0) {
                m_statusBanner = "Active heap is empty — nothing to extract.";
                return;
            }
            bool snapOk = m_saveManager.captureHeapSnapshot(*m_maxHeap, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen);
            m_heapAnimator.capturePreOperationState(*m_maxHeap);
            int maxVal = 0;
            if (!m_maxHeap->extractMax(maxVal)) {
                m_statusBanner = "Active heap is empty — nothing to extract.";
                return;
            }
            if (snapOk) {
                copySnapshotBuffer(m_heapUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasHeapUndoSnapshot = true;
            }
            m_statusBanner = "Extracted MAX = " + std::to_string(maxVal) + " -> Sorted Region (active=" +
                std::to_string(m_maxHeap->getHeapSize()) + ", sorted=" + std::to_string(m_maxHeap->getSortedCount()) + ").";
            m_selectedHeapIndex = -1;
            refreshHeapLayout(true);
        }
        else if (btnId == DOCK_HEAP_SORT) {
            if (m_maxHeap->getTotalSize() <= 0) return;
            if (m_saveManager.captureHeapSnapshot(*m_maxHeap, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                copySnapshotBuffer(m_heapUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasHeapUndoSnapshot = true;
            }
            m_heapAnimator.capturePreOperationState(*m_maxHeap);
            m_maxHeap->resetMetrics();
            m_maxHeap->heapSort();
            m_statusBanner = "Heap Sort animated (" + std::to_string(m_maxHeap->getSwapCount()) + " swaps, " +
                std::to_string(m_maxHeap->getComparisonCount()) + " comparisons)!";
            m_selectedHeapIndex = -1;
            refreshHeapLayout(true);
        }
        else if (btnId == DOCK_RANDOM) {
            if (m_saveManager.captureHeapSnapshot(*m_maxHeap, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                copySnapshotBuffer(m_heapUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasHeapUndoSnapshot = true;
            }
            int arr[9];
            for (int i = 0; i < 9; ++i) arr[i] = 10 + (std::rand() % 90);
            m_maxHeap->loadUnsortedArray(arr, 9);
            m_selectedHeapIndex = -1;
            m_statusBanner = "Generated random 9-element array! Click Build Heap, Heap Sort, or click 2 nodes/cells to swap.";
            refreshHeapLayout(false);
            fitHeapView();
        }
        else if (btnId == DOCK_CLEAR) {
            if (m_maxHeap->getTotalSize() > 0 &&
                m_saveManager.captureHeapSnapshot(*m_maxHeap, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                copySnapshotBuffer(m_heapUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasHeapUndoSnapshot = true;
            }
            m_maxHeap->clear();
            m_selectedHeapIndex = -1;
            m_statusBanner = "Cleared Max Heap.";
            refreshHeapLayout(false);
        }
        else if (btnId == DOCK_UNDO && m_hasHeapUndoSnapshot) {
            if (m_saveManager.restoreHeapSnapshot(*m_maxHeap, m_heapUndoSnapshot)) {
                m_selectedHeapIndex = -1;
                m_statusBanner = "Undid last Max Heap operation via snapshot.";
                refreshHeapLayout(false);
            }
        }
        else if (btnId == DOCK_FIT) { fitHeapView(); }
    }
    else if (m_activeMode == Mode::BinaryTree) {
        if (btnId == DOCK_INSERT) {
            int val = 0;
            if (!parseStrictInt(m_inputBuffer, val)) {
                m_statusBanner = "Type a valid integer in the bottom-left box first, then click Insert.";
                return;
            }
            if (m_binaryTree->serializeToBuffer(tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                copySnapshotBuffer(m_btUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasBtUndoSnapshot = true;
            }
            m_animator.capturePreOperationPositions(m_layout);
            TreeNode* newNode = new TreeNode(m_binaryTree->getNextId(), val);
            if (m_binaryTree->getRoot() == nullptr) {
                m_binaryTree->setRoot(newNode);
            } else {
                Queue q;
                q.enqueue(m_binaryTree->getRoot());
                while (!q.isEmpty()) {
                    TreeNode* cur = q.dequeue();
                    if (cur->left == nullptr) { cur->left = newNode; newNode->parent = cur; break; }
                    if (cur->right == nullptr) { cur->right = newNode; newNode->parent = cur; break; }
                    q.enqueue(cur->left);
                    q.enqueue(cur->right);
                }
            }
            m_binaryTree->getEventLog().clear();
            m_binaryTree->logEvent(EVENT_INSERT, newNode->id, 0, newNode->parent ? newNode->parent->id : 0, EVENT_SIDE_ROOT, val);
            m_binaryTree->logEvent(EVENT_DONE, newNode->id, 0, 0, EVENT_SIDE_ROOT, val, 1, 0, m_binaryTree->countNodes());
            m_statusBanner = "Inserted " + std::to_string(val) + " into Binary Tree (nodes=" + std::to_string(m_binaryTree->countNodes()) + ").";
            m_inputBuffer[0] = '\0';
            updateInputTextDisplay();
            refreshBinaryLayout(true);
        }
        else if (btnId == DOCK_BT_TRAVERSE) {
            Nodearray seq;
            const char* modeName = "Preorder";
            if (m_btTraversalMode == 0) {
                m_binaryTree->getPreorder(seq, true);
                modeName = "Preorder";
            } else if (m_btTraversalMode == 1) {
                m_binaryTree->getInorder(seq, true);
                modeName = "Inorder";
            } else if (m_btTraversalMode == 2) {
                m_binaryTree->getPostorder(seq, true);
                modeName = "Postorder";
            } else {
                m_binaryTree->getLevelorder(seq, true);
                modeName = "Level-Order";
            }
            m_btTraversalMode = (m_btTraversalMode + 1) % 4;
            std::string seqStr = "";
            for (int i = 0; i < seq.getsize(); ++i) {
                TreeNode* n = m_binaryTree->findNodeById(seq.getid(i));
                if (i > 0) seqStr += ",";
                if (n) seqStr += std::to_string(n->key);
            }
            m_statusBanner = std::string(modeName) + ": [" + seqStr + "] (animated in order — click again for next order).";
            m_animator.startOperationAnimation(m_layout, m_binaryTree->getEventLog());
        }
        else if (btnId == DOCK_BT_MIRROR) {
            if (m_binaryTree->serializeToBuffer(tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                copySnapshotBuffer(m_btUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasBtUndoSnapshot = true;
            }
            m_animator.capturePreOperationPositions(m_layout);
            m_binaryTree->mirrorTree();
            m_statusBanner = "Mirrored Binary Tree! Symmetric: " + std::string(m_binaryTree->isSymmetric() ? "YES" : "NO");
            refreshBinaryLayout(true);
        }
        else if (btnId == DOCK_BT_METRICS) {
            m_statusBanner = "Binary Tree -> Nodes: " + std::to_string(m_binaryTree->countNodes()) +
                " | Height: " + std::to_string(m_binaryTree->getHeight()) +
                " | Diameter: " + std::to_string(m_binaryTree->getDiameter()) +
                " | Symmetric: " + std::string(m_binaryTree->isSymmetric() ? "YES" : "NO");
        }
        else if (btnId == DOCK_RANDOM) {
            if (m_binaryTree->serializeToBuffer(tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                copySnapshotBuffer(m_btUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasBtUndoSnapshot = true;
            }
            m_binaryTree->clear();
            m_selectedNodeId = 0;
            int n = 9;
            TreeNode* nodes[9];
            for (int i = 0; i < n; ++i) nodes[i] = new TreeNode(m_binaryTree->getNextId(), 10 + (std::rand() % 90));
            for (int i = 0; i < n; ++i) {
                int l = 2 * i + 1, r = 2 * i + 2;
                if (l < n) { nodes[i]->left = nodes[l]; nodes[l]->parent = nodes[i]; }
                if (r < n) { nodes[i]->right = nodes[r]; nodes[r]->parent = nodes[i]; }
            }
            m_binaryTree->setRoot(nodes[0]);
            m_statusBanner = "Generated random 9-node Binary Tree (height=" + std::to_string(m_binaryTree->getHeight()) + ").";
            refreshBinaryLayout(false);
            fitAvlView();
        }
        else if (btnId == DOCK_CLEAR) {
            if (m_binaryTree->getRoot() != nullptr &&
                m_binaryTree->serializeToBuffer(tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                copySnapshotBuffer(m_btUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasBtUndoSnapshot = true;
            }
            m_binaryTree->clear();
            m_selectedNodeId = 0;
            m_statusBanner = "Cleared Binary Tree.";
            refreshBinaryLayout(false);
        }
        else if (btnId == DOCK_UNDO && m_hasBtUndoSnapshot) {
            if (m_binaryTree->restoreFromBuffer(m_btUndoSnapshot)) {
                m_selectedNodeId = 0;
                m_statusBanner = "Undid last Binary Tree operation via snapshot.";
                refreshBinaryLayout(false);
            }
        }
        else if (btnId == DOCK_FIT) { fitAvlView(); }
    }
    else if (m_activeMode == Mode::BST) {
        if (btnId == DOCK_INSERT) {
            int val = 0;
            if (!parseStrictInt(m_inputBuffer, val)) {
                m_statusBanner = "Type a valid integer in the bottom-left box first, then click Insert.";
                return;
            }
            bool snapOk = m_bstTree->serializeToBuffer(tempSnap, SB_SNAPSHOT_CAPACITY, snapLen);
            m_animator.capturePreOperationPositions(m_layout);
            bool ok = m_bstTree->insert(val);
            if (ok && snapOk) {
                copySnapshotBuffer(m_bstUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasBstUndoSnapshot = true;
            }
            m_duplicateRejected = !ok;
            m_statusBanner = ok
                ? ("Inserted " + std::to_string(val) + " into BST (height=" + std::to_string(m_bstTree->getHeight()) + ").")
                : ("DUPLICATE REJECTED: Key " + std::to_string(val) + " already exists in the BST!");
            m_inputBuffer[0] = '\0';
            updateInputTextDisplay();
            refreshBstLayout(true);
        }
        else if (btnId == DOCK_DELETE) {
            int val = 0;
            if (m_inputBuffer[0] != '\0') {
                if (!parseStrictInt(m_inputBuffer, val)) {
                    m_statusBanner = "Invalid integer format — enter a valid integer key to delete.";
                    return;
                }
            } else if (m_selectedNodeId > 0) {
                const NodeVisualLayout* nl = m_layout.findNodeById(m_selectedNodeId);
                if (nl == nullptr) {
                    m_selectedNodeId = 0;
                    m_statusBanner = "Selected node no longer exists; enter a key or select a node.";
                    rebuildDockButtons();
                    return;
                }
                val = nl->key;
            } else {
                m_statusBanner = "Type a key or click a node first, then click Delete.";
                return;
            }
            bool snapOk = m_bstTree->serializeToBuffer(tempSnap, SB_SNAPSHOT_CAPACITY, snapLen);
            m_animator.capturePreOperationPositions(m_layout);
            bool removed = m_bstTree->remove(val);
            if (removed && snapOk) {
                copySnapshotBuffer(m_bstUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasBstUndoSnapshot = true;
            }
            m_selectedNodeId = 0;
            m_duplicateRejected = false;
            m_statusBanner = removed
                ? ("Removed key " + std::to_string(val) + " from BST.")
                : ("Key " + std::to_string(val) + " not found in BST.");
            m_inputBuffer[0] = '\0';
            updateInputTextDisplay();
            refreshBstLayout(true);
        }
        else if (btnId == DOCK_SEARCH) {
            int val = 0;
            if (!parseStrictInt(m_inputBuffer, val)) {
                m_statusBanner = "Type a valid integer key to search first.";
                return;
            }
            m_bstTree->resetStepCount();
            TreeNode* found = m_bstTree->search(val);
            m_statusBanner = (found != nullptr)
                ? ("BST Search(" + std::to_string(val) + "): FOUND at ID #" + std::to_string(found->id) + " in " + std::to_string(m_bstTree->getStepCount()) + " steps.")
                : ("BST Search(" + std::to_string(val) + "): NOT FOUND (" + std::to_string(m_bstTree->getStepCount()) + " steps).");
            m_animator.startOperationAnimation(m_layout, m_bstTree->getEventLog());
        }
        else if (btnId == DOCK_BST_RANGE) {
            int lo = 30, hi = 70;
            if (!parseRangeInts(m_inputBuffer, lo, hi)) {
                m_statusBanner = "Invalid range! Enter 'lo,hi' (with lo <= hi) or a center integer.";
                return;
            }
            Nodearray res;
            m_bstTree->rangeQuery(lo, hi, res);
            std::string listStr = "";
            for (int i = 0; i < res.getsize(); ++i) {
                TreeNode* n = m_bstTree->findNodeById(res.getid(i));
                if (i > 0) listStr += ", ";
                if (n) listStr += std::to_string(n->key);
            }
            m_statusBanner = "Range [" + std::to_string(lo) + ", " + std::to_string(hi) + "] (" + std::to_string(res.getsize()) + " found): [" + listStr + "]";
            m_animator.startOperationAnimation(m_layout, m_bstTree->getEventLog());
        }
        else if (btnId == DOCK_BST_MINMAX) {
            TreeNode* mn = m_bstTree->findMin();
            TreeNode* mx = m_bstTree->findMax();
            m_statusBanner = "BST Min=" + (mn ? std::to_string(mn->key) : "NONE") +
                " | Max=" + (mx ? std::to_string(mx->key) : "NONE") +
                " | Height=" + std::to_string(m_bstTree->getHeight());
        }
        else if (btnId == DOCK_BST_KTH) {
            int k = 1;
            if (m_inputBuffer[0] != '\0' && !parseStrictInt(m_inputBuffer, k)) {
                m_statusBanner = "Enter a valid 1-based index k for BST k-th smallest.";
                return;
            }
            TreeNode* res = m_bstTree->kthSmallest(k);
            m_statusBanner = (res != nullptr)
                ? ("BST kthSmallest(" + std::to_string(k) + ") = key " + std::to_string(res->key) + " (ID #" + std::to_string(res->id) + ")")
                : ("BST kthSmallest(" + std::to_string(k) + ") is out of range!");
            m_animator.startOperationAnimation(m_layout, m_bstTree->getEventLog());
        }
        else if (btnId == DOCK_RANDOM) {
            if (m_bstTree->serializeToBuffer(tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                copySnapshotBuffer(m_bstUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasBstUndoSnapshot = true;
            }
            m_bstTree->clear();
            m_selectedNodeId = 0;
            for (int k = 0; k < 12; ++k) m_bstTree->insert(10 + (std::rand() % 90));
            m_duplicateRejected = false;
            m_statusBanner = "Generated random BST (" + std::to_string(m_bstTree->countNodes()) + " nodes, height=" + std::to_string(m_bstTree->getHeight()) + ").";
            refreshBstLayout(false);
            fitAvlView();
        }
        else if (btnId == DOCK_CLEAR) {
            if (m_bstTree->getRoot() != nullptr &&
                m_bstTree->serializeToBuffer(tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                copySnapshotBuffer(m_bstUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                m_hasBstUndoSnapshot = true;
            }
            m_bstTree->clear();
            m_selectedNodeId = 0;
            m_duplicateRejected = false;
            m_statusBanner = "Cleared BST.";
            refreshBstLayout(false);
        }
        else if (btnId == DOCK_UNDO && m_hasBstUndoSnapshot) {
            if (m_bstTree->restoreFromBuffer(m_bstUndoSnapshot)) {
                m_selectedNodeId = 0;
                m_duplicateRejected = false;
                m_statusBanner = "Undid last BST operation via snapshot.";
                refreshBstLayout(false);
            }
        }
        else if (btnId == DOCK_FIT) { fitAvlView(); }
    }

    rebuildDockButtons();
}

// ---------------------------------------------------------------------------
// update
// ---------------------------------------------------------------------------
void SandboxScreen::update(float dt) {
    if (m_activeMode == Mode::AVL) {
        m_animator.update(dt, m_avlTree->getEventLog());
    } else if (m_activeMode == Mode::BinaryTree) {
        m_animator.update(dt, m_binaryTree->getEventLog());
    } else if (m_activeMode == Mode::BST) {
        m_animator.update(dt, m_bstTree->getEventLog());
    } else if (m_activeMode == Mode::MaxHeap) {
        m_heapAnimator.update(dt, m_maxHeap->getEventLog());
        m_heapLayout.computeLayout(
            m_heapAnimator.getDisplayValues(),
            m_heapAnimator.getDisplayTotalSize(),
            m_heapAnimator.getDisplayHeapSize(),
            m_windowSize.x * 0.5f, 95.0f, m_canvasW * 0.72f);
    }
}

void SandboxScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    auto inRect = [](float px, float py, float x, float y, float w, float h) -> bool {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    };

    if (event.type == sf::Event::MouseMoved) {
        sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
        m_lastMousePos = mp;

        m_modeToggleHovered = UIProcedural::isPointInPill(mp.x, mp.y, m_modeToggleX, m_modeToggleY, m_modeToggleW, m_modeToggleH, m_modeToggleH * 0.5f);
        m_backBtnHovered    = UIProcedural::isPointInPill(mp.x, mp.y, m_backBtnX, m_backBtnY, m_backBtnW, m_backBtnH, m_backBtnH * 0.5f);

        for (int i = 0; i < 4; ++i) {
            m_modeBtnHovered[i] = m_modePanelOpen &&
                UIProcedural::isPointInPill(mp.x, mp.y, m_modeBtnX[i], m_modeBtnY[i], m_modeBtnW, m_modeBtnH, m_modeBtnH * 0.5f);
        }
        for (int i = 0; i < m_dockButtonCount; ++i) {
            m_dockButtons[i].hovered = m_dockButtons[i].enabled &&
                UIProcedural::isPointInPill(mp.x, mp.y, m_dockButtons[i].x, m_dockButtons[i].y,
                    m_dockButtons[i].w, m_dockButtons[i].h, m_dockButtons[i].h * 0.5f);
        }

        if (m_isPanning) {
            int dx = event.mouseMove.x - m_panStartMouse.x;
            int dy = event.mouseMove.y - m_panStartMouse.y;
            m_treeView.setCenter(
                m_panStartCenter.x - static_cast<float>(dx) * m_zoomFactor,
                m_panStartCenter.y - static_cast<float>(dy) * m_zoomFactor);
        } else if (mp.y >= m_canvasY && mp.y <= m_canvasY + m_canvasH &&
                   !(m_modePanelOpen && inRect(mp.x, mp.y, m_modePopupX, m_modePopupY, m_modePopupW, m_modePopupH))) {
            sf::Vector2f wp = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y), m_treeView);
            if (m_activeMode == Mode::AVL || m_activeMode == Mode::BinaryTree || m_activeMode == Mode::BST) {
                m_hoveredNodeId = m_layout.hitTestNode(wp.x, wp.y);
                m_hoveredHeapIndex = -1;
            } else if (m_activeMode == Mode::MaxHeap) {
                m_hoveredHeapIndex = m_heapLayout.hitTestAny(wp.x, wp.y);
                m_hoveredNodeId = 0;
            }
        } else {
            m_hoveredNodeId = 0;
            m_hoveredHeapIndex = -1;
        }
    }
    else if (event.type == sf::Event::MouseWheelScrolled) {
        sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseWheelScroll.x, event.mouseWheelScroll.y));
        if (mp.y < m_canvasY || mp.y > m_canvasY + m_canvasH) return;
        if (m_modePanelOpen && inRect(mp.x, mp.y, m_modePopupX, m_modePopupY, m_modePopupW, m_modePopupH)) return;
        if (event.mouseWheelScroll.delta > 0) m_zoomFactor *= 0.88f;
        else if (event.mouseWheelScroll.delta < 0) m_zoomFactor *= 1.14f;
        if (m_zoomFactor < 0.30f) m_zoomFactor = 0.30f;
        if (m_zoomFactor > 25.0f) m_zoomFactor = 25.0f;
        m_treeView.setSize(m_canvasW * m_zoomFactor, m_canvasH * m_zoomFactor);
    }
    else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));

        // 1. Structure Picker popup (if open, consumes clicks)
        if (m_modePanelOpen) {
            for (int i = 0; i < 4; ++i) {
                if (UIProcedural::isPointInPill(mp.x, mp.y, m_modeBtnX[i], m_modeBtnY[i], m_modeBtnW, m_modeBtnH, m_modeBtnH * 0.5f)) {
                    switchMode(i);
                    return;
                }
            }
            if (UIProcedural::isPointInPill(mp.x, mp.y, m_modeToggleX, m_modeToggleY, m_modeToggleW, m_modeToggleH, m_modeToggleH * 0.5f)) {
                m_modePanelOpen = false;
                return;
            }
            m_modePanelOpen = false;
            return;
        }

        // 2. Top bar Structure Toggle button
        if (UIProcedural::isPointInPill(mp.x, mp.y, m_modeToggleX, m_modeToggleY, m_modeToggleW, m_modeToggleH, m_modeToggleH * 0.5f)) {
            m_modePanelOpen = !m_modePanelOpen;
            m_inputFocused = false;
            return;
        }

        // 3. Back button
        if (UIProcedural::isPointInPill(mp.x, mp.y, m_backBtnX, m_backBtnY, m_backBtnW, m_backBtnH, m_backBtnH * 0.5f)) {
            m_backBtnPressed = true;
            return;
        }

        // 4. Bottom text input box
        if (inRect(mp.x, mp.y, m_textBoxX, m_textBoxY, m_textBoxW, m_textBoxH)) {
            m_inputFocused = true;
            return;
        }
        m_inputFocused = false;

        // 5. Bottom dock buttons
        for (int i = 0; i < m_dockButtonCount; ++i) {
            if (m_dockButtons[i].enabled &&
                UIProcedural::isPointInPill(mp.x, mp.y, m_dockButtons[i].x, m_dockButtons[i].y,
                    m_dockButtons[i].w, m_dockButtons[i].h, m_dockButtons[i].h * 0.5f)) {
                m_dockButtons[i].pressed = true;
                return;
            }
        }

        // 6. Canvas interaction (between top bar & bottom dock)
        if (mp.y >= m_canvasY && mp.y <= m_canvasY + m_canvasH) {
            sf::Vector2f wp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y), m_treeView);
            if (m_activeMode == Mode::AVL || m_activeMode == Mode::BinaryTree || m_activeMode == Mode::BST) {
                int hit = m_layout.hitTestNode(wp.x, wp.y);
                if (hit > 0) {
                    m_selectedNodeId = hit;
                    const NodeVisualLayout* nl = m_layout.findNodeById(hit);
                    if (nl != nullptr) {
                        if (m_activeMode == Mode::AVL) {
                            m_statusBanner = "Selected Room [" + std::to_string(nl->key) + "] (BF=" + std::to_string(nl->balanceFactor) +
                                ", sz=" + std::to_string(nl->size) + "). Click Rot Left / Rot Right or Delete.";
                        } else {
                            m_statusBanner = "Selected Room [" + std::to_string(nl->key) + "] (h=" + std::to_string(nl->height) +
                                ", sz=" + std::to_string(nl->size) + ").";
                        }
                    }
                    rebuildDockButtons();
                } else {
                    m_selectedNodeId = 0;
                    rebuildDockButtons();
                    m_isPanning = true;
                    m_panStartMouse = sf::Vector2i(event.mouseButton.x, event.mouseButton.y);
                    m_panStartCenter = m_treeView.getCenter();
                }
            }
            else if (m_activeMode == Mode::MaxHeap) {
                int hitIdx = m_heapLayout.hitTestAny(wp.x, wp.y);
                if (hitIdx >= 0 && hitIdx < m_maxHeap->getHeapSize()) {
                    if (m_selectedHeapIndex < 0 || m_selectedHeapIndex >= m_maxHeap->getHeapSize()) {
                        m_selectedHeapIndex = hitIdx;
                        m_statusBanner = "Selected [" + std::to_string(hitIdx) + "] (val=" + std::to_string(m_maxHeap->getValueAt(hitIdx)) +
                            "). Click another active node/cell to swap, or click Sift Down / Sift Up.";
                    } else if (m_selectedHeapIndex == hitIdx) {
                        m_selectedHeapIndex = -1;
                        m_statusBanner = "Selection cleared.";
                    } else {
                        int a = m_selectedHeapIndex;
                        int b = hitIdx;
                        m_selectedHeapIndex = -1;
                        char tempSnap[SB_SNAPSHOT_CAPACITY];
                        int snapLen = 0;
                        bool snapOk = m_saveManager.captureHeapSnapshot(*m_maxHeap, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen);
                        m_heapAnimator.capturePreOperationState(*m_maxHeap);
                        if (m_maxHeap->swapIndices(a, b, HEAP_SWAP_MANUAL)) {
                            if (snapOk) {
                                copySnapshotBuffer(m_heapUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                                m_hasHeapUndoSnapshot = true;
                            }
                            m_statusBanner = "Swapped [" + std::to_string(a) + "] <-> [" + std::to_string(b) + "] (valid Max Heap: " +
                                std::string(m_maxHeap->isMaxHeap() ? "YES" : "NO") + ").";
                            refreshHeapLayout(true);
                            rebuildDockButtons();
                        }
                    }
                } else {
                    m_selectedHeapIndex = -1;
                    m_isPanning = true;
                    m_panStartMouse = sf::Vector2i(event.mouseButton.x, event.mouseButton.y);
                    m_panStartCenter = m_treeView.getCenter();
                }
            }
        }
    }
    else if (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Left) {
        m_isPanning = false;
        sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));

        if (m_backBtnPressed) {
            m_backBtnPressed = false;
            if (UIProcedural::isPointInPill(mp.x, mp.y, m_backBtnX, m_backBtnY, m_backBtnW, m_backBtnH, m_backBtnH * 0.5f)) {
                m_returnToMenu = true;
                return;
            }
        }

        for (int i = 0; i < m_dockButtonCount; ++i) {
            if (m_dockButtons[i].pressed) {
                m_dockButtons[i].pressed = false;
                if (m_dockButtons[i].enabled &&
                    UIProcedural::isPointInPill(mp.x, mp.y, m_dockButtons[i].x, m_dockButtons[i].y,
                        m_dockButtons[i].w, m_dockButtons[i].h, m_dockButtons[i].h * 0.5f)) {
                    executeDockButton(m_dockButtons[i].id);
                    return;
                }
            }
        }
    }
    else if (event.type == sf::Event::KeyPressed) {
        sf::Keyboard::Key key = event.key.code;
        if (m_inputFocused) {
            int len = strLenPlain(m_inputBuffer);
            bool isDigit = (key >= sf::Keyboard::Num0 && key <= sf::Keyboard::Num9) ||
                           (key >= sf::Keyboard::Numpad0 && key <= sf::Keyboard::Numpad9);
            bool isMinus = (key == sf::Keyboard::Hyphen);
            bool isComma = (key == sf::Keyboard::Comma) &&
                           (m_activeMode == Mode::BST || m_activeMode == Mode::AVL);

            if ((isDigit || isMinus || isComma) && len < 31) {
                char ch = '\0';
                if (key >= sf::Keyboard::Num0 && key <= sf::Keyboard::Num9) ch = static_cast<char>('0' + (key - sf::Keyboard::Num0));
                else if (key >= sf::Keyboard::Numpad0 && key <= sf::Keyboard::Numpad9) ch = static_cast<char>('0' + (key - sf::Keyboard::Numpad0));
                else if (isMinus && (len == 0 || m_inputBuffer[len - 1] == ',')) ch = '-';
                else if (isComma && len > 0) {
                    bool hasComma = false;
                    for (int i = 0; i < len; ++i) if (m_inputBuffer[i] == ',') hasComma = true;
                    if (!hasComma) ch = ',';
                }
                if (ch != '\0') {
                    m_inputBuffer[len] = ch;
                    m_inputBuffer[len + 1] = '\0';
                    updateInputTextDisplay();
                }
            }
            else if (key == sf::Keyboard::BackSpace && len > 0) {
                m_inputBuffer[len - 1] = '\0';
                updateInputTextDisplay();
            }
            else if (key == sf::Keyboard::Return) {
                executeDockButton(DOCK_INSERT);
            }
            else if (key == sf::Keyboard::Escape) {
                m_inputFocused = false;
            }
        } else {
            if (key == sf::Keyboard::Escape) {
                if (m_modePanelOpen) m_modePanelOpen = false;
                else m_returnToMenu = true;
            }
            else if (key == sf::Keyboard::F) { fitActiveView(); }
            else if (key == sf::Keyboard::Z) { executeDockButton(DOCK_UNDO); }
            else if (key == sf::Keyboard::G) {
                char tempSnap[SB_SNAPSHOT_CAPACITY];
                int snapLen = 0;
                m_selectedNodeId = 0;
                m_selectedHeapIndex = -1;
                if (m_activeMode == Mode::AVL) {
                    if (m_saveManager.captureSnapshot(*m_avlTree, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                        copySnapshotBuffer(m_undoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                        m_hasUndoSnapshot = true;
                    }
                    m_avlTree->clear();
                    m_avlTree->setEventRecording(false);
                    for (int i = 1; i <= 200; ++i) m_avlTree->insert(i * 5);
                    m_avlTree->setEventRecording(true);
                    m_statusBanner = "Generated 200-node AVL tree (height=" + std::to_string(m_avlTree->getHeight(m_avlTree->getRoot())) + "). Scroll to zoom, drag to pan, F to fit!";
                    refreshAvlLayout(false);
                    fitAvlView();
                } else if (m_activeMode == Mode::MaxHeap) {
                    if (m_saveManager.captureHeapSnapshot(*m_maxHeap, tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                        copySnapshotBuffer(m_heapUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                        m_hasHeapUndoSnapshot = true;
                    }
                    int bigArr[200];
                    for (int i = 0; i < 200; ++i) bigArr[i] = 1 + (std::rand() % 999);
                    m_maxHeap->setEventRecording(false);
                    m_maxHeap->buildMaxHeap(bigArr, 200);
                    m_maxHeap->setEventRecording(true);
                    m_statusBanner = "Generated 200-node Max Heap (height=" + std::to_string(m_maxHeap->getTreeHeight()) +
                        ", valid=" + std::string(m_maxHeap->isValid() ? "YES" : "NO") + "). Scroll to zoom, drag to pan, F to fit!";
                    refreshHeapLayout(false);
                    fitHeapView();
                } else if (m_activeMode == Mode::BST) {
                    if (m_bstTree->serializeToBuffer(tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                        copySnapshotBuffer(m_bstUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                        m_hasBstUndoSnapshot = true;
                    }
                    m_bstTree->clear();
                    m_bstTree->setEventRecording(false);
                    for (int i = 0; i < 60; ++i) m_bstTree->insert(1 + (std::rand() % 999));
                    m_bstTree->setEventRecording(true);
                    m_statusBanner = "Generated large random BST (" + std::to_string(m_bstTree->countNodes()) + " nodes, height=" + std::to_string(m_bstTree->getHeight()) + "). Scroll to zoom, F to fit!";
                    refreshBstLayout(false);
                    fitAvlView();
                } else if (m_activeMode == Mode::BinaryTree) {
                    if (m_binaryTree->serializeToBuffer(tempSnap, SB_SNAPSHOT_CAPACITY, snapLen)) {
                        copySnapshotBuffer(m_btUndoSnapshot, tempSnap, SB_SNAPSHOT_CAPACITY);
                        m_hasBtUndoSnapshot = true;
                    }
                    m_binaryTree->clear();
                    TreeNode* nodes[63];
                    for (int i = 0; i < 63; ++i) nodes[i] = new TreeNode(m_binaryTree->getNextId(), 10 + (std::rand() % 900));
                    for (int i = 0; i < 63; ++i) {
                        int l = 2 * i + 1, r = 2 * i + 2;
                        if (l < 63) { nodes[i]->left = nodes[l]; nodes[l]->parent = nodes[i]; }
                        if (r < 63) { nodes[i]->right = nodes[r]; nodes[r]->parent = nodes[i]; }
                    }
                    m_binaryTree->setRoot(nodes[0]);
                    m_statusBanner = "Generated 63-node complete Binary Tree (height=" + std::to_string(m_binaryTree->getHeight()) + "). Scroll to zoom, F to fit!";
                    refreshBinaryLayout(false);
                    fitAvlView();
                }
                rebuildDockButtons();
            }
            else if (key == sf::Keyboard::K) {
                if (m_activeMode == Mode::AVL) executeDockButton(DOCK_AVL_KTH);
                else if (m_activeMode == Mode::BST) executeDockButton(DOCK_BST_KTH);
            }
            else if (key == sf::Keyboard::R && m_activeMode == Mode::AVL) {
                executeDockButton(DOCK_AVL_RANK);
            }
            else if ((key == sf::Keyboard::L || key == sf::Keyboard::P) && m_activeMode == Mode::AVL && m_selectedNodeId > 0) {
                triggerManualRotation(key == sf::Keyboard::L);
            }
            else if (key == sf::Keyboard::Space) {
                if (m_activeMode == Mode::MaxHeap) m_heapAnimator.togglePause();
                else m_animator.togglePause();
            }
            else if (key == sf::Keyboard::Left) {
                if (m_activeMode == Mode::AVL) m_animator.stepBackward(m_avlTree->getEventLog());
                else if (m_activeMode == Mode::BinaryTree) m_animator.stepBackward(m_binaryTree->getEventLog());
                else if (m_activeMode == Mode::BST) m_animator.stepBackward(m_bstTree->getEventLog());
                else if (m_activeMode == Mode::MaxHeap) m_heapAnimator.stepBackward(m_maxHeap->getEventLog());
            }
            else if (key == sf::Keyboard::Right) {
                if (m_activeMode == Mode::AVL) m_animator.stepForward(m_avlTree->getEventLog());
                else if (m_activeMode == Mode::BinaryTree) m_animator.stepForward(m_binaryTree->getEventLog());
                else if (m_activeMode == Mode::BST) m_animator.stepForward(m_bstTree->getEventLog());
                else if (m_activeMode == Mode::MaxHeap) m_heapAnimator.stepForward(m_maxHeap->getEventLog());
            }
        }
    }
}

void SandboxScreen::draw(sf::RenderWindow& window) {
    sf::Vector2u curSize = window.getSize();
    if (curSize.x == 0u || curSize.y == 0u) return;
    if (sbAbs(static_cast<float>(curSize.x) - m_windowSize.x) > 1.0f ||
        sbAbs(static_cast<float>(curSize.y) - m_windowSize.y) > 1.0f) {
        updateLayout(static_cast<float>(curSize.x), static_cast<float>(curSize.y));
    }

    // 1. Level Background + dark dim scrim
    window.draw(m_solidBackground);
    if (m_hasBgTexture && m_bgSprite) {
        window.draw(*m_bgSprite);
        window.draw(m_tintRect);
    }

    // 2. Clipped full-width Tree / Heap Canvas (never bleeds over top bar or bottom dock on zoom!)
    if (m_fontLoaded) {
        if (m_activeMode == Mode::AVL) {
            window.setView(m_treeView);
            m_renderer.drawTree(window, m_font, m_layout, m_animator, nullptr,
                m_selectedNodeId, m_hoveredNodeId, false, 0, sf::Vector2f(0.f, 0.f), true);
            window.setView(window.getDefaultView());
        } else if (m_activeMode == Mode::BinaryTree || m_activeMode == Mode::BST) {
            window.setView(m_treeView);
            m_renderer.drawTree(window, m_font, m_layout, m_animator, nullptr,
                m_selectedNodeId, m_hoveredNodeId, false, 0, sf::Vector2f(0.f, 0.f), false);
            window.setView(window.getDefaultView());
        } else if (m_activeMode == Mode::MaxHeap) {
            window.setView(m_treeView);
            m_renderer.drawHeap(window, m_font, m_heapLayout, m_heapAnimator,
                m_selectedHeapIndex, m_hoveredHeapIndex, m_maxHeap->findFirstViolation());
            window.setView(window.getDefaultView());
        } else if (m_previewText) {
            GameFonts::drawGartuxText(window, m_previewText->getString().toAnsiString(),
                m_previewText->getPosition().x, m_previewText->getPosition().y,
                m_previewText->getCharacterSize(), m_previewText->getFillColor(),
                m_previewText->getStyle(), m_font, true, true);
        }
    }

    // 3. Compact Top Bar
    sf::RectangleShape topBar(sf::Vector2f(m_windowSize.x, m_topBarH));
    topBar.setPosition(0.0f, 0.0f);
    topBar.setFillColor(sf::Color(12, 16, 36, 232));
    topBar.setOutlineThickness(1.8f);
    topBar.setOutlineColor(sf::Color(250, 156, 223, 145));
    window.draw(topBar);

    if (m_fontLoaded && m_titleText) window.draw(*m_titleText);

    // Single Structure Picker toggle button (Gartux Grid Trial)
    drawPill(window, m_btnGlowVA, m_btnBodyVA, m_btnOutlineVA,
        m_modeToggleX, m_modeToggleY, m_modeToggleW, m_modeToggleH,
        m_modeToggleHovered, false, true, m_modePanelOpen);
    if (m_fontLoaded) {
        std::string toggleLbl = std::string("STRUCTURE: ") + modeDisplayName(m_activeMode) + (m_modePanelOpen ? "  ^" : "  v");
        GameFonts::drawGartuxText(window, toggleLbl,
            m_modeToggleX + m_modeToggleW * 0.5f, m_modeToggleY + m_modeToggleH * 0.5f,
            GameFonts::scaleFont(12u), sf::Color::White, sf::Text::Bold, m_font, true, true);
    }

    // Status banner in top bar (clipped so it never overlaps < MAIN MENU)
    if (m_fontLoaded) {
        float bannerX = m_modeToggleX + m_modeToggleW + 18.0f;
        float maxBannerW = m_backBtnX - bannerX - 14.0f;
        std::string displayBanner = m_statusBanner;
        if (maxBannerW > 80.0f && static_cast<int>(displayBanner.size()) > 95) {
            displayBanner = displayBanner.substr(0, 92) + "...";
        }
        GameFonts::drawGartuxText(window, displayBanner,
            bannerX, m_topBarH * 0.5f,
            GameFonts::scaleFont(15u),
            m_duplicateRejected ? sf::Color(255, 105, 105) : sf::Color(255, 225, 115),
            sf::Text::Regular, m_font, false, true);
    }

    // Back to Main Menu button (Gartux Grid Trial)
    drawPill(window, m_btnGlowVA, m_btnBodyVA, m_btnOutlineVA,
        m_backBtnX, m_backBtnY, m_backBtnW, m_backBtnH,
        m_backBtnHovered, m_backBtnPressed, true, false);
    if (m_fontLoaded) {
        GameFonts::drawGartuxText(window, "< MAIN MENU",
            m_backBtnX + m_backBtnW * 0.5f, m_backBtnY + m_backBtnH * 0.5f,
            GameFonts::scaleFont(12u), sf::Color::White, sf::Text::Bold, m_font, true, true);
    }

    // 4. Compact Bottom Control Dock
    sf::RectangleShape bottomBar(sf::Vector2f(m_windowSize.x, m_bottomBarH));
    bottomBar.setPosition(0.0f, m_windowSize.y - m_bottomBarH);
    bottomBar.setFillColor(sf::Color(12, 16, 36, 236));
    bottomBar.setOutlineThickness(1.8f);
    bottomBar.setOutlineColor(sf::Color(250, 156, 223, 145));
    window.draw(bottomBar);

    if (m_inputFocused) window.draw(m_textBoxGlow);
    window.draw(m_textBox);
    if (m_fontLoaded && m_inputText) {
        GameFonts::drawGartuxText(window, m_inputText->getString().toAnsiString(),
            m_textBoxX + 10.0f, m_textBoxY + m_textBoxH * 0.5f,
            m_inputText->getCharacterSize(), m_inputText->getFillColor(),
            m_inputText->getStyle(), m_font, false, true);
    }

    for (int i = 0; i < m_dockButtonCount; ++i) {
        const DockButton& b = m_dockButtons[i];
        drawPill(window, m_btnGlowVA, m_btnBodyVA, m_btnOutlineVA,
            b.x, b.y, b.w, b.h, b.hovered, b.pressed, b.enabled, false);
        if (m_fontLoaded) {
            GameFonts::drawGartuxText(window, b.label,
                b.x + b.w * 0.5f, b.y + b.h * 0.5f,
                GameFonts::scaleFont(11u),
                b.enabled ? sf::Color::White : sf::Color(150, 158, 182),
                sf::Text::Bold, m_font, true, true);
        }
    }

    if (m_fontLoaded) {
        std::string hintLine;
        if (m_activeMode == Mode::MaxHeap) {
            hintLine = "Wheel: Zoom  |  Drag Canvas: Pan  |  Click 2 Active Nodes/Cells: Swap  |  G: 200-Node Stress  |  Z: Undo  |  F: Fit  |  Space/Arrows: Step";
        } else if (m_activeMode == Mode::AVL) {
            hintLine = "Wheel: Zoom  |  Drag Canvas: Pan  |  Click Node: Select  |  L/P: Rotate  |  K: k-th  |  R: Rank  |  G: 200-Node Stress  |  Z: Undo  |  F: Fit  |  Space/Arrows: Step";
        } else if (m_activeMode == Mode::BST) {
            hintLine = "Wheel: Zoom  |  Drag Canvas: Pan  |  Click Node: Select  |  Box 'lo,hi': Range  |  K: k-th  |  G: Stress Test  |  Z: Undo  |  F: Fit  |  Space/Arrows: Step";
        } else {
            hintLine = "Wheel: Zoom  |  Drag Canvas: Pan  |  Click Node: Select  |  Trav: Cycles Pre/In/Post/Level  |  G: 63-Node Tree  |  Z: Undo  |  F: Fit  |  Space/Arrows: Step";
        }
        GameFonts::drawGartuxText(window, hintLine,
            18.0f, m_windowSize.y - 26.0f,
            GameFonts::scaleFont(10u), sf::Color(175, 195, 235, 215),
            sf::Text::Regular, m_font, false, false);
    }

    // 5. Hover Tooltips (only when dropdown is closed)
    if (m_fontLoaded && !m_modePanelOpen) {
        if (m_activeMode == Mode::AVL && m_hoveredNodeId > 0) {
            const NodeVisualLayout* hov = m_layout.findNodeById(m_hoveredNodeId);
            m_renderer.drawHoverTooltip(window, m_font, hov, m_lastMousePos, m_windowSize, true);
        } else if ((m_activeMode == Mode::BinaryTree || m_activeMode == Mode::BST) && m_hoveredNodeId > 0) {
            const NodeVisualLayout* hov = m_layout.findNodeById(m_hoveredNodeId);
            m_renderer.drawHoverTooltip(window, m_font, hov, m_lastMousePos, m_windowSize, false);
        } else if (m_activeMode == Mode::MaxHeap && m_hoveredHeapIndex >= 0) {
            m_renderer.drawHeapHoverTooltip(window, m_font, m_heapLayout, m_hoveredHeapIndex, m_lastMousePos, m_windowSize);
        }
    }

    // 6. Structure Picker Dropdown Popup (drawn last so it sits cleanly on top)
    if (m_modePanelOpen) {
        window.draw(m_popupGlowVA);
        window.draw(m_popupBodyVA);
        window.draw(m_popupOutlineVA);
        for (int i = 0; i < 4; ++i) {
            bool active = (m_activeMode == i);
            drawPill(window, m_btnGlowVA, m_btnBodyVA, m_btnOutlineVA,
                m_modeBtnX[i], m_modeBtnY[i], m_modeBtnW, m_modeBtnH,
                m_modeBtnHovered[i], false, true, active);
            if (m_fontLoaded) {
                GameFonts::drawGartuxText(window, modeDisplayName(i),
                    m_modeBtnX[i] + m_modeBtnW * 0.5f, m_modeBtnY[i] + m_modeBtnH * 0.5f,
                    GameFonts::scaleFont(12u), sf::Color::White, sf::Text::Bold, m_font, true, true);
            }
        }
    }
}

int SandboxScreen::getNextScreen() const {
    return m_returnToMenu ? ScreenID::MAIN_MENU : ScreenID::NONE;
}

void SandboxScreen::resetNextScreen() {
    m_returnToMenu = false;
}

void SandboxScreen::onEnter() {
    m_returnToMenu = false;
    m_inputFocused = false;
    m_modePanelOpen = false;
    m_inputBuffer[0] = '\0';
    m_backBtnHovered = false;
    m_backBtnPressed = false;
    m_selectedNodeId = 0;
    m_hoveredNodeId = 0;
    m_selectedHeapIndex = -1;
    m_hoveredHeapIndex = -1;
    m_isPanning = false;
    m_duplicateRejected = false;

    updateInputTextDisplay();
    updateLayout(m_windowSize.x, m_windowSize.y);
    fitActiveView();
}
