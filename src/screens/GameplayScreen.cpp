#include "screens/GameplayScreen.h"
#include "screens/CampaignScreen.h"
#include "screens/ResultScreen.h"
#include "screens/PlaceholderScreen.h"
#include "engine/GameFonts.h"
#include "engine/GameSettings.h"
using namespace std;

static bool gpFileExists(const string& path)
{
	ifstream f(path.c_str());
	return f.good();
}

void GameplayScreen::onTreeWillMutateCallback(void* userData)
{
	GameplayScreen* self = static_cast<GameplayScreen*>(userData);
	if (self != nullptr)
	{
		if (self->m_levelManager->isCurrentLevelHeap())
		{
			self->m_heapAnimator.capturePreOperationState(*self->m_levelManager->getHeap());
		}
		else
		{
			self->m_animator.capturePreOperationPositions(self->m_layout);
		}
		self->m_hasPreOpSnapshot = true;
	}
}

void GameplayScreen::onTreeDidMutateCallback(void* userData)
{
	GameplayScreen* self = static_cast<GameplayScreen*>(userData);
	if (self != nullptr)
	{
		if (self->m_levelManager->isCurrentLevelHeap())
		{
			MaxHeap* heap = self->m_levelManager->getHeap();
			if (self->m_hasPreOpSnapshot && heap->getEventLog().getCount() > 0)
			{
				self->m_heapAnimator.startOperationAnimation(*heap, heap->getEventLog());
			}
			else
			{
				self->m_heapAnimator.snapToFinal(*heap);
			}
			self->m_heapLayout.computeLayout(
				self->m_heapAnimator.getDisplayValues(),
				self->m_heapAnimator.getDisplayTotalSize(),
				self->m_heapAnimator.getDisplayHeapSize(),
				640.0f, 185.0f, 760.0f);
		}
		else if (self->m_levelManager->isCurrentLevelAct1())
		{
			self->m_layout.computeLayout(self->m_levelManager->getBinaryTree()->getRoot(), 640.0f, 165.0f, 72.0f, 102.0f);
			if (self->m_hasPreOpSnapshot && self->m_levelManager->getActiveTreeLog().getCount() > 0)
			{
				self->m_animator.startOperationAnimation(self->m_layout, self->m_levelManager->getActiveTreeLog());
			}
			else
			{
				self->m_animator.snapToTarget(self->m_layout);
			}
		}
		else if (self->m_levelManager->isCurrentLevelAct2())
		{
			self->m_layout.computeLayout(self->m_levelManager->getBST()->getRoot(), 640.0f, 165.0f, 72.0f, 102.0f);
			if (self->m_hasPreOpSnapshot && self->m_levelManager->getActiveTreeLog().getCount() > 0)
			{
				self->m_animator.startOperationAnimation(self->m_layout, self->m_levelManager->getActiveTreeLog());
			}
			else
			{
				self->m_animator.snapToTarget(self->m_layout);
			}
		}
		else
		{
			self->m_layout.computeLayout(*self->m_levelManager->getTree(), 640.0f, 165.0f, 72.0f, 102.0f);
			if (self->m_hasPreOpSnapshot && self->m_levelManager->getTree()->getEventLog().getCount() > 0)
			{
				self->m_animator.startOperationAnimation(self->m_layout, self->m_levelManager->getTree()->getEventLog());
			}
			else
			{
				self->m_animator.snapToTarget(self->m_layout);
			}
		}
		self->m_hasPreOpSnapshot = false;
	}
}

GameplayScreen::GameplayScreen(bool endlessMode)
{
	m_windowSize = sf::Vector2f(
		static_cast<float>(GameFonts::UI_WINDOW_WIDTH),
		static_cast<float>(GameFonts::UI_WINDOW_HEIGHT));
	m_fontLoaded = false;
	m_alarmSoundLoaded = false;
	const char* alarmCandidates[] = {
		"assets/Audio/alarm_sound.wav",
		"../assets/Audio/alarm_sound.wav",
		"../../assets/Audio/alarm_sound.wav",
		"alarm_sound.wav"
	};
	for (int i = 0; i < 4; i++)
	{
		if (gpFileExists(alarmCandidates[i]) && m_alarmSoundBuffer.loadFromFile(alarmCandidates[i]))
		{
			m_alarmSoundLoaded = true;
			m_alarmSound.setBuffer(m_alarmSoundBuffer);
			break;
		}
	}
	m_alarmPlayed = false;
	m_bgSprite = nullptr;
	m_hasBgTexture = false;

	m_levelManager = new LevelManager();
	m_levelManager->setTreeMutatedCallbacks(&GameplayScreen::onTreeWillMutateCallback,
		&GameplayScreen::onTreeDidMutateCallback, this);
	m_isPaused = false;
	m_isEndlessScreen = endlessMode;
	m_hasPreOpSnapshot = false;
	m_returningFromSettings = false;

	m_campaignScreen = nullptr;
	m_resultScreen = nullptr;
	m_settingsScreen = nullptr;

	m_zoomFactor = 1.0f;
	m_isPanning = false;
	m_panStartMouse = sf::Vector2i(0, 0);
	m_panStartCenter = sf::Vector2f(640.0f, 360.0f);

	m_selectedNodeId = 0;
	m_hoveredNodeId = 0;
	m_hoveredHeapIndex = -1;
	m_isDraggingNode = false;
	m_draggedNodeId = 0;
	m_dragStartWorldPos = sf::Vector2f(0.0f, 0.0f);
	m_dragCurrentWorldPos = sf::Vector2f(0.0f, 0.0f);
	m_lastMouseScreenPos = sf::Vector2f(0.0f, 0.0f);

	m_isDraggingToken = false;
	m_draggedTokenIndex = -1;
	m_dragTokenScreenPos = sf::Vector2f(0.0f, 0.0f);

	m_showHintBanner = false;
	m_showAct25Cutscene = false;
	m_act25CutsceneDismissed = false;
	m_showInstructionPopup = false;
	m_popupBtnHovered = false;
	m_popupBtnPressed = false;
	m_popupCardX = 260.0f;
	m_popupCardY = 100.0f;
	m_popupCardW = 760.0f;
	m_popupCardH = 520.0f;
	m_popupBtnX = 530.0f;
	m_popupBtnY = 552.0f;
	m_popupBtnW = 220.0f;
	m_popupBtnH = 48.0f;
	m_opPanelX = 16.0f;
	m_opPanelY = 124.0f;
	m_opPanelW = 296.0f;
	m_opPanelH = 698.0f;
	m_eventLogW = 420.0f;
	m_hudHeight = 114.0f;
	m_hoveredOpAction = PANEL_ACT_NONE;
	m_hoveredToolBtn = -1;

	m_speedSliderX = 950.0f;
	m_speedSliderY = 860.0f;
	m_speedSliderW = 130.0f;
	m_speedSliderH = 14.0f;
	m_isDraggingSpeed = false;

	m_scrubberX = 1100.0f;
	m_scrubberY = 860.0f;
	m_scrubberW = 470.0f;
	m_scrubberH = 14.0f;
	m_isDraggingScrubber = false;

	m_nextScreen = ScreenID::NONE;
	m_endDelayTimer = 0.0f;
	m_endTransitionSent = false;

	loadFont();
	loadBackground("act3.jpg");
	updateLayout(m_windowSize.x, m_windowSize.y);

	if (m_isEndlessScreen)
	{
		startCampaignLevel(99);
	}
	else
	{
		startCampaignLevel(10);
	}
}

GameplayScreen::~GameplayScreen()
{
	m_levelManager->setTreeMutatedCallbacks(nullptr, nullptr, nullptr);
	delete m_levelManager;
	delete m_bgSprite;
}

void GameplayScreen::bindScreens(CampaignScreen* campaign, ResultScreen* result, PlaceholderScreen* settings)
{
	m_campaignScreen = campaign;
	m_resultScreen = result;
	m_settingsScreen = settings;
}

void GameplayScreen::resetInteractionState()
{
	m_selectedNodeId = 0;
	m_hoveredNodeId = 0;
	m_hoveredHeapIndex = -1;
	m_isDraggingNode = false;
	m_draggedNodeId = 0;
	m_isDraggingToken = false;
	m_draggedTokenIndex = -1;
	m_isPanning = false;
	m_isDraggingScrubber = false;
	m_isDraggingSpeed = false;
	m_hoveredOpAction = PANEL_ACT_NONE;
	m_hoveredToolBtn = -1;
	if (m_levelManager != nullptr)
	{
		m_levelManager->setHeapSelectedIndex(-1);
	}
}

LevelManager* GameplayScreen::getLevelManager()
{
	return m_levelManager;
}

bool GameplayScreen::isAlarmActive() const
{
	return (m_levelManager != nullptr && m_levelManager->isLevelFailed()) ||
		m_alarmSound.getStatus() == sf::Sound::Playing;
}

void GameplayScreen::stopAlarmSound()
{
	if (m_alarmSoundLoaded && m_alarmSound.getStatus() != sf::Sound::Stopped)
	{
		m_alarmSound.stop();
	}
}

bool GameplayScreen::loadFont()
{
	const char* candidates[] = {
		"assets/Fonts/SuperShiny-0v0rG.ttf",
		"SuperShiny-0v0rG.ttf",
		"../assets/Fonts/SuperShiny-0v0rG.ttf",
		"../../assets/Fonts/SuperShiny-0v0rG.ttf",
		"assets/Fonts/WormholeTypewriter-q2P3d.ttf",
		"C:/Windows/Fonts/segoeui.ttf",
		"C:/Windows/Fonts/arial.ttf"
	};
	for (int i = 0; i < 7; i++)
	{
		if (gpFileExists(candidates[i]) && m_font.loadFromFile(candidates[i]))
		{
			m_fontLoaded = true;
			return true;
		}
	}
	return false;
}

bool GameplayScreen::loadBackground(const string& path)
{
	string candidates[4] = {
		path,
		"assets/Backgrounds/" + path,
		"../assets/Backgrounds/" + path,
		"../../assets/Backgrounds/" + path
	};
	for (int i = 0; i < 4; i++)
	{
		if (gpFileExists(candidates[i]) && m_bgTexture.loadFromFile(candidates[i]))
		{
			m_bgTexture.setSmooth(true);
			delete m_bgSprite;
			m_bgSprite = new sf::Sprite(m_bgTexture);
			m_hasBgTexture = true;
			return true;
		}
	}
	return false;
}

void GameplayScreen::startCampaignLevel(int levelId)
{
	stopAlarmSound();
	m_alarmPlayed = false;
	m_hasPreOpSnapshot = false;
	m_levelManager->startLevelById(levelId);
	resetInteractionState();
	m_showHintBanner = false;
	m_showAct25Cutscene = false;
	m_act25CutsceneDismissed = false;
	m_showInstructionPopup = true;
	m_popupBtnHovered = false;
	m_popupBtnPressed = false;
	m_isPaused = false;
	m_returningFromSettings = false;
	m_nextScreen = ScreenID::NONE;
	m_endDelayTimer = 0.0f;
	m_endTransitionSent = false;

	float defSpd = GameSettings::get().defaultAnimSpeed;
	m_animator.setPlaybackSpeed(defSpd);
	m_heapAnimator.setPlaybackSpeed(defSpd);

	refreshTreeLayout(false);
	fitTreeToView();
}

void GameplayScreen::refreshTreeLayout(bool animateFromPrevious)
{
	if (m_levelManager->isCurrentLevelHeap())
	{
		MaxHeap* heap = m_levelManager->getHeap();
		if (animateFromPrevious)
		{
			m_heapAnimator.startOperationAnimation(*heap, heap->getEventLog());
		}
		else
		{
			m_heapAnimator.snapToFinal(*heap);
		}
		m_heapLayout.computeLayout(
			m_heapAnimator.getDisplayValues(),
			m_heapAnimator.getDisplayTotalSize(),
			m_heapAnimator.getDisplayHeapSize(),
			640.0f, 185.0f, 760.0f);
		return;
	}

	if (animateFromPrevious)
	{
		m_animator.capturePreOperationPositions(m_layout);
	}
	if (m_levelManager->isCurrentLevelAct1())
	{
		m_layout.computeLayout(m_levelManager->getBinaryTree()->getRoot(), 640.0f, 165.0f, 72.0f, 102.0f);
	}
	else if (m_levelManager->isCurrentLevelAct2())
	{
		m_layout.computeLayout(m_levelManager->getBST()->getRoot(), 640.0f, 165.0f, 72.0f, 102.0f);
	}
	else
	{
		m_layout.computeLayout(*m_levelManager->getTree(), 640.0f, 165.0f, 72.0f, 102.0f);
	}
	if (animateFromPrevious)
	{
		m_animator.startOperationAnimation(m_layout, m_levelManager->getActiveTreeLog());
	}
	else
	{
		m_animator.snapToTarget(m_layout);
	}
}

