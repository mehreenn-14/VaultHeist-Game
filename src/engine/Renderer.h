#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>
#include <string>
#include "engine/LayoutEngine.h"
#include "engine/AnimationController.h"
#include "engine/LevelManager.h"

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
const int PANEL_ACT_HEAP_BUILD   = 14;
const int PANEL_ACT_HEAPIFY      = 15;
const int PANEL_ACT_HEAP_EXTRACT = 16;
const int PANEL_ACT_HEAP_SORT    = 17;
const int PANEL_ACT_REPLAY       = 18;
const int PANEL_ACT_ACT1_AUTO    = 30;
const int PANEL_ACT_ACT1_PREVIEW = 31;
const int PANEL_ACT_BUILD_PRE_IN = 32;
const int PANEL_ACT_BUILD_POST_IN = 33;
const int PANEL_ACT_REPORT_DIAM  = 34;
const int PANEL_ACT_AUTO_MIRROR  = 35;
const int PANEL_ACT_ACT2_AUTO    = 40;
const int PANEL_ACT_REJECT_DUP   = 41;
const int PANEL_ACT_DEL_LEAF     = 42;
const int PANEL_ACT_DEL_ONE      = 43;
const int PANEL_ACT_DEL_TWO      = 44;
const int PANEL_ACT_RUN_RANGE    = 45;

struct PanelButtonRect
{
	int actionId;
	std::string label;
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

namespace VaultBackdrop
{
	// Shared Vault palette (matches Renderer::drawTree)
	const sf::Color COL_BG_BOTTOM     (10,  14,  28);
	const sf::Color COL_BG_TOP        (24,  34,  64);
	const sf::Color COL_EMERALD       (75,  225, 135);
	const sf::Color COL_GOLD          (245, 200, 65);
	const sf::Color COL_CRIMSON       (245, 75,  85);
	const sf::Color COL_BLUE          (90,  205, 255);
	const sf::Color COL_NODE_FILL     (24,  64,  52);
	const sf::Color COL_NODE_OUTLINE  (75,  225, 135, 240);
	const sf::Color COL_PANEL_FILL    (32,  44,  78,  235);
	const sf::Color COL_PANEL_BORDER  (85,  165, 220, 200);
	const sf::Color COL_TEXT_PRIMARY  (235, 240, 250);
	const sf::Color COL_TEXT_MUTED    (160, 175, 200);

	void buildVerticalGradient(sf::VertexArray& va, float x, float y, float w, float h);
	void buildBlueprintGridTexture(sf::Texture& outTex);
	void buildVignetteTexture(sf::Texture& outTex);
	void buildRadialGlowTexture(sf::Texture& outTex, sf::Color col, sf::Uint8 peakAlpha);
	void buildNodeGradientTexture(sf::Texture& outTex, sf::Color topLeftCol, sf::Color bottomRightCol);
}

class Renderer
{
	sf::CircleShape nodeCircle;
	sf::CircleShape glowCircle;
	sf::RectangleShape tooltipRect;
	sf::Clock pulseClock;

	// Cached resources for fancy glowing tree nodes (zero per-frame allocations)
	bool treeStyleInitialized;
	sf::Texture treeGlowTex;
	sf::Sprite treeGlowSprite;
	sf::Texture treeDiscTex[5]; // 0=green, 1=amber, 2=red, 3=blue, 4=skipped slate grey
	sf::Sprite treeDiscSprite;
	sf::VertexArray treeArcVA;
	sf::VertexArray badgeShadowVA;
	sf::VertexArray badgeGlowVA;
	sf::VertexArray badgeBodyVA;
	sf::VertexArray badgeOutlineVA;
	sf::VertexArray badgeDecorVA;
	sf::VertexArray opBtnGlowVA;
	sf::VertexArray opBtnBodyVA;
	sf::VertexArray opBtnSheenVA;
	sf::VertexArray opBtnOutlineVA;

	// Cached resources for drawNotImplemented() (zero per-frame allocations)
	bool niBgInitialized;
	sf::VertexArray niBgGradVA;
	sf::Texture niBlueprintTex;
	sf::Texture niVignetteTex;
	sf::Sprite niBlueprintSprite;
	sf::Sprite niVignetteSprite;
	sf::VertexArray niCardShadowVA;
	sf::VertexArray niCardGlowVA;
	sf::VertexArray niCardBodyVA;
	sf::VertexArray niCardOutlineVA;
	sf::RectangleShape niCardTopHighlight;
	sf::VertexArray niBtnGlowVA;
	sf::VertexArray niBtnBodyVA;
	sf::VertexArray niBtnOutlineVA;
	sf::ConvexShape niDiamond;
	sf::RectangleShape niDividerL;
	sf::RectangleShape niDividerR;
	sf::Text niHeaderText;
	sf::Text niMsgText;
	sf::Text niSubText;
	sf::Text niBtnText;
	float niCachedW;
	float niCachedH;
	int niCachedActId;
	std::string niCachedLabel;
	bool niCachedHover;
	bool niGeometryBuilt;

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
		sf::Vector2f dragWorldPos,
		bool showAvlBadges = true,
		bool showHintHighlight = false);

	void drawHoverTooltip(sf::RenderWindow& window,
		const sf::Font& font,
		const NodeVisualLayout* hoveredNode,
		sf::Vector2f screenMousePos,
		sf::Vector2f windowSize,
		bool showAvlBadges = true);

	void drawHeap(sf::RenderWindow& window,
		const sf::Font& font,
		const HeapLayoutEngine& layout,
		const HeapAnimationController& animator,
		int selectedIndex,
		int hoveredIndex,
		int recommendedIndex);

	void drawHeapHoverTooltip(sf::RenderWindow& window,
		const sf::Font& font,
		const HeapLayoutEngine& layout,
		int hoveredIndex,
		sf::Vector2f screenMousePos,
		sf::Vector2f windowSize);

	void computePanelButtons(const LevelManager& levelMgr,
		const sf::Font& font,
		int selectedNodeId,
		float panelX,
		float panelY,
		float panelW,
		float panelH,
		PanelButtonRect outButtons[MAX_PANEL_BUTTONS],
		int& outCount) const;

	void drawOperationPanel(sf::RenderWindow& window,
		const sf::Font& font,
		const LevelManager& levelMgr,
		const LayoutEngine& layout,
		int selectedNodeId,
		int hoveredActionId,
		float panelX,
		float panelY,
		float panelW,
		float panelH,
		bool showHintInfo = false);

	void drawNotImplemented(sf::RenderWindow& window,
		const sf::Font& font,
		int actId,
		const std::string& label,
		float winW,
		float winH,
		bool backHovered,
		float& outBtnX,
		float& outBtnY,
		float& outBtnW,
		float& outBtnH);

private:
	void initTreeNodeStyle();
	void drawCurvyGlowArc(sf::RenderWindow& window, float cx, float cy, float radius,
		float startAngle, float sweepAngle, float maxThickness, sf::Color color);
	void drawEdgeLine(sf::RenderWindow& window, float x1, float y1, float x2, float y2, float thickness, sf::Color color);
};
