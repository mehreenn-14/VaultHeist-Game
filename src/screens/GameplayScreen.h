#pragma once
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <cmath>
#include <string>
#include "screens/Screen.h"
#include "screens/StartupScreen.h"
#include "engine/LevelManager.h"
#include "engine/LayoutEngine.h"
#include "engine/AnimationController.h"
#include "engine/Renderer.h"
#include "screens/PauseMenu.h"

class CampaignScreen;
class ResultScreen;
class PlaceholderScreen;

const int MAX_TOOLBAR_BUTTONS = 8;

class GameplayScreen : public Screen
{
	sf::Vector2f m_windowSize;
	sf::Font m_font;
	bool m_fontLoaded;
	sf::SoundBuffer m_alarmSoundBuffer;
	sf::Sound m_alarmSound;
	bool m_alarmSoundLoaded;
	bool m_alarmPlayed;
	sf::Texture m_bgTexture;
	sf::Sprite* m_bgSprite;
	bool m_hasBgTexture;

	LevelManager* m_levelManager;
	LayoutEngine m_layout;
	AnimationController m_animator;
	HeapLayoutEngine m_heapLayout;
	HeapAnimationController m_heapAnimator;
	Renderer m_renderer;
	PauseMenu m_pauseMenu;
	bool m_isPaused;
	bool m_isEndlessScreen;
	bool m_hasPreOpSnapshot;
	bool m_returningFromSettings;

	CampaignScreen* m_campaignScreen;
	ResultScreen* m_resultScreen;
	PlaceholderScreen* m_settingsScreen;

	// Tree canvas camera (zoom & pan)
	sf::View m_treeView;
	float m_zoomFactor;
	bool m_isPanning;
	sf::Vector2i m_panStartMouse;
	sf::Vector2f m_panStartCenter;

	// Node selection, hover & optional drag-to-rotate
	int m_selectedNodeId;
	int m_hoveredNodeId;
	int m_hoveredHeapIndex;
	bool m_isDraggingNode;
	int m_draggedNodeId;
	sf::Vector2f m_dragStartWorldPos;
	sf::Vector2f m_dragCurrentWorldPos;
	sf::Vector2f m_lastMouseScreenPos;

	// Level 1.2 interactive room-token drag state
	bool m_isDraggingToken;
	int m_draggedTokenIndex;
	sf::Vector2f m_dragTokenScreenPos;

	// Hint banner toggle
	bool m_showHintBanner;

	// Act 2.5 narrative transition cutscene overlay
	bool m_showAct25Cutscene;
	bool m_act25CutsceneDismissed;

	// Level instructions popup (fully opaque, theme-matched)
	bool m_showInstructionPopup;
	bool m_popupBtnHovered;
	bool m_popupBtnPressed;
	float m_popupCardX;
	float m_popupCardY;
	float m_popupCardW;
	float m_popupCardH;
	float m_popupBtnX;
	float m_popupBtnY;
	float m_popupBtnW;
	float m_popupBtnH;

	// Operation panel & event log geometry & hover state (shared with Renderer::computePanelButtons)
	float m_opPanelX;
	float m_opPanelY;
	float m_opPanelW;
	float m_opPanelH;
	float m_eventLogW;
	float m_hudHeight;
	int m_hoveredOpAction;

	// Bottom toolbar buttons
	float m_toolBtnX[MAX_TOOLBAR_BUTTONS];
	float m_toolBtnY[MAX_TOOLBAR_BUTTONS];
	float m_toolBtnW[MAX_TOOLBAR_BUTTONS];
	float m_toolBtnH[MAX_TOOLBAR_BUTTONS];
	std::string m_toolBtnLabels[MAX_TOOLBAR_BUTTONS];
	int m_hoveredToolBtn;
	sf::VertexArray m_toolBtnGlowVA;
	sf::VertexArray m_toolBtnBodyVA;
	sf::VertexArray m_toolBtnSheenVA;
	sf::VertexArray m_toolBtnOutlineVA;

	// Speed slider & Scrubber bar geometry
	float m_speedSliderX;
	float m_speedSliderY;
	float m_speedSliderW;
	float m_speedSliderH;
	bool m_isDraggingSpeed;
	float m_scrubberX;
	float m_scrubberY;
	float m_scrubberW;
	float m_scrubberH;
	bool m_isDraggingScrubber;

	int m_nextScreen;
	float m_endDelayTimer;
	bool m_endTransitionSent;

public:
	GameplayScreen(bool endlessMode = false);
	~GameplayScreen() override;
	GameplayScreen(const GameplayScreen&) = delete;
	GameplayScreen& operator=(const GameplayScreen&) = delete;

	void bindScreens(CampaignScreen* campaign, ResultScreen* result, PlaceholderScreen* settings = nullptr);
	void startCampaignLevel(int levelId);
	LevelManager* getLevelManager();
	bool isAlarmActive() const;
	void stopAlarmSound();

	void update(float dt) override;
	void draw(sf::RenderWindow& window) override;
	void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;

	int getNextScreen() const override;
	void resetNextScreen() override;
	void onEnter() override;

private:
	static void onTreeWillMutateCallback(void* userData);
	static void onTreeDidMutateCallback(void* userData);

	void resetInteractionState();
	bool loadFont();
	bool loadBackground(const std::string& path);
	void updateLayout(float winW, float winH);
	void refreshTreeLayout(bool animateFromPrevious);
	void fitTreeToView();
	void executePanelAction(int actionId);
	void executeToolbarButton(int btnIndex);

	void drawHUD(sf::RenderWindow& window);
	void drawEventLogPanel(sf::RenderWindow& window);
	void drawToolbar(sf::RenderWindow& window);
	void drawInstructionPopup(sf::RenderWindow& window);
	void drawAct25Cutscene(sf::RenderWindow& window);
	void drawAct1TokenTrayAndSlots(sf::RenderWindow& window);
};