void GameplayScreen::fitTreeToView()
{
	float minX = 0.0f, maxX = 0.0f, minY = 0.0f, maxY = 0.0f;
	if (m_levelManager->isCurrentLevelHeap())
	{
		m_heapLayout.getBounds(minX, maxX, minY, maxY);
	}
	else
	{
		m_layout.getBounds(minX, maxX, minY, maxY);
	}

	float leftEdge = m_opPanelX + m_opPanelW + 16.0f;
	float rightEdge = m_windowSize.x - m_eventLogW - 32.0f;
	float topEdge = m_hudHeight + 16.0f;
	float bottomEdge = m_windowSize.y - 78.0f;

	float canvasW = rightEdge - leftEdge;
	float canvasH = bottomEdge - topEdge;
	if (canvasW < 300.0f) canvasW = 300.0f;
	if (canvasH < 220.0f) canvasH = 220.0f;

	float treeW = (maxX - minX) + 170.0f;
	float treeH = (maxY - minY) + 190.0f;

	float scaleX = treeW / canvasW;
	float scaleY = treeH / canvasH;
	float scale = scaleX > scaleY ? scaleX : scaleY;
	if (scale < 0.85f) scale = 0.85f;
	if (scale > 25.0f) scale = 25.0f;

	m_zoomFactor = scale;
	m_treeView.setSize(m_windowSize.x * m_zoomFactor, m_windowSize.y * m_zoomFactor);

	float treeCX = (minX + maxX) * 0.5f;
	float treeCY = (minY + maxY) * 0.5f;
	float canvasCenterX = (leftEdge + rightEdge) * 0.5f;
	float canvasCenterY = (topEdge + bottomEdge) * 0.5f;

	float viewCX = treeCX - (canvasCenterX - m_windowSize.x * 0.5f) * m_zoomFactor;
	float viewCY = treeCY - (canvasCenterY - m_windowSize.y * 0.5f) * m_zoomFactor;
	m_treeView.setCenter(viewCX, viewCY);
}

void GameplayScreen::updateLayout(float winW, float winH)
{
	m_windowSize = sf::Vector2f(winW, winH);
	if (m_hasBgTexture && m_bgSprite != nullptr)
	{
		sf::Vector2u ts = m_bgTexture.getSize();
		if (ts.x > 0 && ts.y > 0)
		{
			m_bgSprite->setScale(winW / static_cast<float>(ts.x), winH / static_cast<float>(ts.y));
		}
	}

	m_treeView.setSize(winW * m_zoomFactor, winH * m_zoomFactor);

	m_hudHeight = 114.0f;
	m_opPanelX = 16.0f;
	m_opPanelY = m_hudHeight + 10.0f;
	m_opPanelW = 296.0f;
	m_opPanelH = winH - m_opPanelY - 78.0f;
	m_eventLogW = 420.0f;

	// Toolbar buttons along bottom bar
	const char* toolNames[MAX_TOOLBAR_BUTTONS] = {
		"UNDO (Z)", "REPLAY", "RESET", "HINT (H)", "PLAY/PAUSE", "< STEP", "STEP >", "SPEED"
	};
	float startX = 16.0f;
	float btnY = winH - 58.0f;
	for (int i = 0; i < MAX_TOOLBAR_BUTTONS; i++)
	{
		m_toolBtnW[i] = (i == 4) ? 132.0f : 106.0f;
		m_toolBtnH[i] = 44.0f;
		m_toolBtnX[i] = startX;
		m_toolBtnY[i] = btnY;
		m_toolBtnLabels[i] = toolNames[i];
		startX += m_toolBtnW[i] + 10.0f;
	}

	m_speedSliderX = startX + 12.0f;
	m_speedSliderY = btnY + 18.0f;
	m_speedSliderW = 115.0f;
	m_speedSliderH = 14.0f;

	m_scrubberX = m_speedSliderX + m_speedSliderW + 20.0f;
	m_scrubberY = btnY + 18.0f;
	m_scrubberW = winW - m_scrubberX - 24.0f;
	if (m_scrubberW < 140.0f) m_scrubberW = 140.0f;
	m_scrubberH = 14.0f;

	m_popupCardW = (winW - 80.0f < 900.0f) ? (winW - 80.0f) : 900.0f;
	m_popupCardH = (winH - 70.0f < 600.0f) ? (winH - 70.0f) : 600.0f;
	m_popupCardX = (winW - m_popupCardW) * 0.5f;
	m_popupCardY = (winH - m_popupCardH) * 0.5f;
	m_popupBtnW = 260.0f;
	m_popupBtnH = 56.0f;
	m_popupBtnX = m_popupCardX + (m_popupCardW - m_popupBtnW) * 0.5f;
	m_popupBtnY = m_popupCardY + m_popupCardH - 78.0f;
}

void GameplayScreen::executePanelAction(int actionId)
{
	if (actionId == PANEL_ACT_ROTATE_LEFT)
	{
		if (m_selectedNodeId != 0)
		{
			m_levelManager->handleManualRotation(m_selectedNodeId, true);
		}
	}
	else if (actionId == PANEL_ACT_ROTATE_RIGHT)
	{
		if (m_selectedNodeId != 0)
		{
			m_levelManager->handleManualRotation(m_selectedNodeId, false);
		}
	}
	else if (actionId == PANEL_ACT_UNDO)
	{
		if (m_levelManager->undoLastAction())
		{
			resetInteractionState();
			if (m_levelManager->isCurrentLevelHeap())
			{
				refreshTreeLayout(false);
			}
			else
			{
				m_animator.snapToTarget(m_layout);
			}
		}
	}
	else if (actionId == PANEL_ACT_RESET)
	{
		stopAlarmSound();
		m_alarmPlayed = false;
		m_hasPreOpSnapshot = false;
		m_endDelayTimer = 0.0f;
		m_endTransitionSent = false;
		m_showAct25Cutscene = false;
		m_act25CutsceneDismissed = false;
		m_levelManager->resetCurrentLevel();
		resetInteractionState();
		refreshTreeLayout(false);
		fitTreeToView();
	}
	else if (actionId == PANEL_ACT_HEAP_BUILD)
	{
		m_levelManager->handleHeapBuildAction();
	}
	else if (actionId == PANEL_ACT_HEAPIFY)
	{
		m_levelManager->handleHeapifyAction(m_levelManager->getHeapSelectedIndex());
	}
	else if (actionId == PANEL_ACT_HEAP_EXTRACT)
	{
		m_levelManager->handleHeapExtractMaxAction();
	}
	else if (actionId == PANEL_ACT_HEAP_SORT)
	{
		m_levelManager->handleHeapSortAction();
	}
	else if (actionId == PANEL_ACT_REPLAY)
	{
		if (m_levelManager->isCurrentLevelHeap())
		{
			m_heapAnimator.replay(m_levelManager->getHeap()->getEventLog());
		}
		else
		{
			m_animator.replay(m_layout, m_levelManager->getActiveTreeLog());
		}
	}
	else if (actionId == PANEL_ACT_ACT1_AUTO)
	{
		m_levelManager->handleAct1AutoStep();
	}
	else if (actionId == PANEL_ACT_ACT1_PREVIEW)
	{
		m_levelManager->handleAct1PreviewTraversal();
	}
	else if (actionId == PANEL_ACT_BUILD_PRE_IN)
	{
		m_levelManager->handleAct1Reconstruct(true);
		fitTreeToView();
	}
	else if (actionId == PANEL_ACT_BUILD_POST_IN)
	{
		m_levelManager->handleAct1Reconstruct(false);
		fitTreeToView();
	}
	else if (actionId == PANEL_ACT_REPORT_DIAM)
	{
		m_levelManager->handleAct1ReportDiameter();
	}
	else if (actionId == PANEL_ACT_AUTO_MIRROR)
	{
		m_levelManager->handleAct1AutoMirror();
	}
	else if (actionId == PANEL_ACT_ACT2_AUTO)
	{
		m_levelManager->handleAct2AutoStep();
	}
	else if (actionId == PANEL_ACT_REJECT_DUP)
	{
		m_levelManager->handleAct2RejectDuplicate();
	}
	else if (actionId == PANEL_ACT_DEL_LEAF)
	{
		m_levelManager->handleAct2DeleteCaseChoice(0);
	}
	else if (actionId == PANEL_ACT_DEL_ONE)
	{
		m_levelManager->handleAct2DeleteCaseChoice(1);
	}
	else if (actionId == PANEL_ACT_DEL_TWO)
	{
		m_levelManager->handleAct2DeleteCaseChoice(2);
	}
	else if (actionId == PANEL_ACT_RUN_RANGE)
	{
		m_levelManager->handleAct2RunRangeQuery();
	}
	else if (actionId == PANEL_ACT_IDENTIFY_LR)
	{
		m_levelManager->handleCaseIdentification(LR);
	}
	else if (actionId == PANEL_ACT_IDENTIFY_RL)
	{
		m_levelManager->handleCaseIdentification(RL);
	}
	else if (actionId == PANEL_ACT_PREDICT_NONE)
	{
		m_levelManager->handleRotationPrediction(NONE);
	}
	else if (actionId == PANEL_ACT_PREDICT_LL)
	{
		m_levelManager->handleRotationPrediction(LL);
	}
	else if (actionId == PANEL_ACT_PREDICT_RR)
	{
		m_levelManager->handleRotationPrediction(RR);
	}
	else if (actionId == PANEL_ACT_PREDICT_LR)
	{
		m_levelManager->handleRotationPrediction(LR);
	}
	else if (actionId == PANEL_ACT_PREDICT_RL)
	{
		m_levelManager->handleRotationPrediction(RL);
	}
	else if (actionId == PANEL_ACT_BOSS_AUTO)
	{
		m_levelManager->handleBossKthAutoStep();
	}
	else if (actionId == PANEL_ACT_BACK_TO_MAP)
	{
		const LevelDefinition* def = m_levelManager->getCurrentLevelDef();
		if (def != nullptr && def->mode == LEVEL_MODE_ENDLESS)
		{
			m_levelManager->saveEndlessRunToLeaderboard();
		}
		m_nextScreen = ScreenID::CAMPAIGN_MAP;
	}
}

void GameplayScreen::executeToolbarButton(int btnIndex)
{
	bool isHeap = m_levelManager->isCurrentLevelHeap();
	if (btnIndex == 0) // UNDO (Z)
	{
		executePanelAction(PANEL_ACT_UNDO);
	}
	else if (btnIndex == 1) // REPLAY
	{
		if (isHeap) m_heapAnimator.replay(m_levelManager->getHeap()->getEventLog());
		else m_animator.replay(m_layout, m_levelManager->getActiveTreeLog());
	}
	else if (btnIndex == 2) // RESET
	{
		executePanelAction(PANEL_ACT_RESET);
	}
	else if (btnIndex == 3) // HINT (H)
	{
		m_showHintBanner = !m_showHintBanner;
		if (m_showHintBanner)
		{
			m_levelManager->getScoreSystem().markHintUsed();
		}
	}
	else if (btnIndex == 4) // PLAY/PAUSE
	{
		if (isHeap) m_heapAnimator.togglePause();
		else m_animator.togglePause();
	}
	else if (btnIndex == 5) // < STEP
	{
		if (isHeap) m_heapAnimator.stepBackward(m_levelManager->getHeap()->getEventLog());
		else m_animator.stepBackward(m_levelManager->getActiveTreeLog());
	}
	else if (btnIndex == 6) // STEP >
	{
		if (isHeap) m_heapAnimator.stepForward(m_levelManager->getHeap()->getEventLog());
		else m_animator.stepForward(m_levelManager->getActiveTreeLog());
	}
	else if (btnIndex == 7) // SPEED cycle (0.5x -> 1.0x -> 2.0x -> 3.0x)
	{
		float cur = isHeap ? m_heapAnimator.getPlaybackSpeed() : m_animator.getPlaybackSpeed();
		float next = 1.0f;
		if (cur < 0.75f) next = 1.0f;
		else if (cur < 1.5f) next = 2.0f;
		else if (cur < 2.5f) next = 3.0f;
		else next = 0.5f;
		m_animator.setPlaybackSpeed(next);
		m_heapAnimator.setPlaybackSpeed(next);
	}
}

