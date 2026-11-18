#include "GameplayScreen.h"
#include "CampaignScreen.h"
#include "ResultScreen.h"
#include "GameFonts.h"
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
		self->m_animator.capturePreOperationPositions(self->m_layout);
		self->m_hasPreOpSnapshot = true;
	}
}

void GameplayScreen::onTreeDidMutateCallback(void* userData)
{
	GameplayScreen* self = static_cast<GameplayScreen*>(userData);
	if (self != nullptr)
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
		self->m_hasPreOpSnapshot = false;
	}
}

GameplayScreen::GameplayScreen(bool endlessMode)
{
	m_windowSize = sf::Vector2f(
		static_cast<float>(GameFonts::UI_WINDOW_WIDTH),
		static_cast<float>(GameFonts::UI_WINDOW_HEIGHT));
	m_fontLoaded = false;
	m_alarmSoundLoaded = m_alarmSoundBuffer.loadFromFile("assets/Audio/alarm_sound.wav");
	if (m_alarmSoundLoaded)
	{
		m_alarmSound.setBuffer(m_alarmSoundBuffer);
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

	m_campaignScreen = nullptr;
	m_resultScreen = nullptr;

	m_zoomFactor = 1.0f;
	m_isPanning = false;
	m_panStartMouse = sf::Vector2i(0, 0);
	m_panStartCenter = sf::Vector2f(640.0f, 360.0f);

	m_selectedNodeId = 0;
	m_hoveredNodeId = 0;
	m_isDraggingNode = false;
	m_draggedNodeId = 0;
	m_dragStartWorldPos = sf::Vector2f(0.0f, 0.0f);
	m_dragCurrentWorldPos = sf::Vector2f(0.0f, 0.0f);
	m_lastMouseScreenPos = sf::Vector2f(0.0f, 0.0f);

	m_showHintBanner = false;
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

	m_scrubberX = 950.0f;
	m_scrubberY = 860.0f;
	m_scrubberW = 600.0f;
	m_scrubberH = 14.0f;
	m_isDraggingScrubber = false;

	m_nextScreen = ScreenID::NONE;
	m_endDelayTimer = 0.0f;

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

void GameplayScreen::bindScreens(CampaignScreen* campaign, ResultScreen* result)
{
	m_campaignScreen = campaign;
	m_resultScreen = result;
}

LevelManager* GameplayScreen::getLevelManager()
{
	return m_levelManager;
}

bool GameplayScreen::loadFont()
{
	const char* candidates[] = {
		"assets/Fonts/SuperShiny-0v0rG.ttf",
		"SuperShiny-0v0rG.ttf",
		"assets/Fonts/WormholeTypewriter-q2P3d.ttf",
		"C:/Windows/Fonts/segoeui.ttf",
		"C:/Windows/Fonts/arial.ttf"
	};
	for (int i = 0; i < 5; i++)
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
	string candidates[2] = { path, "assets/Backgrounds/" + path };
	for (int i = 0; i < 2; i++)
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
	m_alarmPlayed = false;
	m_hasPreOpSnapshot = false;
	m_levelManager->startLevelById(levelId);
	m_selectedNodeId = 0;
	m_hoveredNodeId = 0;
	m_isDraggingNode = false;
	m_draggedNodeId = 0;
	m_showHintBanner = false;
	m_showInstructionPopup = true;
	m_popupBtnHovered = false;
	m_popupBtnPressed = false;
	m_isPaused = false;
	m_nextScreen = ScreenID::NONE;
	m_endDelayTimer = 0.0f;

	refreshTreeLayout(false);
	fitTreeToView();
}

void GameplayScreen::refreshTreeLayout(bool animateFromPrevious)
{
	if (animateFromPrevious)
	{
		m_animator.capturePreOperationPositions(m_layout);
	}
	m_layout.computeLayout(*m_levelManager->getTree(), 640.0f, 165.0f, 72.0f, 102.0f);
	if (animateFromPrevious)
	{
		m_animator.startOperationAnimation(m_layout, m_levelManager->getTree()->getEventLog());
	}
	else
	{
		m_animator.snapToTarget(m_layout);
	}
}

void GameplayScreen::fitTreeToView()
{
	float minX = 0.0f, maxX = 0.0f, minY = 0.0f, maxY = 0.0f;
	m_layout.getBounds(minX, maxX, minY, maxY);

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
	if (scale > 4.5f) scale = 4.5f;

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

	m_scrubberX = startX + 16.0f;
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
			m_selectedNodeId = 0;
			m_animator.snapToTarget(m_layout);
		}
	}
	else if (actionId == PANEL_ACT_RESET)
	{
		m_hasPreOpSnapshot = false;
		m_levelManager->resetCurrentLevel();
		m_selectedNodeId = 0;
		m_animator.snapToTarget(m_layout);
		fitTreeToView();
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
	if (btnIndex == 0) // UNDO (Z)
	{
		executePanelAction(PANEL_ACT_UNDO);
	}
	else if (btnIndex == 1) // REPLAY
	{
		m_animator.replay(m_layout, m_levelManager->getTree()->getEventLog());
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
		m_animator.togglePause();
	}
	else if (btnIndex == 5) // < STEP
	{
		m_animator.stepBackward(m_levelManager->getTree()->getEventLog());
	}
	else if (btnIndex == 6) // STEP >
	{
		m_animator.stepForward(m_levelManager->getTree()->getEventLog());
	}
	else if (btnIndex == 7) // SPEED cycle (0.5x -> 1.0x -> 2.0x -> 3.0x)
	{
		float cur = m_animator.getPlaybackSpeed();
		float next = 1.0f;
		if (cur < 0.75f) next = 1.0f;
		else if (cur < 1.5f) next = 2.0f;
		else if (cur < 2.5f) next = 3.0f;
		else next = 0.5f;
		m_animator.setPlaybackSpeed(next);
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
			else if (act == PauseAction::QuitToMap)
			{
				executePanelAction(PANEL_ACT_BACK_TO_MAP);
			}
		}
		return;
	}

	if (m_showInstructionPopup)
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
		m_selectedNodeId = 0;
		fitTreeToView();
	}

	m_animator.update(dt, m_levelManager->getTree()->getEventLog());

	// Check win / lose transitions — reuse existing ResultScreen for both win and fail states
	if (m_levelManager->isLevelWon())
	{
		m_endDelayTimer += dt;
		if (m_endDelayTimer >= 0.95f)
		{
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

			if (m_campaignScreen != nullptr && def != nullptr)
			{
				m_campaignScreen->recordLevelCompletion(def->levelId, stars, score);
			}
			if (m_resultScreen != nullptr)
			{
				m_resultScreen->setResult(score, steps, opt, stars, lvlName.c_str(), penalties,
					true, curId, nextId, isEndless, this);
			}
			m_nextScreen = ScreenID::RESULT;
		}
	}
	else if (m_levelManager->isLevelFailed())
	{
		if (!m_alarmPlayed)
		{
			if (m_alarmSoundLoaded)
			{
				m_alarmSound.play();
			}
			m_alarmPlayed = true;
		}
		m_endDelayTimer += dt;
		if (m_endDelayTimer >= 0.95f)
		{
			const ScoreSystem& sc = m_levelManager->getScoreSystem();
			int score = sc.calculateScore();
			int steps = sc.getAlarmSteps();
			int opt = sc.getOptimalSteps();
			int penalties = sc.getPenaltyCount();
			int curId = (def != nullptr) ? def->levelId : 10;
			int nextId = m_levelManager->getNextLevelId();
			bool isEndless = (def != nullptr && def->mode == LEVEL_MODE_ENDLESS);
			string lvlName = def != nullptr ? def->name : "ACT 3 LEVEL";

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

	if (m_showInstructionPopup)
	{
		float btnR = m_popupBtnH * 0.5f;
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
				m_showInstructionPopup = false;
				m_popupBtnHovered = false;
			}
			m_popupBtnPressed = false;
		}
		else if (event.type == sf::Event::KeyPressed)
		{
			if (event.key.code == sf::Keyboard::Return || event.key.code == sf::Keyboard::Space)
			{
				m_showInstructionPopup = false;
				m_popupBtnHovered = false;
				m_popupBtnPressed = false;
			}
		}
		return;
	}

	if (event.type == sf::Event::MouseMoved)
	{
		sf::Vector2f screenPos = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
		m_lastMouseScreenPos = screenPos;

		// Check shared Operation Panel button hover
		std::vector<PanelButtonRect> buttons = m_renderer.computePanelButtons(*m_levelManager, m_font, m_selectedNodeId,
			m_opPanelX, m_opPanelY, m_opPanelW, m_opPanelH);
		m_hoveredOpAction = PANEL_ACT_NONE;
		for (size_t i = 0; i < buttons.size(); i++)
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
			m_animator.setScrubberProgress(p, m_levelManager->getTree()->getEventLog());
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
			m_hoveredNodeId = m_layout.hitTestNode(worldPos.x, worldPos.y);
		}
	}
	else if (event.type == sf::Event::MouseButtonPressed)
	{
		if (event.mouseButton.button == sf::Mouse::Left)
		{
			sf::Vector2f screenPos = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));

			// 1. Check shared Operation Panel buttons (Part 2.2, 2.3 & 4.3)
			std::vector<PanelButtonRect> buttons = m_renderer.computePanelButtons(*m_levelManager, m_font, m_selectedNodeId,
				m_opPanelX, m_opPanelY, m_opPanelW, m_opPanelH);
			for (size_t i = 0; i < buttons.size(); i++)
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

			// 3. Check scrubber bar
			if (screenPos.x >= m_scrubberX && screenPos.x <= m_scrubberX + m_scrubberW &&
				screenPos.y >= m_scrubberY - 6.0f && screenPos.y <= m_scrubberY + m_scrubberH + 6.0f)
			{
				m_isDraggingScrubber = true;
				float p = (screenPos.x - m_scrubberX) / m_scrubberW;
				m_animator.setScrubberProgress(p, m_levelManager->getTree()->getEventLog());
				return;
			}

			// 4. Ignore clicks inside the Operation Panel background, Event Log background, or HUD/toolbar
			if (screenPos.x < m_opPanelX + m_opPanelW ||
				screenPos.x > m_windowSize.x - m_eventLogW - 16.0f ||
				screenPos.y < m_hudHeight ||
				screenPos.y > m_windowSize.y - 68.0f)
			{
				return;
			}

			// 5. Tree canvas click / drag start (Part 2.3 & 4.2)
			sf::Vector2f worldPos = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y), m_treeView);
			int hitNode = m_layout.hitTestNode(worldPos.x, worldPos.y);
			m_selectedNodeId = hitNode;
			if (hitNode != 0)
			{
				const LevelDefinition* def = m_levelManager->getCurrentLevelDef();
				if (def != nullptr && (def->mode == LEVEL_MODE_BADGES || def->mode == LEVEL_MODE_BOSS_OS))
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
			sf::Vector2f worldPos = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y), m_treeView);

			// Drag-to-rotate: drag a child/subtree onto its parent pivot OR drag pivot horizontally
			if (m_isDraggingNode && m_draggedNodeId != 0)
			{
				const LevelDefinition* def = m_levelManager->getCurrentLevelDef();
				bool allowDragRotate = (def != nullptr &&
					(def->mode == LEVEL_MODE_SINGLE_ROT || def->mode == LEVEL_MODE_DOUBLE_ROT));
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
		if (event.mouseWheelScroll.delta > 0)
		{
			m_zoomFactor *= 0.88f;
		}
		else if (event.mouseWheelScroll.delta < 0)
		{
			m_zoomFactor *= 1.14f;
		}
		if (m_zoomFactor < 0.4f) m_zoomFactor = 0.4f;
		if (m_zoomFactor > 5.0f) m_zoomFactor = 5.0f;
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
		else if (event.key.code == sf::Keyboard::Num1) startCampaignLevel(10); // 3.1
		else if (event.key.code == sf::Keyboard::Num2) startCampaignLevel(11); // 3.2
		else if (event.key.code == sf::Keyboard::Num3) startCampaignLevel(12); // 3.3
		else if (event.key.code == sf::Keyboard::Num4) startCampaignLevel(13); // 3.4
		else if (event.key.code == sf::Keyboard::Num5) startCampaignLevel(14); // 3.4B
		else if (event.key.code == sf::Keyboard::Num6) startCampaignLevel(15); // 3.5 Boss
		else if (event.key.code == sf::Keyboard::Num7) startCampaignLevel(99); // Endless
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
	txt.setCharacterSize(GameFonts::scaleFont(20u));
	txt.setStyle(sf::Text::Bold);
	txt.setFillColor(sf::Color(250, 156, 223));
	txt.setString(def != nullptr ? def->name : "ACT 3 - THE ARCHITECT'S WING");
	txt.setPosition(20.0f, 10.0f);
	window.draw(txt);

	const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
	txt.setFont(bodyFont != nullptr ? *bodyFont : m_font);

	// Objective
	txt.setCharacterSize(GameFonts::scaleFont(13u));
	txt.setStyle(sf::Text::Regular);
	txt.setFillColor(sf::Color(195, 210, 245));
	txt.setString(def != nullptr ? ("Objective: " + def->objective) : "");
	txt.setPosition(20.0f, 46.0f);
	window.draw(txt);

	// Status message bar
	txt.setCharacterSize(GameFonts::scaleFont(14u));
	txt.setStyle(sf::Text::Bold);
	txt.setFillColor(sf::Color(255, 220, 95));
	txt.setString(m_levelManager->getStatusMessage());
	txt.setPosition(20.0f, 76.0f);
	window.draw(txt);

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

	const sf::Font* manlineFont = GameFonts::manlineSlabsFont();
	txt.setFont(manlineFont != nullptr ? *manlineFont : m_font);
	txt.setCharacterSize(GameFonts::scaleFont(11u));
	txt.setStyle(sf::Text::Bold);
	txt.setFillColor(sf::Color::White);
	txt.setString("ALARM: " + to_string(steps) + " / " + to_string(cap) + " (Opt: " + to_string(opt) + ")");
	txt.setPosition(meterX + 10.0f, meterY + 4.0f);
	window.draw(txt);

	// Score & Stars preview
	txt.setCharacterSize(GameFonts::scaleFont(14u));
	txt.setFillColor(sf::Color(255, 215, 75));
	txt.setString("SCORE: " + to_string(sc.calculateScore()) + "   STARS: " + to_string(sc.calculateStars()) + "/3");
	txt.setPosition(meterX, meterY + 38.0f);
	window.draw(txt);

	txt.setFont(bodyFont != nullptr ? *bodyFont : m_font);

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

		txt.setCharacterSize(GameFonts::scaleFont(13u));
		txt.setFillColor(sf::Color::White);
		txt.setString("DUPLICATE REJECTED: Key " + to_string(m_levelManager->getLastRejectedKey()) + " already exists!");
		txt.setPosition(m_windowSize.x * 0.5f - bannerW * 0.5f + 16.0f, m_hudHeight + 14.0f);
		window.draw(txt);
	}

	// Hint banner
	if (m_showHintBanner && def != nullptr)
	{
		float hintX = m_opPanelX + m_opPanelW + 16.0f;
		float hintW = m_windowSize.x - m_eventLogW - 32.0f - hintX;
		if (hintW < 420.0f) hintW = 420.0f;
		sf::RectangleShape hintBanner(sf::Vector2f(hintW, 36.0f));
		hintBanner.setPosition(hintX, m_hudHeight + 8.0f);
		hintBanner.setFillColor(sf::Color(35, 55, 95, 242));
		hintBanner.setOutlineThickness(1.6f);
		hintBanner.setOutlineColor(sf::Color(255, 215, 80));
		window.draw(hintBanner);

		txt.setFont(bodyFont != nullptr ? *bodyFont : m_font);
		txt.setCharacterSize(GameFonts::scaleFont(13u));
		txt.setFillColor(sf::Color(255, 230, 130));
		txt.setString("HINT (-1 Star Cap): " + def->hint);
		txt.setPosition(hintX + 12.0f, m_hudHeight + 14.0f);
		window.draw(txt);
	}
}

