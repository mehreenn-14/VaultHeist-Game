#pragma once

#include "screens/Screen.h"
#include "screens/StartupScreen.h"
#include "core/avl.h"
#include "core/heap.h"
#include "core/binarytree.h"
#include "core/bst.h"
#include "engine/SaveManager.h"
#include "engine/LayoutEngine.h"
#include "engine/AnimationController.h"
#include "engine/Renderer.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <string>

namespace Mode {
    static const int BinaryTree = 0;
    static const int BST = 1;
    static const int AVL = 2;
    static const int MaxHeap = 3;
}

class SandboxScreen : public Screen {
public:
    SandboxScreen();
    ~SandboxScreen() override;

    SandboxScreen(const SandboxScreen&) = delete;
    SandboxScreen& operator=(const SandboxScreen&) = delete;

    bool loadFont(const std::string& fontPath = "");
    bool loadBackground(const std::string& texturePath);

    void update(float dt) override;
    void draw(sf::RenderWindow& window) override;
    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;

    int  getNextScreen() const override;
    void resetNextScreen() override;
    void onEnter() override;

private:
    static const int MAX_DOCK_BUTTONS = 14;
    static const int SB_SNAPSHOT_CAPACITY = 16384;

    struct DockButton {
        int id;
        std::string label;
        float x, y, w, h;
        bool enabled;
        bool hovered;
        bool pressed;
    };

    void updateLayout(float windowWidth, float windowHeight);
    void rebuildDockButtons();
    void destroyTexts();

    void refreshAvlLayout(bool animate);
    void fitAvlView();
    void refreshBinaryLayout(bool animate);
    void refreshBstLayout(bool animate);
    void refreshHeapLayout(bool animate);
    void fitHeapView();
    void fitActiveView();

    bool isRotateEnabled(bool leftDir) const;
    void triggerManualRotation(bool leftDir);
    void executeDockButton(int btnId);
    void switchMode(int newMode);
    void updateInputTextDisplay();

private:
    // Window size cache
    sf::Vector2f m_windowSize;

    // Level background (matches GameplayScreen)
    sf::RectangleShape m_solidBackground;
    sf::RectangleShape m_tintRect;
    sf::Texture        m_bgTexture;
    sf::Sprite*        m_bgSprite;
    bool               m_hasBgTexture;

    // Font
    sf::Font m_font;
    bool     m_fontLoaded;

    // Top bar & bottom dock geometry (open full-width canvas in between)
    float m_topBarH;
    float m_bottomBarH;
    float m_canvasX, m_canvasY, m_canvasW, m_canvasH;

    // Single toggle button in top bar to open/close Structure Picker panel
    float m_modeToggleX, m_modeToggleY, m_modeToggleW, m_modeToggleH;
    bool  m_modeToggleHovered;
    bool  m_modePanelOpen;

    // Structure Picker dropdown popup geometry & 4 mode buttons
    float m_modePopupX, m_modePopupY, m_modePopupW, m_modePopupH;
    float m_modeBtnX[4], m_modeBtnY[4];
    float m_modeBtnW, m_modeBtnH;
    bool  m_modeBtnHovered[4];

    // Back button in top-right
    float m_backBtnX, m_backBtnY, m_backBtnW, m_backBtnH;
    bool  m_backBtnHovered;
    bool  m_backBtnPressed;

    // Text input box in bottom dock
    sf::RectangleShape m_textBox;
    sf::RectangleShape m_textBoxGlow;
    float m_textBoxX, m_textBoxY, m_textBoxW, m_textBoxH;

    // Bottom dock action buttons
    DockButton m_dockButtons[MAX_DOCK_BUTTONS];
    int        m_dockButtonCount;

    // Reusable procedural VAs
    sf::VertexArray m_btnGlowVA;
    sf::VertexArray m_btnBodyVA;
    sf::VertexArray m_btnOutlineVA;
    sf::VertexArray m_popupGlowVA;
    sf::VertexArray m_popupBodyVA;
    sf::VertexArray m_popupOutlineVA;

    // State
    int  m_activeMode;
    int  m_btTraversalMode;
    bool m_inputFocused;
    bool m_returnToMenu;
    char m_inputBuffer[32];

    // AVL Sandbox Model & Visualisation (Act 3)
    AVLTree*            m_avlTree;
    SaveManager         m_saveManager;
    char                m_undoSnapshot[SB_SNAPSHOT_CAPACITY];
    bool                m_hasUndoSnapshot;
    LayoutEngine        m_layout;
    AnimationController m_animator;

    // BinaryTree & BST Sandbox Models (Act 1 & Act 2)
    BinaryTree*         m_binaryTree;
    char                m_btUndoSnapshot[SB_SNAPSHOT_CAPACITY];
    bool                m_hasBtUndoSnapshot;
    BST*                m_bstTree;
    char                m_bstUndoSnapshot[SB_SNAPSHOT_CAPACITY];
    bool                m_hasBstUndoSnapshot;

    // MaxHeap Sandbox Model & Visualisation (Act 4)
    MaxHeap*                m_maxHeap;
    char                    m_heapUndoSnapshot[SB_SNAPSHOT_CAPACITY];
    bool                    m_hasHeapUndoSnapshot;
    HeapLayoutEngine        m_heapLayout;
    HeapAnimationController m_heapAnimator;
    int                     m_selectedHeapIndex;
    int                     m_hoveredHeapIndex;

    // Shared Renderer & Clipped Canvas Camera
    Renderer            m_renderer;
    sf::View            m_treeView;
    float               m_zoomFactor;
    bool                m_isPanning;
    sf::Vector2i        m_panStartMouse;
    sf::Vector2f        m_panStartCenter;
    int                 m_selectedNodeId;
    int                 m_hoveredNodeId;
    sf::Vector2f        m_lastMousePos;
    bool                m_duplicateRejected;
    std::string         m_statusBanner;

    // Labels
    sf::Text* m_titleText;
    sf::Text* m_previewText;
    sf::Text* m_inputText;
};