void GameplayScreen::update(float dt)
{
	if (m_isPaused)
	{
		m_pauseMenu.update(dt);
		if (m_pauseMenu.isCloseRequested())
		{
			int act = m_pauseMenu.getAction();
			m_isPaused = false;
			if (act == PauseAction::Restart)
			{
				executeToolbarButton(2);
			}
			else if (act == PauseAction::SaveGame)
			{
				GameSaveData data;
				AVLTree dummyTree;
				MaxHeap dummyHeap;
				m_levelManager->getSaveManager().loadGame("vault_save.txt", data, dummyTree, dummyHeap);
				m_levelManager->getSaveManager().saveGame("vault_save.txt", data,
					*m_levelManager->getTree(), *m_levelManager->getHeap());
				m_levelManager->setStatusMessage("Vault progress and state saved to vault_save.txt!");
			}
			else if (act == PauseAction::Settings)
			{
				if (m_settingsScreen != nullptr)
				{
					m_settingsScreen->setReturnScreen(m_isEndlessScreen ? ScreenID::ENDLESS : ScreenID::GAMEPLAY);
					m_returningFromSettings = true;
					m_nextScreen = ScreenID::SETTINGS;
				}
			}
			else if (act == PauseAction::QuitToMap)
			{
				executePanelAction(PANEL_ACT_BACK_TO_MAP);
			}
		}
		return;
	}

	if (m_showInstructionPopup || m_showAct25Cutscene)
	{
		return;
	}

	const LevelDefinition* def = m_levelManager->getCurrentLevelDef();
	if (def != nullptr && def->mode == LEVEL_MODE_ENDLESS)
	{
		m_levelManager->updateEndless(dt);
	}

	if (m_levelManager->updateStageTransition(dt))
	{
		resetInteractionState();
		fitTreeToView();
	}

	if (m_levelManager->isCurrentLevelHeap())
	{
		m_heapAnimator.update(dt, m_levelManager->getHeap()->getEventLog());
		m_heapLayout.computeLayout(
			m_heapAnimator.getDisplayValues(),
			m_heapAnimator.getDisplayTotalSize(),
			m_heapAnimator.getDisplayHeapSize(),
			640.0f, 185.0f, 760.0f);
	}
	else
	{
		m_animator.update(dt, m_levelManager->getActiveTreeLog());
	}

	// Check win / lose transitions (one-shot guarded by m_endTransitionSent)
	if (m_levelManager->isLevelWon() && !m_endTransitionSent)
	{
		// Wait for heap sort animation to finish playing before transitioning on Act 4 win
		if (!m_levelManager->isCurrentLevelHeap() || !m_heapAnimator.isAnimating())
		{
			m_endDelayTimer += dt;
		}
		if (m_endDelayTimer >= 0.95f)
		{
			// Manual §1.2: Narrative transition cutscene after defeating Act 2.5 Boss
			if (def != nullptr && def->mode == LEVEL_MODE_BST_BOSS && !m_act25CutsceneDismissed)
			{
				m_showAct25Cutscene = true;
				return;
			}

			m_endTransitionSent = true;
			const ScoreSystem& sc = m_levelManager->getScoreSystem();
			int stars = sc.calculateStars();
			int score = sc.calculateScore();
			int steps = sc.getAlarmSteps();
			int opt = sc.getOptimalSteps();
			int penalties = sc.getPenaltyCount();
			int curId = (def != nullptr) ? def->levelId : 10;
			int nextId = m_levelManager->getNextLevelId();
			bool isEndless = (def != nullptr && def->mode == LEVEL_MODE_ENDLESS);
			string lvlName = def != nullptr ? def->name : "ACT 3 LEVEL";
			string sortedArr = "";
			if (m_levelManager->isCurrentLevelHeap() && m_levelManager->getHeap()->getSortedCount() > 0)
			{
				sortedArr = (def != nullptr && def->mode == LEVEL_MODE_HEAP_BOSS)
					? m_levelManager->getSortedArrayString()
					: m_levelManager->getSortedSliceString();
			}
			string badge = m_levelManager->hasFinalVaultBadge() ? "Final Vault Unlocked" : "";

			if (m_campaignScreen != nullptr && def != nullptr)
			{
				m_campaignScreen->recordLevelCompletion(def->levelId, stars, score);
			}
			if (m_resultScreen != nullptr)
			{
				m_resultScreen->setResult(score, steps, opt, stars, lvlName.c_str(), penalties,
					true, curId, nextId, isEndless, this,
					sortedArr.c_str(), badge.c_str());
			}
			m_nextScreen = ScreenID::RESULT;
		}
	}
	else if (m_levelManager->isLevelFailed() && !m_endTransitionSent)
	{
		if (!m_alarmPlayed)
		{
			if (m_alarmSoundLoaded && GameSettings::get().sfxEnabled)
			{
				m_alarmSound.play();
			}
			m_alarmPlayed = true;
		}
		m_endDelayTimer += dt;
		if (m_endDelayTimer >= 0.95f)
		{
			m_endTransitionSent = true;
			const ScoreSystem& sc = m_levelManager->getScoreSystem();
			bool isEndless = (def != nullptr && def->mode == LEVEL_MODE_ENDLESS);
			int score = isEndless ? m_levelManager->calculateEndlessScore() : sc.calculateScore();
			int steps = sc.getAlarmSteps();
			int opt = sc.getOptimalSteps();
			int penalties = sc.getPenaltyCount();
			int curId = (def != nullptr) ? def->levelId : 10;
			int nextId = m_levelManager->getNextLevelId();
			string lvlName = def != nullptr ? def->name : "ACT 3 LEVEL";

			if (isEndless && m_campaignScreen != nullptr)
			{
				m_campaignScreen->recordLevelCompletion(99, 0, score);
			}
			if (m_resultScreen != nullptr)
			{
				m_resultScreen->setResult(score, steps, opt, 0, lvlName.c_str(), penalties,
					false, curId, nextId, isEndless, this);
			}
			m_nextScreen = ScreenID::RESULT;
		}
	}
}

void GameplayScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
	if (m_isPaused)
	{
		m_pauseMenu.handleEvent(event, window);
		return;
	}

	if (m_showInstructionPopup || m_showAct25Cutscene)
	{
		float btnR = m_popupBtnH * 0.5f;
		auto dismissOverlay = [&]() {
			if (m_showAct25Cutscene)
			{
				m_showAct25Cutscene = false;
				m_act25CutsceneDismissed = true;
			}
			else
			{
				m_showInstructionPopup = false;
			}
			m_popupBtnHovered = false;
			m_popupBtnPressed = false;
		};

		if (event.type == sf::Event::MouseMoved)
		{
			sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
			m_popupBtnHovered = UIProcedural::isPointInPill(mp.x, mp.y, m_popupBtnX, m_popupBtnY, m_popupBtnW, m_popupBtnH, btnR);
		}
		else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
		{
			sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
			m_popupBtnHovered = UIProcedural::isPointInPill(mp.x, mp.y, m_popupBtnX, m_popupBtnY, m_popupBtnW, m_popupBtnH, btnR);
			m_popupBtnPressed = m_popupBtnHovered;
		}
		else if (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Left)
		{
			sf::Vector2f mp = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
			bool inside = UIProcedural::isPointInPill(mp.x, mp.y, m_popupBtnX, m_popupBtnY, m_popupBtnW, m_popupBtnH, btnR);
			m_popupBtnHovered = inside;
			if (m_popupBtnPressed && inside)
			{
				dismissOverlay();
			}
			m_popupBtnPressed = false;
		}
		else if (event.type == sf::Event::KeyPressed)
		{
			if (event.key.code == sf::Keyboard::Return ||
				event.key.code == sf::Keyboard::Space ||
				event.key.code == sf::Keyboard::Escape)
			{
				dismissOverlay();
			}
		}
		return;
	}

	if (event.type == sf::Event::MouseMoved)
	{
		sf::Vector2f screenPos = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
		m_lastMouseScreenPos = screenPos;

		if (m_isDraggingToken)
		{
			m_dragTokenScreenPos = screenPos;
			return;
		}

		if (m_isDraggingSpeed)
		{
			float ratio = (screenPos.x - m_speedSliderX) / (m_speedSliderW > 1.0f ? m_speedSliderW : 1.0f);
			if (ratio < 0.0f) ratio = 0.0f;
			if (ratio > 1.0f) ratio = 1.0f;
			float spd = 0.25f + ratio * 2.75f;
			m_animator.setPlaybackSpeed(spd);
			m_heapAnimator.setPlaybackSpeed(spd);
			return;
		}

		// Check shared Operation Panel button hover
		PanelButtonRect buttons[MAX_PANEL_BUTTONS];
		int buttonCount = 0;
		m_renderer.computePanelButtons(*m_levelManager, m_font, m_selectedNodeId,
			m_opPanelX, m_opPanelY, m_opPanelW, m_opPanelH, buttons, buttonCount);
		m_hoveredOpAction = PANEL_ACT_NONE;
		for (int i = 0; i < buttonCount; i++)
		{
			if (screenPos.x >= buttons[i].x && screenPos.x <= buttons[i].x + buttons[i].w &&
				screenPos.y >= buttons[i].y && screenPos.y <= buttons[i].y + buttons[i].h)
			{
				m_hoveredOpAction = buttons[i].actionId;
				break;
			}
		}

		m_hoveredToolBtn = -1;
		for (int i = 0; i < MAX_TOOLBAR_BUTTONS; i++)
		{
			if (screenPos.x >= m_toolBtnX[i] && screenPos.x <= m_toolBtnX[i] + m_toolBtnW[i] &&
				screenPos.y >= m_toolBtnY[i] && screenPos.y <= m_toolBtnY[i] + m_toolBtnH[i])
			{
				m_hoveredToolBtn = i;
				break;
			}
		}

		if (m_isDraggingScrubber)
		{
			float p = (screenPos.x - m_scrubberX) / m_scrubberW;
			if (m_levelManager->isCurrentLevelHeap())
			{
				m_heapAnimator.setScrubberProgress(p, m_levelManager->getHeap()->getEventLog());
			}
			else
			{
				m_animator.setScrubberProgress(p, m_levelManager->getActiveTreeLog());
			}
			return;
		}

		sf::Vector2f worldPos = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y), m_treeView);
		if (m_isDraggingNode)
		{
			m_dragCurrentWorldPos = worldPos;
		}
		else if (m_isPanning)
		{
			int dx = event.mouseMove.x - m_panStartMouse.x;
			int dy = event.mouseMove.y - m_panStartMouse.y;
			m_treeView.setCenter(
				m_panStartCenter.x - static_cast<float>(dx) * m_zoomFactor,
				m_panStartCenter.y - static_cast<float>(dy) * m_zoomFactor);
		}
		else
		{
			if (m_levelManager->isCurrentLevelHeap())
			{
				m_hoveredHeapIndex = m_heapLayout.hitTestAny(worldPos.x, worldPos.y);
				m_hoveredNodeId = 0;
			}
			else
			{
				m_hoveredNodeId = m_layout.hitTestNode(worldPos.x, worldPos.y);
				m_hoveredHeapIndex = -1;
			}
		}
	}
	else if (event.type == sf::Event::MouseButtonPressed)
	{
		if (event.mouseButton.button == sf::Mouse::Left)
		{
			sf::Vector2f screenPos = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));

			// 1. Check shared Operation Panel buttons (Part 2.2, 2.3 & 4.3)
			PanelButtonRect buttons[MAX_PANEL_BUTTONS];
			int buttonCount = 0;
			m_renderer.computePanelButtons(*m_levelManager, m_font, m_selectedNodeId,
				m_opPanelX, m_opPanelY, m_opPanelW, m_opPanelH, buttons, buttonCount);
			for (int i = 0; i < buttonCount; i++)
			{
				if (screenPos.x >= buttons[i].x && screenPos.x <= buttons[i].x + buttons[i].w &&
					screenPos.y >= buttons[i].y && screenPos.y <= buttons[i].y + buttons[i].h)
				{
					if (buttons[i].enabled)
					{
						executePanelAction(buttons[i].actionId);
					}
					return;
				}
			}

			// 2. Check bottom toolbar buttons
			for (int i = 0; i < MAX_TOOLBAR_BUTTONS; i++)
			{
				if (screenPos.x >= m_toolBtnX[i] && screenPos.x <= m_toolBtnX[i] + m_toolBtnW[i] &&
					screenPos.y >= m_toolBtnY[i] && screenPos.y <= m_toolBtnY[i] + m_toolBtnH[i])
				{
					executeToolbarButton(i);
					return;
				}
			}

			// 3a. Check speed slider bar
			if (screenPos.x >= m_speedSliderX && screenPos.x <= m_speedSliderX + m_speedSliderW &&
				screenPos.y >= m_speedSliderY - 6.0f && screenPos.y <= m_speedSliderY + m_speedSliderH + 6.0f)
			{
				m_isDraggingSpeed = true;
				float ratio = (screenPos.x - m_speedSliderX) / (m_speedSliderW > 1.0f ? m_speedSliderW : 1.0f);
				if (ratio < 0.0f) ratio = 0.0f;
				if (ratio > 1.0f) ratio = 1.0f;
				float spd = 0.25f + ratio * 2.75f;
				m_animator.setPlaybackSpeed(spd);
				m_heapAnimator.setPlaybackSpeed(spd);
				return;
			}

			// 3b. Check scrubber bar
			if (screenPos.x >= m_scrubberX && screenPos.x <= m_scrubberX + m_scrubberW &&
				screenPos.y >= m_scrubberY - 6.0f && screenPos.y <= m_scrubberY + m_scrubberH + 6.0f)
			{
				m_isDraggingScrubber = true;
				float p = (screenPos.x - m_scrubberX) / m_scrubberW;
				if (m_levelManager->isCurrentLevelHeap())
				{
					m_heapAnimator.setScrubberProgress(p, m_levelManager->getHeap()->getEventLog());
				}
				else
				{
					m_animator.setScrubberProgress(p, m_levelManager->getActiveTreeLog());
				}
				return;
			}

			// 3c. Check Level 1.2 Room Token Tray on canvas bottom
			const LevelDefinition* curDef = m_levelManager->getCurrentLevelDef();
			if (curDef != nullptr && curDef->mode == LEVEL_MODE_RECONSTRUCT)
			{
				int tokCount = m_levelManager->getAct1TokenCount();
				if (tokCount > 0)
				{
					float leftEdge = m_opPanelX + m_opPanelW + 16.0f;
					float rightEdge = m_windowSize.x - m_eventLogW - 32.0f;
					float trayCenterX = (leftEdge + rightEdge) * 0.5f;
					float tokW = 54.0f, tokH = 42.0f, tokGap = 10.0f;
					float rowW = static_cast<float>(tokCount) * tokW + static_cast<float>(tokCount - 1) * tokGap;
					float startX = trayCenterX - rowW * 0.5f;
					float tokY = m_windowSize.y - 126.0f;
					for (int i = 0; i < tokCount; i++)
					{
						if (m_levelManager->isAct1TokenPlaced(i)) continue;
						float tx = startX + static_cast<float>(i) * (tokW + tokGap);
						if (screenPos.x >= tx && screenPos.x <= tx + tokW &&
							screenPos.y >= tokY && screenPos.y <= tokY + tokH)
						{
							m_isDraggingToken = true;
							m_draggedTokenIndex = i;
							m_dragTokenScreenPos = screenPos;
							return;
						}
					}
				}
			}

			// 4. Ignore clicks inside the Operation Panel background, Event Log background, or HUD/toolbar
			if (screenPos.x < m_opPanelX + m_opPanelW ||
				screenPos.x > m_windowSize.x - m_eventLogW - 16.0f ||
				screenPos.y < m_hudHeight ||
				screenPos.y > m_windowSize.y - 68.0f)
			{
				return;
			}

			// 5. Tree / Heap canvas click / drag start
			sf::Vector2f worldPos = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y), m_treeView);
			if (m_levelManager->isCurrentLevelHeap())
			{
				int hitIdx = m_heapLayout.hitTestAny(worldPos.x, worldPos.y);
				if (hitIdx >= 0)
				{
					m_levelManager->handleHeapIndexClick(hitIdx);
				}
				else
				{
					m_levelManager->setHeapSelectedIndex(-1);
					m_isPanning = true;
					m_panStartMouse = sf::Vector2i(event.mouseButton.x, event.mouseButton.y);
					m_panStartCenter = m_treeView.getCenter();
				}
				return;
			}

			int hitNode = m_layout.hitTestNode(worldPos.x, worldPos.y);
			m_selectedNodeId = hitNode;
			if (hitNode != 0)
			{
				const LevelDefinition* def = m_levelManager->getCurrentLevelDef();
				if (def != nullptr && (def->mode == LEVEL_MODE_BADGES || def->mode == LEVEL_MODE_BOSS_OS ||
					m_levelManager->isAct1Mode(def->mode) || m_levelManager->isAct2Mode(def->mode)))
				{
					m_levelManager->handleNodeClick(hitNode);
				}
				m_isDraggingNode = true;
				m_draggedNodeId = hitNode;
				m_dragStartWorldPos = worldPos;
				m_dragCurrentWorldPos = worldPos;
			}
			else
			{
				m_isPanning = true;
				m_panStartMouse = sf::Vector2i(event.mouseButton.x, event.mouseButton.y);
				m_panStartCenter = m_treeView.getCenter();
			}
		}
	}
	else if (event.type == sf::Event::MouseButtonReleased)
	{
		if (event.mouseButton.button == sf::Mouse::Left)
		{
			m_isDraggingScrubber = false;
			m_isDraggingSpeed = false;
			sf::Vector2f worldPos = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y), m_treeView);

			// Level 1.2 Room Token Drop onto Root Slot or Left/Right Child Slot
			if (m_isDraggingToken && m_draggedTokenIndex >= 0)
			{
				int tokKey = m_levelManager->getAct1TokenKey(m_draggedTokenIndex);
				m_isDraggingToken = false;
				m_draggedTokenIndex = -1;

				if (m_layout.getNodeCount() == 0)
				{
					// Root slot placement
					if (m_levelManager->handleAct1PlaceToken(tokKey, 0, true))
					{
						fitTreeToView();
					}
				}
				else
				{
					int bestParentId = 0;
					bool bestAsLeft = true;
					float bestDistSq = 56.0f * 56.0f;
					for (int i = 0; i < m_layout.getNodeCount(); i++)
					{
						const NodeVisualLayout* nl = m_layout.getNodeAt(i);
						if (nl == nullptr) continue;
						if (nl->leftId == 0)
						{
							float sx = nl->x - 52.0f;
							float sy = nl->y + 82.0f;
							float d2 = (worldPos.x - sx) * (worldPos.x - sx) + (worldPos.y - sy) * (worldPos.y - sy);
							if (d2 < bestDistSq) { bestDistSq = d2; bestParentId = nl->id; bestAsLeft = true; }
						}
						if (nl->rightId == 0)
						{
							float sx = nl->x + 52.0f;
							float sy = nl->y + 82.0f;
							float d2 = (worldPos.x - sx) * (worldPos.x - sx) + (worldPos.y - sy) * (worldPos.y - sy);
							if (d2 < bestDistSq) { bestDistSq = d2; bestParentId = nl->id; bestAsLeft = false; }
						}
					}
					if (bestParentId == 0)
					{
						int dropNode = m_layout.hitTestNode(worldPos.x, worldPos.y);
						const NodeVisualLayout* nl = (dropNode != 0) ? m_layout.findNodeById(dropNode) : nullptr;
						if (nl != nullptr)
						{
							bestParentId = nl->id;
							bestAsLeft = (worldPos.x < nl->x);
						}
					}
					if (bestParentId != 0)
					{
						m_levelManager->handleAct1PlaceToken(tokKey, bestParentId, bestAsLeft);
					}
				}
				return;
			}

			// Drag-to-rotate: drag a child/subtree onto its parent pivot OR drag pivot horizontally
			if (m_isDraggingNode && m_draggedNodeId != 0)
			{
				const LevelDefinition* def = m_levelManager->getCurrentLevelDef();
				bool allowDragRotate = (def != nullptr &&
					(def->mode == LEVEL_MODE_SINGLE_ROT ||
					 (def->mode == LEVEL_MODE_DOUBLE_ROT && m_levelManager->getDoubleRotStep() > 0)));
				if (allowDragRotate)
				{
					int dropTarget = m_layout.hitTestNode(worldPos.x, worldPos.y);
					const NodeVisualLayout* draggedLayout = m_layout.findNodeById(m_draggedNodeId);
					const NodeVisualLayout* targetLayout = (dropTarget != 0) ? m_layout.findNodeById(dropTarget) : nullptr;
					if (draggedLayout != nullptr && targetLayout != nullptr &&
						dropTarget != m_draggedNodeId && draggedLayout->parentId == dropTarget)
					{
						bool rotateLeft = (targetLayout->rightId == m_draggedNodeId);
						m_levelManager->handleManualRotation(dropTarget, rotateLeft);
					}
					else
					{
						float dx = worldPos.x - m_dragStartWorldPos.x;
						if (fabs(dx) > 24.0f && m_selectedNodeId != 0)
						{
							bool rotateLeft = (dx < 0.0f); // drag left => Rotate Left
							m_levelManager->handleManualRotation(m_selectedNodeId, rotateLeft);
						}
					}
				}
			}

			m_isDraggingNode = false;
			m_draggedNodeId = 0;
			m_isPanning = false;
		}
	}
	else if (event.type == sf::Event::MouseWheelScrolled)
	{
		sf::Vector2f screenPos = window.mapPixelToCoords(
			sf::Vector2i(event.mouseWheelScroll.x, event.mouseWheelScroll.y));
		if (screenPos.x < m_opPanelX + m_opPanelW ||
			screenPos.x > m_windowSize.x - m_eventLogW - 16.0f ||
			screenPos.y < m_hudHeight ||
			screenPos.y > m_windowSize.y - 68.0f)
		{
			return;
		}

		if (event.mouseWheelScroll.delta > 0)
		{
			m_zoomFactor *= 0.88f;
		}
		else if (event.mouseWheelScroll.delta < 0)
		{
			m_zoomFactor *= 1.14f;
		}
		if (m_zoomFactor < 0.4f) m_zoomFactor = 0.4f;
		if (m_zoomFactor > 25.0f) m_zoomFactor = 25.0f;
		m_treeView.setSize(m_windowSize.x * m_zoomFactor, m_windowSize.y * m_zoomFactor);
	}
	else if (event.type == sf::Event::KeyPressed)
	{
		if (event.key.code == sf::Keyboard::Escape)
		{
			m_isPaused = true;
			m_pauseMenu.onEnter();
		}
		else if (event.key.code == sf::Keyboard::Space)
		{
			executeToolbarButton(4); // Play/Pause
		}
		else if (event.key.code == sf::Keyboard::Left)
		{
			executeToolbarButton(5); // Step backward
		}
		else if (event.key.code == sf::Keyboard::Right)
		{
			executeToolbarButton(6); // Step forward
		}
		else if (event.key.code == sf::Keyboard::Z)
		{
			executePanelAction(PANEL_ACT_UNDO);
		}
		else if (event.key.code == sf::Keyboard::H)
		{
			executeToolbarButton(3); // Hint
		}
		else if (event.key.code == sf::Keyboard::F)
		{
			fitTreeToView();
		}
#ifdef _DEBUG
		else if (event.key.code == sf::Keyboard::Num1) startCampaignLevel(10); // 3.1
		else if (event.key.code == sf::Keyboard::Num2) startCampaignLevel(11); // 3.2
		else if (event.key.code == sf::Keyboard::Num3) startCampaignLevel(12); // 3.3
		else if (event.key.code == sf::Keyboard::Num4) startCampaignLevel(13); // 3.4
		else if (event.key.code == sf::Keyboard::Num5) startCampaignLevel(14); // 3.4B
		else if (event.key.code == sf::Keyboard::Num6) startCampaignLevel(15); // 3.5 Boss
		else if (event.key.code == sf::Keyboard::Num7) startCampaignLevel(99); // Endless
		else if (event.key.code == sf::Keyboard::F1) startCampaignLevel(20); // 4.1
		else if (event.key.code == sf::Keyboard::F2) startCampaignLevel(21); // 4.2
		else if (event.key.code == sf::Keyboard::F3) startCampaignLevel(22); // 4.3
		else if (event.key.code == sf::Keyboard::F4) startCampaignLevel(23); // 4.4
		else if (event.key.code == sf::Keyboard::F5) startCampaignLevel(24); // 4.5 Boss
#endif
	}
}

