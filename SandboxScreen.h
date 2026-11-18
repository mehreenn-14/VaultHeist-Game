#pragma once

// Add to Screen.h ScreenID namespace: static const int SANDBOX = 4;

#include "Screen.h"
#include "StartupScreen.h"
#include "avl.h"
#include "SaveManager.h"
#include "LayoutEngine.h"
#include "AnimationController.h"
#include "Renderer.h"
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
    void updateLayout(float windowWidth, float windowHeight);
    void updateButtonVisuals(int btnIdx);
    void destroyTexts();

private:
    // Window size cache
    sf::Vector2f m_windowSize;

    // Background
    sf::RectangleShape m_solidBackground;
    sf::RectangleShape m_tintRect;
    sf::Texture        m_bgTexture;
    sf::Sprite*        m_bgSprite;
    bool               m_hasBgTexture;

    // Font
    sf::Font m_font;
    bool     m_fontLoaded;

    // Left panel geometry
    float m_leftPanelX, m_leftPanelY, m_leftPanelW, m_leftPanelH;

    // Right panel geometry
    float m_rightPanelX, m_rightPanelY, m_rightPanelW, m_rightPanelH;

    // Panel vertex arrays
    sf::VertexArray m_leftPanelGlowVA, m_leftPanelBodyVA, m_leftPanelOutlineVA;
    sf::VertexArray m_rightPanelGlowVA, m_rightPanelBodyVA, m_rightPanelOutlineVA;

    // Mode button vertex arrays [0=BinaryTree, 1=BST, 2=AVL, 3=MaxHeap]
    sf::VertexArray m_modeBtnBodyVA[4];
    sf::VertexArray m_modeBtnOutlineVA[4];
    sf::VertexArray m_modeBtnGlowVA[4];

    // Action button vertex arrays [0=Insert, 1=Delete, 2=Search, 3=RandomGen, 4=Clear]
    sf::VertexArray m_actionBtnBodyVA[5];
    sf::VertexArray m_actionBtnOutlineVA[5];
    sf::VertexArray m_actionBtnGlowVA[5];

    // Manual Rotation button vertex arrays [0=Rotate Left, 1=Rotate Right]
    sf::VertexArray m_rotBtnBodyVA[2];
    sf::VertexArray m_rotBtnOutlineVA[2];
    sf::VertexArray m_rotBtnGlowVA[2];

    // Back button vertex arrays
    sf::VertexArray m_backBtnBodyVA;
    sf::VertexArray m_backBtnOutlineVA;
    sf::VertexArray m_backBtnGlowVA;

    // Mode button geometry (2x2 grid, each ~140x44)
    float m_modeBtnX[4];
    float m_modeBtnY[4];
    float m_modeBtnW;
    float m_modeBtnH;

    // Action button geometry [0=Insert, 1=Delete, 2=Search, 3=RandomGen, 4=Clear]
    float m_actionBtnX;
    float m_actionBtnY[5];
    float m_actionBtnW;
    float m_actionBtnH;

    // Rotation button geometry [0=Rotate Left, 1=Rotate Right]
    float m_rotBtnX[2];
    float m_rotBtnY;
    float m_rotBtnW;
    float m_rotBtnH;

    // Back button geometry
    float m_backBtnX, m_backBtnY, m_backBtnW, m_backBtnH;

    // Text input box
    sf::RectangleShape m_textBox;
    sf::RectangleShape m_textBoxGlow;

    // Grid lines for right panel (3 horizontal + 3 vertical)
    sf::RectangleShape m_gridLines[6];

    // Hover / press state
    // Indices: 0-3=mode buttons, 4=Insert, 5=Delete, 6=Search, 7=RandomGen, 8=Clear, 9=Back, 10=RotL, 11=RotR
    float m_hoverProgress[12];
    bool  m_isHovered[12];
    bool  m_isPressed[12];

    // State
    int  m_activeMode;
    bool m_inputFocused;
    bool m_returnToMenu;
    char m_inputBuffer[32];

    // AVL Sandbox Model & Visualisation (Act 3)
    AVLTree*            m_avlTree;
    SaveManager         m_saveManager;
    char                m_undoSnapshot[2048];
    bool                m_hasUndoSnapshot;
    LayoutEngine        m_layout;
    AnimationController m_animator;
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

    void refreshAvlLayout(bool animate);
    void fitAvlView();
    bool isRotateEnabled(bool leftDir) const;
    void triggerManualRotation(bool leftDir);

    // Labels
    sf::Text* m_titleText;
    sf::Text* m_subtitleText;
    sf::Text* m_modeLabelText;
    sf::Text* m_valueLabelText;
    sf::Text* m_previewText;
    sf::Text* m_footerText;

    // Button texts
    sf::Text* m_modeBtnText[4];
    sf::Text* m_actionBtnText[5];
    sf::Text* m_rotBtnText[2];
    sf::Text* m_backBtnText;
    sf::Text* m_inputText;
};