void GameplayScreen::drawEventLogPanel(sf::RenderWindow& window)
{
	const EventLog& log = m_levelManager->getTree()->getEventLog();
	const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
	const sf::Font& logFont = (bodyFont != nullptr) ? *bodyFont : m_font;

	const unsigned int eventFontSize = 18u; // 1.5x larger than original 12u
	const float rowStep = 26.0f;
	float panelY = m_opPanelY;
	float panelH = m_opPanelH;

	int count = log.getCount();
	int activeIdx = m_animator.getCurrentEventIndex();
	int maxLines = static_cast<int>((panelH - 78.0f) / rowStep);
	if (maxLines < 1) maxLines = 1;
	int startIdx = 0;
	if (count > maxLines)
	{
		startIdx = activeIdx - maxLines / 2;
		if (startIdx < 0) startIdx = 0;
		if (startIdx + maxLines > count) startIdx = count - maxLines;
	}

	// Ensure panel is wide enough so no visible event line clips at the larger font size
	float panelW = 420.0f;
	if (m_fontLoaded)
	{
		sf::Text measureTxt("", logFont, eventFontSize);
		measureTxt.setStyle(sf::Text::Bold);
		for (int i = startIdx; i < count && (i - startIdx) < maxLines; i++)
		{
			const AVLTreeEvent* ev = log.getEvent(i);
			if (ev == nullptr) continue;
			measureTxt.setString(to_string(i + 1) + ". " + m_animator.formatEventDescription(ev, m_layout));
			float neededW = measureTxt.getLocalBounds().width + 32.0f;
			if (neededW > panelW) panelW = neededW;
		}
		float maxAllowedW = m_windowSize.x * 0.36f;
		if (panelW > maxAllowedW) panelW = maxAllowedW;
	}
	m_eventLogW = panelW;
	float panelX = m_windowSize.x - panelW - 16.0f;

	sf::RectangleShape panel(sf::Vector2f(panelW, panelH));
	panel.setPosition(panelX, panelY);
	panel.setFillColor(sf::Color(18, 22, 46, 225));
	panel.setOutlineThickness(1.8f);
	panel.setOutlineColor(sf::Color(250, 156, 223, 145));
	window.draw(panel);

	if (!m_fontLoaded) return;

	sf::Text txt;
	txt.setFont(logFont);
	txt.setCharacterSize(GameFonts::scaleFont(14u));
	txt.setStyle(sf::Text::Bold);
	txt.setFillColor(sf::Color(250, 156, 223));
	txt.setString("EVENT LOG (" + to_string(log.getCount()) + ")");
	txt.setPosition(panelX + 14.0f, panelY + 10.0f);
	window.draw(txt);

	txt.setFont(logFont);
	txt.setCharacterSize(GameFonts::scaleFont(11u));
	txt.setStyle(sf::Text::Regular);
	int dropped = log.getDroppedCount();
	txt.setFillColor(dropped == 0 ? sf::Color(130, 225, 160) : sf::Color(255, 90, 90));
	txt.setString("Dropped: " + to_string(dropped) +
		" | Last Rot: " + m_levelManager->getTree()->rotationName(m_levelManager->getTree()->getLastRotation()));
	txt.setPosition(panelX + 14.0f, panelY + 38.0f);
	window.draw(txt);

	float rowY = panelY + 66.0f;
	for (int i = startIdx; i < count && (i - startIdx) < maxLines; i++)
	{
		const AVLTreeEvent* ev = log.getEvent(i);
		if (ev == nullptr) continue;

		bool isCurrent = (i == activeIdx);
		if (isCurrent)
		{
			sf::RectangleShape hi(sf::Vector2f(panelW - 18.0f, rowStep - 2.0f));
			hi.setPosition(panelX + 9.0f, rowY - 1.0f);
			hi.setFillColor(sf::Color(70, 110, 180, 150));
			window.draw(hi);
		}

		txt.setCharacterSize(eventFontSize);
		txt.setStyle(isCurrent ? sf::Text::Bold : sf::Text::Regular);
		txt.setFillColor(isCurrent ? sf::Color(120, 225, 255) : sf::Color(210, 220, 245));
		txt.setString(to_string(i + 1) + ". " + m_animator.formatEventDescription(ev, m_layout));
		txt.setPosition(panelX + 14.0f, rowY);
		window.draw(txt);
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
	const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
	txt.setFont(bodyFont != nullptr ? *bodyFont : m_font);
	sf::RectangleShape btnRect;

	for (int i = 0; i < MAX_TOOLBAR_BUTTONS; i++)
	{
		bool hov = (m_hoveredToolBtn == i);
		btnRect.setSize(sf::Vector2f(m_toolBtnW[i], m_toolBtnH[i]));
		btnRect.setPosition(m_toolBtnX[i], m_toolBtnY[i]);
		btnRect.setFillColor(hov ? sf::Color(170, 85, 195, 240) : sf::Color(65, 45, 105, 225));
		btnRect.setOutlineThickness(1.6f);
		btnRect.setOutlineColor(hov ? sf::Color(255, 235, 250) : sf::Color(195, 130, 215, 185));
		window.draw(btnRect);

		string label = m_toolBtnLabels[i];
		if (i == 4)
		{
			label = m_animator.isPaused() ? "PLAY (SPC)" : "PAUSE (SPC)";
		}
		else if (i == 7)
		{
			int spdTen = static_cast<int>(m_animator.getPlaybackSpeed() * 10.0f + 0.5f);
			label = "SPD " + to_string(spdTen / 10) + "." + to_string(spdTen % 10) + "x";
		}

		txt.setCharacterSize(GameFonts::scaleFont(11u));
		txt.setStyle(sf::Text::Bold);
		txt.setFillColor(sf::Color::White);
		txt.setString(label);
		sf::FloatRect b = txt.getLocalBounds();
		txt.setOrigin(b.left + b.width * 0.5f, b.top + b.height * 0.5f);
		txt.setPosition(m_toolBtnX[i] + m_toolBtnW[i] * 0.5f, m_toolBtnY[i] + m_toolBtnH[i] * 0.5f);
		window.draw(txt);
	}
	txt.setOrigin(0.0f, 0.0f);

	// Scrubber bar
	sf::RectangleShape scrubBg(sf::Vector2f(m_scrubberW, m_scrubberH));
	scrubBg.setPosition(m_scrubberX, m_scrubberY);
	scrubBg.setFillColor(sf::Color(35, 42, 72, 230));
	scrubBg.setOutlineThickness(1.2f);
	scrubBg.setOutlineColor(sf::Color(170, 185, 230, 185));
	window.draw(scrubBg);

	float prog = m_animator.getScrubberProgress();
	sf::RectangleShape scrubFill(sf::Vector2f(m_scrubberW * prog, m_scrubberH));
	scrubFill.setPosition(m_scrubberX, m_scrubberY);
	scrubFill.setFillColor(sf::Color(250, 156, 223, 235));
	window.draw(scrubFill);

	txt.setCharacterSize(GameFonts::scaleFont(10u));
	txt.setFillColor(sf::Color(195, 210, 245));
	txt.setString("SCRUBBER / REPLAY BAR (Drag to scrub events)");
	txt.setPosition(m_scrubberX, m_scrubberY - 19.0f);
	window.draw(txt);
}

void GameplayScreen::drawInstructionPopup(sf::RenderWindow& window)
{
	if (!m_fontLoaded) return;

	const LevelDefinition* def = m_levelManager->getCurrentLevelDef();
	int mode = (def != nullptr) ? def->mode : LEVEL_MODE_BADGES;
	string levelTitle = (def != nullptr && !def->name.empty()) ? def->name : "ACT 3 - THE ARCHITECT'S WING";

	const sf::Font* bodyFontPtr = GameFonts::manlineSlabsFont();
	const sf::Font& bodyFont = (bodyFontPtr != nullptr) ? *bodyFontPtr : m_font;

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

	// Main Heading ("HOW TO PLAY") in SuperShiny title font
	sf::Text heading("HOW TO PLAY", m_font, GameFonts::scaleFont(30u));
	heading.setStyle(sf::Text::Bold);
	heading.setFillColor(sf::Color(250, 156, 223, 255));
	sf::FloatRect hb = heading.getLocalBounds();
	heading.setOrigin(hb.left + hb.width * 0.5f, hb.top);
	heading.setPosition(centerX, cy + 22.0f);
	window.draw(heading);

	// Level Name Subtitle in vault gold
	sf::Text sub(levelTitle, bodyFont, GameFonts::scaleFont(17u));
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

	sf::Text secHdr("MISSION INSTRUCTIONS", bodyFont, GameFonts::scaleFont(14u));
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
	else
	{
		missionLines[0] = "- Survive an accelerating stream of mixed AVL insertions and deletions.";
		missionLines[1] = "- Predict the rotation (NONE, LL, RR, LR, RL) before the timer bar fills.";
		missionLines[2] = "- Speed ramps up every 3 operations while the tree must stay valid.";
		missionLines[3] = "- Your survival time and score are saved to the Leaderboard when the run ends!";
	}

	sf::Text bullet("", bodyFont, GameFonts::scaleFont(14u));
	bullet.setStyle(sf::Text::Regular);
	bullet.setFillColor(sf::Color(232, 238, 255, 255));
	for (int i = 0; i < 4; i++)
	{
		bullet.setString(missionLines[i]);
		bullet.setPosition(boxX + 20.0f, missionBoxY + 48.0f + static_cast<float>(i) * 38.0f);
		window.draw(bullet);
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
	bullet.setCharacterSize(GameFonts::scaleFont(13u));
	bullet.setFillColor(sf::Color(210, 222, 248, 255));
	for (int i = 0; i < 3; i++)
	{
		bullet.setString(ctrlLines[i]);
		bullet.setPosition(boxX + 20.0f, ctrlBoxY + 46.0f + static_cast<float>(i) * 33.0f);
		window.draw(bullet);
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

	sf::Text btnLabel("GOT IT!", bodyFont, GameFonts::scaleFont(18u));
	btnLabel.setStyle(sf::Text::Bold);
	btnLabel.setFillColor(sf::Color::White);
	sf::FloatRect bb = btnLabel.getLocalBounds();
	btnLabel.setOrigin(bb.left + bb.width * 0.5f, bb.top + bb.height * 0.5f);
	btnLabel.setPosition(bx + bw * 0.5f, by + bh * 0.5f);
	window.draw(btnLabel);
}

void GameplayScreen::draw(sf::RenderWindow& window)
{
	sf::Vector2u curSize = window.getSize();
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

	// Draw Tree Canvas in world space
	window.setView(m_treeView);
	if (m_fontLoaded)
	{
		m_renderer.drawTree(window, m_font, m_layout, m_animator, m_levelManager,
			m_selectedNodeId, m_hoveredNodeId, m_isDraggingNode, m_draggedNodeId, m_dragCurrentWorldPos);
	}
	window.setView(window.getDefaultView());

	// Draw HUD, Left Operation Panel (via Renderer::drawOperationPanel), Right Event Log, Bottom Toolbar
	drawHUD(window);
	if (m_fontLoaded)
	{
		m_renderer.drawOperationPanel(window, m_font, *m_levelManager, m_layout,
			m_selectedNodeId, m_hoveredOpAction, m_opPanelX, m_opPanelY, m_opPanelW, m_opPanelH);
	}
	drawEventLogPanel(window);
	drawToolbar(window);

	// Hover tooltip (WormholeTypewriter font)
	if (m_fontLoaded && m_hoveredNodeId > 0 && !m_isDraggingNode && !m_isPaused && !m_showInstructionPopup)
	{
		const NodeVisualLayout* hov = m_layout.findNodeById(m_hoveredNodeId);
		m_renderer.drawHoverTooltip(window, m_font, hov, m_lastMouseScreenPos, m_windowSize);
	}

	if (m_showInstructionPopup)
	{
		drawInstructionPopup(window);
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
	m_endDelayTimer = 0.0f;
	if (m_isEndlessScreen)
	{
		startCampaignLevel(99);
	}
	else if (m_levelManager->isLevelWon() || m_levelManager->isLevelFailed())
	{
		m_alarmPlayed = false;
		m_levelManager->resetCurrentLevel();
		m_selectedNodeId = 0;
		refreshTreeLayout(false);
		fitTreeToView();
	}
}