void GameplayScreen::drawHUD(sf::RenderWindow& window)
{
	sf::RectangleShape topBar(sf::Vector2f(m_windowSize.x, m_hudHeight));
	topBar.setPosition(0.0f, 0.0f);
	topBar.setFillColor(sf::Color(12, 16, 36, 225));
	topBar.setOutlineThickness(1.8f);
	topBar.setOutlineColor(sf::Color(250, 156, 223, 130));
	window.draw(topBar);

	if (!m_fontLoaded) return;

	const LevelDefinition* def = m_levelManager->getCurrentLevelDef();
	const ScoreSystem& sc = m_levelManager->getScoreSystem();

	sf::Text txt;
	txt.setFont(m_font);

	// Level name
	bool isHeap = m_levelManager->isCurrentLevelHeap();
	txt.setCharacterSize(GameFonts::scaleFont(20u));
	txt.setStyle(sf::Text::Bold);
	txt.setFillColor(sf::Color(250, 156, 223));
	string hudTitle = def != nullptr
		? (isHeap ? ("ACT 4 - THE HEAP FORTRESS  |  " + def->name) : def->name)
		: "ACT 3 - THE ARCHITECT'S WING";
	txt.setString(hudTitle);
	txt.setPosition(20.0f, 10.0f);
	window.draw(txt);

	// Objective (GartuxGrid letters + clean fallback digits/punctuation)
	if (def != nullptr)
	{
		GameFonts::drawGartuxText(window, "Objective: " + def->objective,
			20.0f, 46.0f, GameFonts::scaleFont(13u),
			sf::Color(195, 210, 245), sf::Text::Regular, m_font, false, false);
	}

	// Status message bar
	GameFonts::drawGartuxText(window, m_levelManager->getStatusMessage(),
		20.0f, 76.0f, GameFonts::scaleFont(14u),
		sf::Color(255, 220, 95), sf::Text::Bold, m_font, false, false);

	// Alarm Meter (top-right area)
	float meterW = 350.0f;
	float meterH = 28.0f;
	float meterX = m_windowSize.x - meterW - 22.0f;
	float meterY = 14.0f;

	int steps = sc.getAlarmSteps();
	int cap = sc.getAlarmCapacity();
	int opt = sc.getOptimalSteps();
	float ratio = cap > 0 ? static_cast<float>(steps) / static_cast<float>(cap) : 0.0f;
	if (ratio > 1.0f) ratio = 1.0f;

	sf::RectangleShape meterBg(sf::Vector2f(meterW, meterH));
	meterBg.setPosition(meterX, meterY);
	meterBg.setFillColor(sf::Color(28, 32, 58, 230));
	meterBg.setOutlineThickness(1.6f);
	meterBg.setOutlineColor(sf::Color(180, 195, 235, 195));
	window.draw(meterBg);

	sf::Color meterCol = ratio < 0.6f ? sf::Color(70, 220, 130)
		: (ratio < 0.85f ? sf::Color(245, 190, 50) : sf::Color(240, 65, 75));
	sf::RectangleShape meterFill(sf::Vector2f(meterW * ratio, meterH));
	meterFill.setPosition(meterX, meterY);
	meterFill.setFillColor(meterCol);
	window.draw(meterFill);

	GameFonts::drawGartuxText(window,
		"ALARM: " + to_string(steps) + " / " + to_string(cap) + " (Opt: " + to_string(opt) + ")",
		meterX + 10.0f, meterY + 5.0f, GameFonts::scaleFont(11u),
		sf::Color::White, sf::Text::Bold, m_font, false, false);

	// Score & Stars preview
	GameFonts::drawGartuxText(window,
		"SCORE: " + to_string(sc.calculateScore()) + "   STARS: " + to_string(sc.calculateStars()) + "/3",
		meterX, meterY + 38.0f, GameFonts::scaleFont(14u),
		sf::Color(255, 215, 75), sf::Text::Bold, m_font, false, false);

	// Duplicate Rejected visible banner
	if (m_levelManager->wasDuplicateRejected())
	{
		float bannerW = 480.0f;
		sf::RectangleShape dupBanner(sf::Vector2f(bannerW, 34.0f));
		dupBanner.setPosition(m_windowSize.x * 0.5f - bannerW * 0.5f, m_hudHeight + 8.0f);
		dupBanner.setFillColor(sf::Color(180, 30, 45, 240));
		dupBanner.setOutlineThickness(2.0f);
		dupBanner.setOutlineColor(sf::Color(255, 190, 190));
		window.draw(dupBanner);

		GameFonts::drawGartuxText(window,
			"DUPLICATE REJECTED: Key " + to_string(m_levelManager->getLastRejectedKey()) + " already exists!",
			m_windowSize.x * 0.5f - bannerW * 0.5f + 16.0f, m_hudHeight + 14.0f,
			GameFonts::scaleFont(13u), sf::Color::White, sf::Text::Bold, m_font, false, false);
	}

	// Hint banner (stacked cleanly below Duplicate banner when both are active)
	if (m_showHintBanner && def != nullptr)
	{
		float hintX = m_opPanelX + m_opPanelW + 16.0f;
		float hintY = m_hudHeight + (m_levelManager->wasDuplicateRejected() ? 48.0f : 8.0f);
		float hintW = m_windowSize.x - m_eventLogW - 32.0f - hintX;
		if (hintW < 420.0f) hintW = 420.0f;
		sf::RectangleShape hintBanner(sf::Vector2f(hintW, 36.0f));
		hintBanner.setPosition(hintX, hintY);
		hintBanner.setFillColor(sf::Color(35, 55, 95, 242));
		hintBanner.setOutlineThickness(1.6f);
		hintBanner.setOutlineColor(sf::Color(255, 215, 80));
		window.draw(hintBanner);

		GameFonts::drawGartuxText(window,
			"HINT (-1 Star Cap): " + def->hint,
			hintX + 12.0f, hintY + 6.0f,
			GameFonts::scaleFont(13u), sf::Color(255, 230, 130), sf::Text::Regular, m_font, false, false);
	}
}

void GameplayScreen::drawEventLogPanel(sf::RenderWindow& window)
{
	bool isHeap = m_levelManager->isCurrentLevelHeap();
	const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
	const sf::Font& subFont = (bodyFont != nullptr) ? *bodyFont : m_font;

	const unsigned int eventFontSize = GameFonts::scaleFont(isHeap ? 11u : 13u);
	const float rowStep = 26.0f;
	float panelY = m_opPanelY;
	float panelH = m_opPanelH;

	const EventLog& treeLog = m_levelManager->getActiveTreeLog();
	const HeapEventLog& heapLog = m_levelManager->getHeap()->getEventLog();

	int count = isHeap ? heapLog.getCount() : treeLog.getCount();
	int activeIdx = isHeap ? m_heapAnimator.getCurrentEventIndex() : m_animator.getCurrentEventIndex();
	int maxLines = static_cast<int>((panelH - 78.0f) / rowStep);
	if (maxLines < 1) maxLines = 1;
	int startIdx = 0;
	if (count > maxLines)
	{
		startIdx = activeIdx - maxLines / 2;
		if (startIdx < 0) startIdx = 0;
		if (startIdx + maxLines > count) startIdx = count - maxLines;
	}

	float panelW = m_eventLogW;
	float panelX = m_windowSize.x - panelW - 16.0f;

	sf::RectangleShape panel(sf::Vector2f(panelW, panelH));
	panel.setPosition(panelX, panelY);
	panel.setFillColor(sf::Color(18, 22, 46, 225));
	panel.setOutlineThickness(1.8f);
	panel.setOutlineColor(sf::Color(250, 156, 223, 145));
	window.draw(panel);

	if (!m_fontLoaded) return;

	sf::Text txt;
	txt.setFont(subFont);
	txt.setCharacterSize(GameFonts::scaleFont(14u));
	txt.setStyle(sf::Text::Bold);
	txt.setFillColor(sf::Color(250, 156, 223));
	txt.setString("EVENT LOG (" + to_string(count) + ")");
	txt.setPosition(panelX + 14.0f, panelY + 10.0f);
	window.draw(txt);

	int dropped = isHeap ? heapLog.getDroppedCount() : treeLog.getDroppedCount();
	sf::Color dropCol = (dropped == 0) ? sf::Color(130, 225, 160) : sf::Color(255, 90, 90);
	string summaryStr;
	if (isHeap)
	{
		summaryStr = "Dropped: " + to_string(dropped) +
			" | HeapSize: " + to_string(m_levelManager->getHeap()->getHeapSize()) +
			" | Sorted: " + to_string(m_levelManager->getHeap()->getSortedCount());
	}
	else if (m_levelManager->isCurrentLevelAct1())
	{
		summaryStr = "Dropped: " + to_string(dropped) +
			" | Nodes: " + to_string(m_levelManager->getBinaryTree()->countNodes()) +
			" | Height: " + to_string(m_levelManager->getBinaryTree()->getHeight());
	}
	else if (m_levelManager->isCurrentLevelAct2())
	{
		summaryStr = "Dropped: " + to_string(dropped) +
			" | Nodes: " + to_string(m_levelManager->getBST()->countNodes()) +
			" | Height: " + to_string(m_levelManager->getBST()->getHeight());
	}
	else
	{
		summaryStr = "Dropped: " + to_string(dropped) +
			" | Last Rot: " + m_levelManager->getTree()->rotationName(m_levelManager->getTree()->getLastRotation());
	}
	GameFonts::drawGartuxText(window, summaryStr,
		panelX + 14.0f, panelY + 38.0f, GameFonts::scaleFont(11u),
		dropCol, sf::Text::Regular, m_font, false, false);

	float rowY = panelY + 66.0f;
	for (int i = startIdx; i < count && (i - startIdx) < maxLines; i++)
	{
		string desc = "";
		if (isHeap)
		{
			const HeapEvent* hev = heapLog.getEvent(i);
			if (hev == nullptr) continue;
			desc = m_heapAnimator.formatEventDescription(hev);
		}
		else
		{
			const AVLTreeEvent* ev = treeLog.getEvent(i);
			if (ev == nullptr) continue;
			desc = m_animator.formatEventDescription(ev, m_layout);
		}

		bool isCurrent = (i == activeIdx);
		if (isCurrent)
		{
			sf::RectangleShape hi(sf::Vector2f(panelW - 18.0f, rowStep - 2.0f));
			hi.setPosition(panelX + 9.0f, rowY - 1.0f);
			hi.setFillColor(sf::Color(70, 110, 180, 150));
			window.draw(hi);
		}

		GameFonts::drawGartuxText(window, to_string(i + 1) + ". " + desc,
			panelX + 14.0f, rowY, eventFontSize,
			isCurrent ? sf::Color(120, 225, 255) : sf::Color(210, 220, 245),
			isCurrent ? sf::Text::Bold : sf::Text::Regular, m_font, false, false);
		rowY += rowStep;
	}
}

