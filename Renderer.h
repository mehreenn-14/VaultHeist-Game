#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>
#include <string>
#include <vector>
#include "LayoutEngine.h"
#include "AnimationController.h"
#include "LevelManager.h"
using namespace std;

const int MAX_PANEL_BUTTONS = 14;

const int PANEL_ACT_NONE         = 0;
const int PANEL_ACT_ROTATE_LEFT  = 1;
const int PANEL_ACT_ROTATE_RIGHT = 2;
const int PANEL_ACT_UNDO         = 3;
const int PANEL_ACT_RESET        = 4;
const int PANEL_ACT_IDENTIFY_LR  = 5;
const int PANEL_ACT_IDENTIFY_RL  = 6;
const int PANEL_ACT_PREDICT_NONE = 7;
const int PANEL_ACT_PREDICT_LL   = 8;
const int PANEL_ACT_PREDICT_RR   = 9;
const int PANEL_ACT_PREDICT_LR   = 10;
const int PANEL_ACT_PREDICT_RL   = 11;
const int PANEL_ACT_BOSS_AUTO    = 12;
const int PANEL_ACT_BACK_TO_MAP  = 13;

struct PanelButtonRect
{
	int actionId;
	string label;
	float x;
	float y;
	float w;
	float h;
	bool enabled;

	PanelButtonRect()
	{
		actionId = PANEL_ACT_NONE;
		label = "";
		x = 0.0f;
		y = 0.0f;
		w = 0.0f;
		h = 0.0f;
		enabled = true;
	}
};

class Renderer
{
	sf::CircleShape nodeCircle;
	sf::CircleShape glowCircle;
	sf::RectangleShape badgeRect;
	sf::RectangleShape tooltipRect;
	sf::Clock pulseClock;

public:
	Renderer();

	void drawTree(sf::RenderWindow& window,
		const sf::Font& font,
		const LayoutEngine& layout,
		const AnimationController& animator,
		const LevelManager* levelMgr,
		int selectedNodeId,
		int hoveredNodeId,
		bool isDraggingNode,
		int draggedNodeId,
		sf::Vector2f dragWorldPos);

	void drawHoverTooltip(sf::RenderWindow& window,
		const sf::Font& font,
		const NodeVisualLayout* hoveredNode,
		sf::Vector2f screenMousePos,
		sf::Vector2f windowSize);

	std::vector<PanelButtonRect> computePanelButtons(const LevelManager& levelMgr,
		const sf::Font& font,
		int selectedNodeId,
		float panelX,
		float panelY,
		float panelW,
		float panelH) const;

	void drawOperationPanel(sf::RenderWindow& window,
		const sf::Font& font,
		const LevelManager& levelMgr,
		const LayoutEngine& layout,
		int selectedNodeId,
		int hoveredActionId,
		float panelX,
		float panelY,
		float panelW,
		float panelH);

	void drawNotImplemented(sf::RenderWindow& window,
		const sf::Font& font,
		int actId,
		const string& label,
		float winW,
		float winH,
		bool backHovered,
		float& outBtnX,
		float& outBtnY,
		float& outBtnW,
		float& outBtnH);

private:
	void drawEdgeLine(sf::RenderWindow& window, float x1, float y1, float x2, float y2, float thickness, sf::Color color);
};