void GameplayScreen::drawToolbar(sf::RenderWindow& window)
{
	float barH = 68.0f;
	sf::RectangleShape bottomBar(sf::Vector2f(m_windowSize.x, barH));
	bottomBar.setPosition(0.0f, m_windowSize.y - barH);
	bottomBar.setFillColor(sf::Color(12, 16, 36, 235));
	bottomBar.setOutlineThickness(1.8f);
	bottomBar.setOutlineColor(sf::Color(250, 156, 223, 130));
	window.draw(bottomBar);

	if (!m_fontLoaded) return;

	sf::Text txt;
	const sf::Font* smallFont = GameFonts::gartuxGridFont();
	const sf::Font* bodyFont = (smallFont != nullptr) ? smallFont : GameFonts::manlineSlabsFont();
	txt.setFont(bodyFont != nullptr ? *bodyFont : m_font);

	for (int i = 0; i < MAX_TOOLBAR_BUTTONS; i++)
	{
		bool hov = (m_hoveredToolBtn == i);
		float bx = m_toolBtnX[i];
		float by = m_toolBtnY[i];
		float bw = m_toolBtnW[i];
		float bh = m_toolBtnH[i];
		float br = bh * 0.5f;

		sf::Color fillL = hov ? sf::Color(168, 82, 198, 212) : sf::Color(68, 46, 114, 158);
		sf::Color fillR = hov ? sf::Color(225, 114, 215, 222) : sf::Color(46, 36, 86, 178);
		sf::Color outL  = hov ? sf::Color(245, 200, 90, 245) : sf::Color(215, 145, 232, 190);
		sf::Color outR  = hov ? sf::Color(255, 238, 250, 245) : sf::Color(175, 125, 215, 175);

		if (hov)
		{
			UIProcedural::buildRoundedRectangleOutline(m_toolBtnGlowVA,
				bx - 3.5f, by - 3.5f, bw + 7.0f, bh + 7.0f, br + 3.5f, 4.5f,
				sf::Color(250, 156, 223, 76), sf::Color(245, 200, 90, 76), 10);
			window.draw(m_toolBtnGlowVA);
		}

		// Frosted glass pill body
		UIProcedural::buildRoundedRectangle(m_toolBtnBodyVA, bx, by, bw, bh, br, fillL, fillR, 10);
		window.draw(m_toolBtnBodyVA);

		// Upper glass sheen highlight
		float sheenH = bh * 0.44f;
		sf::Uint8 sheenA = hov ? 50u : 34u;
		UIProcedural::buildRoundedRectangle(m_toolBtnSheenVA,
			bx + 2.0f, by + 1.5f, bw - 4.0f, sheenH, sheenH * 0.5f,
			sf::Color(255, 248, 255, sheenA), sf::Color(255, 248, 255, static_cast<sf::Uint8>(sheenA / 3u)), 10);
		window.draw(m_toolBtnSheenVA);

		// Crisp glowing rounded border
		UIProcedural::buildRoundedRectangleOutline(m_toolBtnOutlineVA,
			bx, by, bw, bh, br, hov ? 2.0f : 1.4f, outL, outR, 10);
		window.draw(m_toolBtnOutlineVA);

		bool isHeap = m_levelManager->isCurrentLevelHeap();
		string label = m_toolBtnLabels[i];
		if (i == 4)
		{
			bool isPausedNow = isHeap ? m_heapAnimator.isPaused() : m_animator.isPaused();
			label = isPausedNow ? "PLAY (SPC)" : "PAUSE (SPC)";
		}
		else if (i == 7)
		{
			float spd = isHeap ? m_heapAnimator.getPlaybackSpeed() : m_animator.getPlaybackSpeed();
			int spdTen = static_cast<int>(spd * 10.0f + 0.5f);
			label = "SPD " + to_string(spdTen / 10) + "." + to_string(spdTen % 10) + "x";
		}

		GameFonts::drawGartuxText(window, label,
			bx + bw * 0.5f, by + bh * 0.5f, GameFonts::scaleFont(11u),
			sf::Color::White, sf::Text::Bold, m_font, true, true);
	}

	// Draggable Speed Slider (0.25x..3.0x)
	sf::RectangleShape spdBg(sf::Vector2f(m_speedSliderW, m_speedSliderH));
	spdBg.setPosition(m_speedSliderX, m_speedSliderY);
	spdBg.setFillColor(sf::Color(35, 42, 72, 230));
	spdBg.setOutlineThickness(1.2f);
	spdBg.setOutlineColor(sf::Color(170, 185, 230, 185));
	window.draw(spdBg);

	float curSpd = m_levelManager->isCurrentLevelHeap()
		? m_heapAnimator.getPlaybackSpeed()
		: m_animator.getPlaybackSpeed();
	float spdRatio = (curSpd - 0.25f) / 2.75f;
	if (spdRatio < 0.0f) spdRatio = 0.0f;
	if (spdRatio > 1.0f) spdRatio = 1.0f;
	sf::RectangleShape spdFill(sf::Vector2f(m_speedSliderW * spdRatio, m_speedSliderH));
	spdFill.setPosition(m_speedSliderX, m_speedSliderY);
	spdFill.setFillColor(sf::Color(245, 200, 90, 235));
	window.draw(spdFill);

	GameFonts::drawGartuxText(window, "SPEED SLIDER",
		m_speedSliderX, m_speedSliderY - 19.0f, GameFonts::scaleFont(10u),
		sf::Color(195, 210, 245), sf::Text::Regular, m_font, false, false);

	// Scrubber bar
	sf::RectangleShape scrubBg(sf::Vector2f(m_scrubberW, m_scrubberH));
	scrubBg.setPosition(m_scrubberX, m_scrubberY);
	scrubBg.setFillColor(sf::Color(35, 42, 72, 230));
	scrubBg.setOutlineThickness(1.2f);
	scrubBg.setOutlineColor(sf::Color(170, 185, 230, 185));
	window.draw(scrubBg);

	float prog = m_levelManager->isCurrentLevelHeap()
		? m_heapAnimator.getScrubberProgress()
		: m_animator.getScrubberProgress();
	sf::RectangleShape scrubFill(sf::Vector2f(m_scrubberW * prog, m_scrubberH));
	scrubFill.setPosition(m_scrubberX, m_scrubberY);
	scrubFill.setFillColor(sf::Color(250, 156, 223, 235));
	window.draw(scrubFill);

	GameFonts::drawGartuxText(window, "SCRUBBER / REPLAY BAR (Drag to scrub events)",
		m_scrubberX, m_scrubberY - 19.0f, GameFonts::scaleFont(10u),
		sf::Color(195, 210, 245), sf::Text::Regular, m_font, false, false);
}

void GameplayScreen::drawInstructionPopup(sf::RenderWindow& window)
{
	if (!m_fontLoaded) return;

	const LevelDefinition* def = m_levelManager->getCurrentLevelDef();
	int mode = (def != nullptr) ? def->mode : LEVEL_MODE_BADGES;
	string levelTitle = (def != nullptr && !def->name.empty()) ? def->name : "ACT 3 - THE ARCHITECT'S WING";

	const sf::Font* subtitleFontPtr = GameFonts::manlineSlabsFont();
	const sf::Font& subtitleFont = (subtitleFontPtr != nullptr) ? *subtitleFontPtr : m_font;

	float cx = m_popupCardX;
	float cy = m_popupCardY;
	float cw = m_popupCardW;
	float ch = m_popupCardH;
	float cardR = 22.0f;

	// Solid outer frame (fully opaque, alpha = 255)
	sf::VertexArray outerFrameVA;
	UIProcedural::buildRoundedRectangle(outerFrameVA,
		cx - 6.0f, cy - 6.0f, cw + 12.0f, ch + 12.0f, cardR + 4.0f,
		sf::Color(10, 13, 28, 255), sf::Color(10, 13, 28, 255), 14);
	window.draw(outerFrameVA);

	// Solid card body (fully opaque indigo-navy gradient matching theme)
	sf::VertexArray cardBodyVA;
	UIProcedural::buildRoundedRectangle(cardBodyVA,
		cx, cy, cw, ch, cardR,
		sf::Color(18, 22, 48, 255), sf::Color(28, 32, 66, 255), 14);
	window.draw(cardBodyVA);

	// Solid neon-orchid border outline (fully opaque)
	sf::VertexArray cardOutlineVA;
	UIProcedural::buildRoundedRectangleOutline(cardOutlineVA,
		cx, cy, cw, ch, cardR, 3.0f,
		sf::Color(250, 156, 223, 255), sf::Color(185, 90, 205, 255), 14);
	window.draw(cardOutlineVA);

	float centerX = cx + cw * 0.5f;

	// Subheading ("HOW TO PLAY") in ManlineSlabs
	sf::Text heading("HOW TO PLAY", subtitleFont, GameFonts::scaleFont(30u));
	heading.setStyle(sf::Text::Bold);
	heading.setFillColor(sf::Color(250, 156, 223, 255));
	sf::FloatRect hb = heading.getLocalBounds();
	heading.setOrigin(hb.left + hb.width * 0.5f, hb.top);
	heading.setPosition(centerX, cy + 22.0f);
	window.draw(heading);

	// Level Name Subtitle in vault gold
	sf::Text sub(levelTitle, subtitleFont, GameFonts::scaleFont(17u));
	sub.setStyle(sf::Text::Bold);
	sub.setFillColor(sf::Color(255, 215, 75, 255));
	sf::FloatRect sb = sub.getLocalBounds();
	sub.setOrigin(sb.left + sb.width * 0.5f, sb.top);
	sub.setPosition(centerX, cy + 70.0f);
	window.draw(sub);

	// Solid divider line
	sf::RectangleShape divider(sf::Vector2f(cw - 76.0f, 2.0f));
	divider.setPosition(cx + 38.0f, cy + 104.0f);
	divider.setFillColor(sf::Color(140, 66, 157, 255));
	window.draw(divider);

	// Mission Instructions inner box (fully opaque deep navy)
	float boxX = cx + 36.0f;
	float boxW = cw - 72.0f;
	float missionBoxY = cy + 120.0f;
	float missionBoxH = 216.0f;

	sf::RectangleShape missionBox(sf::Vector2f(boxW, missionBoxH));
	missionBox.setPosition(boxX, missionBoxY);
	missionBox.setFillColor(sf::Color(12, 16, 36, 255));
	missionBox.setOutlineThickness(2.0f);
	missionBox.setOutlineColor(sf::Color(140, 66, 157, 255));
	window.draw(missionBox);

	sf::Text secHdr("MISSION INSTRUCTIONS", subtitleFont, GameFonts::scaleFont(14u));
	secHdr.setStyle(sf::Text::Bold);
	secHdr.setFillColor(sf::Color(250, 156, 223, 255));
	secHdr.setPosition(boxX + 20.0f, missionBoxY + 14.0f);
	window.draw(secHdr);

	string missionLines[4];
	if (mode == LEVEL_MODE_BADGES)
	{
		missionLines[0] = "- Every room displays its Balance Factor: BF = height(left) - height(right).";
		missionLines[1] = "- GREEN [OK] means balanced (-1, 0, or +1). RED [!] means AVL violation.";
		missionLines[2] = "- Left-click ALL RED unbalanced rooms to tag them and clear the wing.";
		missionLines[3] = "- Clicking a balanced room raises the Alarm Meter by +1 step!";
	}
	else if (mode == LEVEL_MODE_SINGLE_ROT)
	{
		missionLines[0] = "- Fix each unbalanced vault using a single LL (Right) or RR (Left) rotation.";
		missionLines[1] = "- Click the gold-ringed pivot room, then click Rotate Left or Rotate Right.";
		missionLines[2] = "- Or drag the heavy child onto the pivot (or drag the pivot left/right).";
		missionLines[3] = "- Wrong pivot or rotation direction adds +2 Alarm and -50 points!";
	}
	else if (mode == LEVEL_MODE_DOUBLE_ROT)
	{
		missionLines[0] = "- Step 1: Identify the imbalance case first (click Identify LR or RL).";
		missionLines[1] = "- Step 2: Select the child pivot (gold ring) and apply the 1st rotation.";
		missionLines[2] = "- Step 3: Select the upper pivot (gold ring) and apply the 2nd rotation.";
		missionLines[3] = "- Rotating before identifying or picking wrong triggers +2 Alarm & -50 pts!";
	}
	else if (mode == LEVEL_MODE_PREDICT)
	{
		missionLines[0] = "- Check the upcoming 'Next key' shown in the left Operation Panel.";
		missionLines[1] = "- Trace where it will insert and predict: NONE, LL, RR, LR, or RL.";
		missionLines[2] = "- After your prediction, the vault inserts and auto-repairs with animation.";
		missionLines[3] = "- Wrong rotation predictions add +2 Alarm and -50 points!";
	}
	else if (mode == LEVEL_MODE_BOSS_OS)
	{
		missionLines[0] = "- Steal the k-th most valuable treasure in O(log n) steps using subtree sizes.";
		missionLines[1] = "- k-th most valuable = (total size - k + 1)-th smallest key in the AVL tree.";
		missionLines[2] = "- Compare target index with (left->size + 1) and click each room on the path.";
		missionLines[3] = "- Between waves, the Boss mutates the vault and validates sizes after rotations!";
	}
	else if (mode == LEVEL_MODE_HEAP_BUILD)
	{
		missionLines[0] = "- Build a valid Max Heap: every parent must be >= both of its children.";
		missionLines[1] = "- Click a red violating parent [!] and its LARGER child (Tree or Array) to swap.";
		missionLines[2] = "- Both Heap Tree View and Array View stay synchronised on every swap.";
		missionLines[3] = "- Invalid swaps (non-parent-child or wrong child) add +1 Alarm penalty!";
	}
	else if (mode == LEVEL_MODE_HEAP_REPAIR)
	{
		missionLines[0] = "- Repair the deliberately disturbed Max Heap using sift-up and sift-down.";
		missionLines[1] = "- Stage 1: Sift the oversized leaf UP toward the root. Stage 2: Sift root DOWN.";
		missionLines[2] = "- Click parent-child pairs to swap manually, or select the faulty node + Heapify.";
		missionLines[3] = "- Invalid swaps or unnecessary Heapify calls trigger +1 Alarm penalty!";
	}
	else if (mode == LEVEL_MODE_HEAP_EXTRACT)
	{
		missionLines[0] = "- Click Extract Max to swap the root [MAX] into the gold SORTED REGION.";
		missionLines[1] = "- After each extraction, the active heap shrinks by 1 and must be repaired!";
		missionLines[2] = "- Restore the Max Heap property via swaps or Heapify BEFORE extracting again.";
		missionLines[3] = "- Attempting an invalid extraction while violations exist adds +1 Alarm!";
	}
	else if (mode == LEVEL_MODE_HEAP_RACE)
	{
		missionLines[0] = "- Beat the alarm! Build the Max Heap and complete 5 Extract + Heapify rounds.";
		missionLines[1] = "- Every valid swap or extraction costs 1 step; avoid wasted moves!";
		missionLines[2] = "- Watch the Active Heap shrink as extracted maxima fill the Sorted Region.";
		missionLines[3] = "- Invalid swaps or invalid extractions raise the Alarm Meter by +1 step!";
	}
	else if (mode == LEVEL_MODE_TRAVERSAL)
	{
		missionLines[0] = "- Guards patrol the vault in Preorder, Inorder, Postorder, or Level-order.";
		missionLines[1] = "- Check the required traversal order in the Operation Panel on the left.";
		missionLines[2] = "- Click each room in the exact sequence the patrol will visit them.";
		missionLines[3] = "- Clicking a room out of order raises the Alarm Meter by +1 step!";
	}
	else if (mode == LEVEL_MODE_RECONSTRUCT)
	{
		missionLines[0] = "- Stage 1 provides Preorder + Inorder; Stage 2 provides Postorder + Inorder.";
		missionLines[1] = "- Inspect the traversal sequences shown in the Operation Panel.";
		missionLines[2] = "- Click [Build Pre+In] or [Build Post+In] to reconstruct the hidden tree.";
		missionLines[3] = "- Choosing the wrong reconstruction method triggers a +1 Alarm penalty!";
	}
	else if (mode == LEVEL_MODE_HEIGHT_DIAMETER)
	{
		missionLines[0] = "- Alarm spreads upward from leaves (height = 1) toward the root.";
		missionLines[1] = "- Click rooms bottom-up (children before parent) to verify each height.";
		missionLines[2] = "- Height(node) = 1 + max(height(left), height(right)).";
		missionLines[3] = "- Once all heights are verified, click [Report Diameter] to clear the wing!";
	}
	else if (mode == LEVEL_MODE_LCA_PATH)
	{
		missionLines[0] = "- Two escape routes start at the gold-ringed target rooms.";
		missionLines[1] = "- Phase 1: Click their Lowest Common Ancestor (lowest shared meeting room).";
		missionLines[2] = "- Phase 2: Trace the escape path from Target A through the LCA to Target B.";
		missionLines[3] = "- Clicking a wrong room adds +1 Alarm step!";
	}
	else if (mode == LEVEL_MODE_MIRROR)
	{
		missionLines[0] = "- Invert the vault blueprint so the tree equals the mirror of the original.";
		missionLines[1] = "- Click internal rooms bottom-up to swap their left & right subtrees.";
		missionLines[2] = "- Or click [Auto Mirror] in the Operation Panel to watch recursive inversion.";
		missionLines[3] = "- You can Undo any swap with [Z] or Reset at any time.";
	}
	else if (mode == LEVEL_MODE_BST_SEARCH)
	{
		missionLines[0] = "- Search the Binary Search Tree: smaller keys go LEFT, larger go RIGHT.";
		missionLines[1] = "- Check the Target Key in the Operation Panel and start from the root.";
		missionLines[2] = "- Click each room along the search path; alarm counts comparisons.";
		missionLines[3] = "- Picking the wrong branch adds +1 Alarm penalty!";
	}
	else if (mode == LEVEL_MODE_BST_INSERT)
	{
		missionLines[0] = "- Stash each incoming treasure key into the BST along its sorted path.";
		missionLines[1] = "- Navigate left/right from the root to the parent leaf slot to insert.";
		missionLines[2] = "- No duplicates allowed! Click [Reject Duplicate] if the key already exists.";
		missionLines[3] = "- Wrong branches or wrong duplicate calls add +1 Alarm penalty!";
	}
	else if (mode == LEVEL_MODE_BST_DELETE)
	{
		missionLines[0] = "- Delete each gold-highlighted target room without breaking BST ordering.";
		missionLines[1] = "- Inspect its children and choose: Case Leaf, Case 1 Child, or Case 2 Children.";
		missionLines[2] = "- Two-child deletion highlights the inorder successor and swaps values.";
		missionLines[3] = "- Selecting the wrong deletion case adds +1 Alarm penalty!";
	}
	else if (mode == LEVEL_MODE_BST_RANGE)
	{
		missionLines[0] = "- Raid every room whose key falls inside the target range [lo, hi].";
		missionLines[1] = "- Subtrees pruned outside [lo, hi] are greyed out [SKIP] — do not click them!";
		missionLines[2] = "- Click all valid rooms in range (or click [Run Range Query] to animate).";
		missionLines[3] = "- Avoiding greyed-out pruned subtrees awards bonus points!";
	}
	else if (mode == LEVEL_MODE_BST_BOSS)
	{
		missionLines[0] = "- BOSS: Deliveries arrived in sorted order, turning the BST into a corridor!";
		missionLines[1] = "- Tree height degenerated to n — every search now takes O(n) steps!";
		missionLines[2] = "- Navigate down the skewed chain to steal key 70 before alarm fills.";
		missionLines[3] = "- Clear this wing to unlock Act 3 and discover AVL self-balancing!";
	}
	else if (mode == LEVEL_MODE_HEAP_BOSS)
	{
		missionLines[0] = "- FINAL VAULT BOSS: Execute the complete Heap Sort workflow independently!";
		missionLines[1] = "- Phase 1: Build a valid Max Heap. Phase 2: Repeatedly Extract Max & repair.";
		missionLines[2] = "- The final vault unlocks ONLY when the entire array is sorted ascending.";
		missionLines[3] = "- Complete it within the alarm limit to earn the 'Final Vault Unlocked' badge!";
	}
	else
	{
		missionLines[0] = "- Survive an accelerating stream of mixed AVL insertions and deletions.";
		missionLines[1] = "- Predict the rotation (NONE, LL, RR, LR, RL) before the timer bar fills.";
		missionLines[2] = "- Speed ramps up every 3 operations while the tree must stay valid.";
		missionLines[3] = "- Your survival time and score are saved to the Leaderboard when the run ends!";
	}

	for (int i = 0; i < 4; i++)
	{
		GameFonts::drawGartuxText(window, missionLines[i], boxX + 20.0f,
			missionBoxY + 48.0f + static_cast<float>(i) * 38.0f,
			GameFonts::scaleFont(14u), sf::Color(232, 238, 255, 255),
			sf::Text::Regular, m_font);
	}

	// Controls & Alarm box (fully opaque deep navy)
	float ctrlBoxY = cy + 350.0f;
	float ctrlBoxH = 152.0f;

	sf::RectangleShape ctrlBox(sf::Vector2f(boxW, ctrlBoxH));
	ctrlBox.setPosition(boxX, ctrlBoxY);
	ctrlBox.setFillColor(sf::Color(12, 16, 36, 255));
	ctrlBox.setOutlineThickness(2.0f);
	ctrlBox.setOutlineColor(sf::Color(140, 66, 157, 255));
	window.draw(ctrlBox);

	secHdr.setString("CONTROLS & ALARM RULES");
	secHdr.setFillColor(sf::Color(255, 215, 75, 255));
	secHdr.setPosition(boxX + 20.0f, ctrlBoxY + 12.0f);
	window.draw(secHdr);

	const char* ctrlLines[3] = {
		"- Hover any room to inspect Key, Height, Balance Factor, Size & Depth.",
		"- Wheel: Zoom  |  Drag Background: Pan  |  F: Fit  |  Z: Undo  |  H: Hint",
		"- Space: Play/Pause  |  Left/Right: Step Events  |  ESC: Pause Menu"
	};
	for (int i = 0; i < 3; i++)
	{
		GameFonts::drawGartuxText(window, ctrlLines[i], boxX + 20.0f,
			ctrlBoxY + 46.0f + static_cast<float>(i) * 33.0f,
			GameFonts::scaleFont(13u), sf::Color(210, 222, 248, 255),
			sf::Text::Regular, m_font);
	}

	// GOT IT! pill button (fully opaque theme gradient)
	float bx = m_popupBtnX;
	float by = m_popupBtnY;
	float bw = m_popupBtnW;
	float bh = m_popupBtnH;
	if (m_popupBtnPressed)
	{
		bx += 1.5f;
		by += 1.5f;
		bw -= 3.0f;
		bh -= 3.0f;
	}
	float br = bh * 0.5f;

	sf::Color btnL = m_popupBtnHovered ? sf::Color(170, 85, 192, 255) : sf::Color(140, 66, 157, 255);
	sf::Color btnR = m_popupBtnHovered ? sf::Color(235, 125, 222, 255) : sf::Color(211, 100, 197, 255);
	sf::Color btnOut = m_popupBtnHovered ? sf::Color(255, 245, 252, 255) : sf::Color(250, 156, 223, 255);

	sf::VertexArray btnBodyVA;
	sf::VertexArray btnOutlineVA;
	UIProcedural::buildRoundedRectangle(btnBodyVA, bx, by, bw, bh, br, btnL, btnR, 14);
	UIProcedural::buildRoundedRectangleOutline(btnOutlineVA, bx, by, bw, bh, br,
		m_popupBtnHovered ? 3.0f : 2.2f, btnOut, btnOut, 14);
	window.draw(btnBodyVA);
	window.draw(btnOutlineVA);

	GameFonts::drawGartuxText(window, "GOT IT!", bx + bw * 0.5f, by + bh * 0.5f,
		GameFonts::scaleFont(18u), sf::Color::White, sf::Text::Bold, m_font, true, true);
}

void GameplayScreen::drawAct25Cutscene(sf::RenderWindow& window)
{
	if (!m_fontLoaded) return;

	const sf::Font* subtitleFontPtr = GameFonts::manlineSlabsFont();
	const sf::Font& subtitleFont = (subtitleFontPtr != nullptr) ? *subtitleFontPtr : m_font;

	float cx = m_popupCardX;
	float cy = m_popupCardY;
	float cw = m_popupCardW;
	float ch = m_popupCardH;
	float cardR = 22.0f;

	sf::VertexArray outerFrameVA, cardBodyVA, cardOutlineVA;
	UIProcedural::buildRoundedRectangle(outerFrameVA,
		cx - 6.0f, cy - 6.0f, cw + 12.0f, ch + 12.0f, cardR + 4.0f,
		sf::Color(10, 13, 28, 255), sf::Color(10, 13, 28, 255), 14);
	UIProcedural::buildRoundedRectangle(cardBodyVA,
		cx, cy, cw, ch, cardR,
		sf::Color(18, 22, 48, 255), sf::Color(28, 32, 66, 255), 14);
	UIProcedural::buildRoundedRectangleOutline(cardOutlineVA,
		cx, cy, cw, ch, cardR, 3.0f,
		sf::Color(245, 200, 90, 255), sf::Color(75, 225, 135, 255), 14);
	window.draw(outerFrameVA);
	window.draw(cardBodyVA);
	window.draw(cardOutlineVA);

	float centerX = cx + cw * 0.5f;

	sf::Text heading("THE ARCHITECT'S EPIPHANY", subtitleFont, GameFonts::scaleFont(28u));
	heading.setStyle(sf::Text::Bold);
	heading.setFillColor(sf::Color(245, 200, 90, 255));
	sf::FloatRect hb = heading.getLocalBounds();
	heading.setOrigin(hb.left + hb.width * 0.5f, hb.top);
	heading.setPosition(centerX, cy + 22.0f);
	window.draw(heading);

	sf::Text sub("WHY PLAIN BSTs FAIL & WHY AVL SELF-BALANCING IS ESSENTIAL", subtitleFont, GameFonts::scaleFont(14u));
	sub.setStyle(sf::Text::Bold);
	sub.setFillColor(sf::Color(75, 225, 135, 255));
	sf::FloatRect sb = sub.getLocalBounds();
	sub.setOrigin(sb.left + sb.width * 0.5f, sb.top);
	sub.setPosition(centerX, cy + 70.0f);
	window.draw(sub);

	float boxX = cx + 36.0f;
	float boxW = cw - 72.0f;
	float boxY = cy + 114.0f;
	float boxH = 382.0f;
	sf::RectangleShape storyBox(sf::Vector2f(boxW, boxH));
	storyBox.setPosition(boxX, boxY);
	storyBox.setFillColor(sf::Color(12, 16, 36, 255));
	storyBox.setOutlineThickness(2.0f);
	storyBox.setOutlineColor(sf::Color(75, 225, 135, 220));
	window.draw(storyBox);

	const char* lines[7] = {
		"1. THE LAZY ARCHITECT'S FLAW (ACT 2):",
		"   When keys [10, 20, 30, ..., 100] arrived in sorted order, the plain BST",
		"   degenerated into a single right-leaning chain of height n = 10!",
		"2. WORST-CASE CATASTROPHE:",
		"   Every search in a skewed BST costs O(n) steps — tripping the vault alarms!",
		"3. ENTER ACT 3 — THE AVL WING:",
		"   AVL Trees enforce |BF| <= 1 at every node using LL, RR, LR, and RL rotations,"
	};
	for (int i = 0; i < 7; i++)
	{
		bool isHdr = (i == 0 || i == 3 || i == 5);
		GameFonts::drawGartuxText(window, lines[i], boxX + 22.0f,
			boxY + 22.0f + static_cast<float>(i) * 44.0f,
			GameFonts::scaleFont(isHdr ? 15u : 13u),
			isHdr ? sf::Color(250, 156, 223) : sf::Color(225, 235, 255),
			isHdr ? sf::Text::Bold : sf::Text::Regular, m_font);
	}
	GameFonts::drawGartuxText(window,
		"   guaranteeing height O(log n) (height 4 instead of 10!) for every operation!",
		boxX + 22.0f, boxY + 22.0f + 7.0f * 44.0f,
		GameFonts::scaleFont(13u), sf::Color(115, 245, 175), sf::Text::Bold, m_font);

	float bx = m_popupBtnX - 30.0f;
	float by = m_popupBtnY;
	float bw = m_popupBtnW + 60.0f;
	float bh = m_popupBtnH;
	float br = bh * 0.5f;
	sf::VertexArray btnBodyVA, btnOutlineVA;
	UIProcedural::buildRoundedRectangle(btnBodyVA, bx, by, bw, bh, br,
		sf::Color(32, 125, 86, 255), sf::Color(58, 178, 122, 255), 14);
	UIProcedural::buildRoundedRectangleOutline(btnOutlineVA, bx, by, bw, bh, br,
		2.5f, sf::Color(245, 200, 90, 255), sf::Color(245, 200, 90, 255), 14);
	window.draw(btnBodyVA);
	window.draw(btnOutlineVA);

	GameFonts::drawGartuxText(window, "CONTINUE TO ACT 3", bx + bw * 0.5f, by + bh * 0.5f,
		GameFonts::scaleFont(16u), sf::Color::White, sf::Text::Bold, m_font, true, true);
}

void GameplayScreen::drawAct1TokenTrayAndSlots(sf::RenderWindow& window)
{
	const LevelDefinition* def = m_levelManager->getCurrentLevelDef();
	if (def == nullptr || def->mode != LEVEL_MODE_RECONSTRUCT || !m_fontLoaded) return;

	// 1. Draw target drop slots in world space (m_treeView)
	window.setView(m_treeView);
	if (m_layout.getNodeCount() == 0)
	{
		sf::CircleShape rootSlot(30.0f, 32);
		rootSlot.setOrigin(30.0f, 30.0f);
		rootSlot.setPosition(640.0f, 165.0f);
		rootSlot.setFillColor(sf::Color(28, 42, 76, 160));
		rootSlot.setOutlineThickness(2.4f);
		rootSlot.setOutlineColor(sf::Color(245, 200, 90, 220));
		window.draw(rootSlot);
		GameFonts::drawGartuxText(window, "DROP ROOT", 640.0f, 165.0f,
			GameFonts::scaleFont(10u), sf::Color(255, 225, 115), sf::Text::Bold, m_font, true, true);
	}
	else if (m_isDraggingToken)
	{
		for (int i = 0; i < m_layout.getNodeCount(); i++)
		{
			const NodeVisualLayout* nl = m_layout.getNodeAt(i);
			if (nl == nullptr) continue;
			if (nl->leftId == 0)
			{
				sf::CircleShape lSlot(21.0f, 24);
				lSlot.setOrigin(21.0f, 21.0f);
				lSlot.setPosition(nl->x - 52.0f, nl->y + 82.0f);
				lSlot.setFillColor(sf::Color(24, 52, 68, 175));
				lSlot.setOutlineThickness(2.0f);
				lSlot.setOutlineColor(sf::Color(110, 235, 195, 225));
				window.draw(lSlot);
				GameFonts::drawGartuxText(window, "L", nl->x - 52.0f, nl->y + 82.0f,
					GameFonts::scaleFont(10u), sf::Color(165, 250, 220), sf::Text::Bold, m_font, true, true);
			}
			if (nl->rightId == 0)
			{
				sf::CircleShape rSlot(21.0f, 24);
				rSlot.setOrigin(21.0f, 21.0f);
				rSlot.setPosition(nl->x + 52.0f, nl->y + 82.0f);
				rSlot.setFillColor(sf::Color(24, 52, 68, 175));
				rSlot.setOutlineThickness(2.0f);
				rSlot.setOutlineColor(sf::Color(245, 200, 90, 225));
				window.draw(rSlot);
				GameFonts::drawGartuxText(window, "R", nl->x + 52.0f, nl->y + 82.0f,
					GameFonts::scaleFont(10u), sf::Color(255, 230, 130), sf::Text::Bold, m_font, true, true);
			}
		}
	}
	window.setView(window.getDefaultView());

	// 2. Draw Room Token Tray in screen space along the bottom of the canvas
	int tokCount = m_levelManager->getAct1TokenCount();
	if (tokCount <= 0) return;

	float leftEdge = m_opPanelX + m_opPanelW + 16.0f;
	float rightEdge = m_windowSize.x - m_eventLogW - 32.0f;
	float trayCenterX = (leftEdge + rightEdge) * 0.5f;
	float tokW = 54.0f, tokH = 42.0f, tokGap = 10.0f;
	float rowW = static_cast<float>(tokCount) * tokW + static_cast<float>(tokCount - 1) * tokGap;
	float startX = trayCenterX - rowW * 0.5f;
	float tokY = m_windowSize.y - 126.0f;

	GameFonts::drawGartuxText(window, "ROOM TOKENS (Drag token onto ROOT / L / R slot, or click Build in panel):",
		trayCenterX, tokY - 18.0f, GameFonts::scaleFont(11u),
		sf::Color(220, 232, 255), sf::Text::Bold, m_font, true, false);

	for (int i = 0; i < tokCount; i++)
	{
		bool placed = m_levelManager->isAct1TokenPlaced(i);
		int key = m_levelManager->getAct1TokenKey(i);
		float tx = startX + static_cast<float>(i) * (tokW + tokGap);

		sf::VertexArray tb, to;
		sf::Color fill = placed ? sf::Color(32, 36, 56, 130) : sf::Color(125, 58, 152, 235);
		sf::Color out = placed ? sf::Color(110, 118, 145, 110) : sf::Color(245, 200, 90, 240);
		UIProcedural::buildRoundedRectangle(tb, tx, tokY, tokW, tokH, 12.0f, fill, fill, 8);
		UIProcedural::buildRoundedRectangleOutline(to, tx, tokY, tokW, tokH, 12.0f, 1.8f, out, out, 8);
		window.draw(tb);
		window.draw(to);

		GameFonts::drawGartuxText(window, to_string(key), tx + tokW * 0.5f, tokY + tokH * 0.5f,
			GameFonts::scaleFont(14u),
			placed ? sf::Color(135, 142, 168, 150) : sf::Color::White,
			sf::Text::Bold, m_font, true, true);
	}

	if (m_isDraggingToken && m_draggedTokenIndex >= 0)
	{
		int key = m_levelManager->getAct1TokenKey(m_draggedTokenIndex);
		float dx = m_dragTokenScreenPos.x - tokW * 0.5f;
		float dy = m_dragTokenScreenPos.y - tokH * 0.5f;
		sf::VertexArray tb, to;
		UIProcedural::buildRoundedRectangle(tb, dx, dy, tokW, tokH, 12.0f,
			sf::Color(185, 86, 212, 245), sf::Color(235, 125, 225, 245), 8);
		UIProcedural::buildRoundedRectangleOutline(to, dx, dy, tokW, tokH, 12.0f, 2.4f,
			sf::Color(255, 225, 95, 255), sf::Color(255, 225, 95, 255), 8);
		window.draw(tb);
		window.draw(to);
		GameFonts::drawGartuxText(window, to_string(key), m_dragTokenScreenPos.x, m_dragTokenScreenPos.y,
			GameFonts::scaleFont(15u), sf::Color::White, sf::Text::Bold, m_font, true, true);
	}
}

void GameplayScreen::draw(sf::RenderWindow& window)
{
	sf::Vector2u curSize = window.getSize();
	if (curSize.x == 0u || curSize.y == 0u)
	{
		return;
	}
	if (curSize.x != static_cast<unsigned int>(m_windowSize.x) ||
		curSize.y != static_cast<unsigned int>(m_windowSize.y))
	{
		updateLayout(static_cast<float>(curSize.x), static_cast<float>(curSize.y));
	}

	if (m_hasBgTexture && m_bgSprite != nullptr)
	{
		window.draw(*m_bgSprite);
		sf::RectangleShape dim(sf::Vector2f(m_windowSize.x, m_windowSize.y));
		dim.setFillColor(sf::Color(10, 13, 28, 185));
		window.draw(dim);
	}

	// Draw Tree / Heap Canvas in world space
	window.setView(m_treeView);
	if (m_fontLoaded)
	{
		if (m_levelManager->isCurrentLevelHeap())
		{
			m_renderer.drawHeap(window, m_font, m_heapLayout, m_heapAnimator,
				m_levelManager->getHeapSelectedIndex(),
				m_hoveredHeapIndex,
				m_showHintBanner ? m_levelManager->getRecommendedHeapIndex() : -1);
		}
		else
		{
			m_renderer.drawTree(window, m_font, m_layout, m_animator, m_levelManager,
				m_selectedNodeId, m_hoveredNodeId, m_isDraggingNode, m_draggedNodeId, m_dragCurrentWorldPos,
				true, m_showHintBanner);
		}
	}
	window.setView(window.getDefaultView());

	drawAct1TokenTrayAndSlots(window);

	// Draw HUD, Left Operation Panel (via Renderer::drawOperationPanel), Right Event Log, Bottom Toolbar
	drawHUD(window);
	if (m_fontLoaded)
	{
		m_renderer.drawOperationPanel(window, m_font, *m_levelManager, m_layout,
			m_selectedNodeId, m_hoveredOpAction, m_opPanelX, m_opPanelY, m_opPanelW, m_opPanelH, m_showHintBanner);
	}
	drawEventLogPanel(window);
	drawToolbar(window);

	// Hover tooltip (respects GameSettings::showTooltips)
	if (m_fontLoaded && GameSettings::get().showTooltips &&
		!m_isDraggingNode && !m_isDraggingToken && !m_isPaused && !m_showInstructionPopup && !m_showAct25Cutscene)
	{
		if (m_levelManager->isCurrentLevelHeap() && m_hoveredHeapIndex >= 0)
		{
			m_renderer.drawHeapHoverTooltip(window, m_font, m_heapLayout, m_hoveredHeapIndex,
				m_lastMouseScreenPos, m_windowSize);
		}
		else if (!m_levelManager->isCurrentLevelHeap() && m_hoveredNodeId > 0)
		{
			const NodeVisualLayout* hov = m_layout.findNodeById(m_hoveredNodeId);
			bool showAvl = !(m_levelManager->isCurrentLevelAct1() || m_levelManager->isCurrentLevelAct2());
			m_renderer.drawHoverTooltip(window, m_font, hov, m_lastMouseScreenPos, m_windowSize, showAvl);
		}
	}

	if (m_showInstructionPopup)
	{
		drawInstructionPopup(window);
	}

	if (m_showAct25Cutscene)
	{
		drawAct25Cutscene(window);
	}

	if (m_isPaused)
	{
		m_pauseMenu.draw(window);
	}
}

int GameplayScreen::getNextScreen() const
{
	return m_nextScreen;
}

void GameplayScreen::resetNextScreen()
{
	m_nextScreen = ScreenID::NONE;
}

void GameplayScreen::onEnter()
{
	m_nextScreen = ScreenID::NONE;
	m_isPaused = false;
	if (m_returningFromSettings)
	{
		m_returningFromSettings = false;
		return;
	}
	m_endDelayTimer = 0.0f;
	m_endTransitionSent = false;
	resetInteractionState();
	if (m_isEndlessScreen)
	{
		startCampaignLevel(99);
	}
	else if (m_levelManager->isLevelWon() || m_levelManager->isLevelFailed())
	{
		m_alarmPlayed = false;
		m_levelManager->resetCurrentLevel();
		refreshTreeLayout(false);
		fitTreeToView();
	}
}
