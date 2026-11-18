#include "Renderer.h"
#include "GameFonts.h"
using namespace std;

Renderer::Renderer()
{
	nodeCircle.setPointCount(32);
	glowCircle.setPointCount(32);
}

void Renderer::drawEdgeLine(sf::RenderWindow& window, float x1, float y1, float x2, float y2, float thickness, sf::Color color)
{
	float dx = x2 - x1;
	float dy = y2 - y1;
	float len = sqrt(dx * dx + dy * dy);
	if (len < 0.001f)
	{
		return;
	}

	float nx = -dy / len * (thickness * 0.5f);
	float ny = dx / len * (thickness * 0.5f);

	sf::VertexArray quad(sf::Triangles, 6);
	quad[0] = sf::Vertex(sf::Vector2f(x1 + nx, y1 + ny), color);
	quad[1] = sf::Vertex(sf::Vector2f(x2 + nx, y2 + ny), color);
	quad[2] = sf::Vertex(sf::Vector2f(x2 - nx, y2 - ny), color);
	quad[3] = sf::Vertex(sf::Vector2f(x1 + nx, y1 + ny), color);
	quad[4] = sf::Vertex(sf::Vector2f(x2 - nx, y2 - ny), color);
	quad[5] = sf::Vertex(sf::Vector2f(x1 - nx, y1 - ny), color);
	window.draw(quad);
}

void Renderer::drawTree(sf::RenderWindow& window,
	const sf::Font& font,
	const LayoutEngine& layout,
	const AnimationController& animator,
	const LevelManager* levelMgr,
	int selectedNodeId,
	int hoveredNodeId,
	bool isDraggingNode,
	int draggedNodeId,
	sf::Vector2f dragWorldPos)
{
	int count = layout.getNodeCount();
	int levelMode = 0;
	int bossTargetKey = -999999;
	int expectedPivotId = 0;
	if (levelMgr != nullptr && levelMgr->getCurrentLevelDef() != nullptr)
	{
		levelMode = levelMgr->getCurrentLevelDef()->mode;
		expectedPivotId = levelMgr->getExpectedPivotId();
		if (levelMode == LEVEL_MODE_BOSS_OS)
		{
			bossTargetKey = levelMgr->getCurrentTargetKey();
		}
	}

	// 1. Draw parent-child edges
	for (int i = 0; i < count; i++)
	{
		const NodeVisualLayout* node = layout.getNodeAt(i);
		if (node == nullptr || node->parentId == 0)
		{
			continue;
		}
		const NodeVisualLayout* parent = layout.findNodeById(node->parentId);
		if (parent == nullptr)
		{
			continue;
		}

		float x1 = parent->x;
		float y1 = parent->y;
		float x2 = node->x;
		float y2 = node->y;
		animator.getAnimatedPosition(parent->id, x1, y1);
		animator.getAnimatedPosition(node->id, x2, y2);

		sf::Color edgeColor(145, 165, 220, 175);
		if (animator.getActiveVisitNodeId() == node->id)
		{
			edgeColor = sf::Color(80, 195, 255, 240);
		}
		drawEdgeLine(window, x1, y1, x2, y2, 3.0f, edgeColor);
	}

	// 2. Draw drag line if player is dragging a node horizontally to trigger rotation
	if (isDraggingNode && draggedNodeId > 0)
	{
		const NodeVisualLayout* dragged = layout.findNodeById(draggedNodeId);
		if (dragged != nullptr)
		{
			float sx = dragged->x;
			float sy = dragged->y;
			animator.getAnimatedPosition(dragged->id, sx, sy);
			drawEdgeLine(window, sx, sy, dragWorldPos.x, dragWorldPos.y, 4.0f, sf::Color(255, 215, 70, 230));
		}
	}

	// 3. Draw nodes, pulsing gold pivot ring, and badges
	sf::Text textItem;
	const sf::Font* nodeFont = GameFonts::manlineSlabsFont();
	textItem.setFont(nodeFont != nullptr ? *nodeFont : font);
	float pulse = 0.5f + 0.5f * sin(pulseClock.getElapsedTime().asSeconds() * 4.0f);

	for (int i = 0; i < count; i++)
	{
		const NodeVisualLayout* node = layout.getNodeAt(i);
		if (node == nullptr) continue;

		float cx = node->x;
		float cy = node->y;
		animator.getAnimatedPosition(node->id, cx, cy);
		float r = node->radius;

		int bf = node->balanceFactor;
		bool isViolation = (bf < -1 || bf > 1);
		bool isVisited = (animator.getActiveVisitNodeId() == node->id || animator.getActiveCompareNodeId() == node->id);
		bool isRotatePivot = (animator.getActiveRotatePivotId() == node->id);
		bool isBossTarget = (levelMode == LEVEL_MODE_BOSS_OS && node->key == bossTargetKey);
		bool isTaggedUnbalanced = (levelMode == LEVEL_MODE_BADGES && levelMgr != nullptr && levelMgr->isUnbalancedNodeFound(node->id));
		bool isSelected = (node->id == selectedNodeId);
		bool isHovered = (node->id == hoveredNodeId);

		sf::Color fillColor(24, 64, 52, 235);
		sf::Color outlineColor(75, 225, 135, 240);

		if (isViolation)
		{
			fillColor = sf::Color(92, 24, 38, 240);
			outlineColor = sf::Color(245, 75, 85, 255);
		}
		else if (levelMode != LEVEL_MODE_BADGES && (bf == 1 || bf == -1))
		{
			fillColor = sf::Color(68, 58, 26, 235);
			outlineColor = sf::Color(245, 200, 65, 240);
		}

		if (isBossTarget)
		{
			outlineColor = sf::Color(255, 215, 0, 255);
		}
		if (isVisited || isRotatePivot)
		{
			fillColor = sf::Color(28, 78, 138, 245);
			outlineColor = sf::Color(90, 205, 255, 255);
		}

		// Outer glow for visited / selected / hovered / tagged
		if (isSelected || isHovered || isVisited || isTaggedUnbalanced)
		{
			float glowR = r + 7.0f;
			glowCircle.setRadius(glowR);
			glowCircle.setOrigin(glowR, glowR);
			glowCircle.setPosition(cx, cy);
			sf::Color gCol = isTaggedUnbalanced ? sf::Color(90, 240, 140, 110)
				: (isSelected ? sf::Color(250, 156, 223, 135) : sf::Color(100, 190, 255, 85));
			glowCircle.setFillColor(gCol);
			window.draw(glowCircle);
		}

		nodeCircle.setRadius(r);
		nodeCircle.setOrigin(r, r);
		nodeCircle.setPosition(cx, cy);
		nodeCircle.setFillColor(fillColor);
		nodeCircle.setOutlineThickness(isSelected ? 3.5f : 2.5f);
		nodeCircle.setOutlineColor(isSelected ? sf::Color(255, 240, 250) : outlineColor);
		window.draw(nodeCircle);

		// Pulsing gold ring on the expected pivot / next boss node (Part 2.4 & 5.2)
		if (expectedPivotId != 0 && node->id == expectedPivotId)
		{
			sf::CircleShape ring(r + 6.0f + pulse * 3.0f);
			ring.setOrigin(ring.getRadius(), ring.getRadius());
			ring.setPosition(cx, cy);
			ring.setFillColor(sf::Color::Transparent);
			ring.setOutlineThickness(3.0f);
			ring.setOutlineColor(sf::Color(255, 215, 0, static_cast<sf::Uint8>(150 + pulse * 105)));
			window.draw(ring);
		}

		// Key label centred inside node
		textItem.setString(to_string(node->key));
		textItem.setCharacterSize(r < 20.0f ? GameFonts::scaleFont(11u) : GameFonts::scaleFont(15u));
		textItem.setStyle(sf::Text::Bold);
		textItem.setFillColor(sf::Color::White);
		sf::FloatRect kb = textItem.getLocalBounds();
		textItem.setOrigin(kb.left + kb.width * 0.5f, kb.top + kb.height * 0.5f);
		textItem.setPosition(cx, cy - 2.0f);
		window.draw(textItem);

		// Draw Balance Factor Badge (with text + non-colour symbol: OK, ~, or !)
		if (count <= 80)
		{
			string bfSign = (bf > 0) ? ("+" + to_string(bf)) : to_string(bf);
			string sym = "OK";
			sf::Color badgeFill(28, 120, 72, 230);
			sf::Color badgeOutline(90, 235, 145, 235);

			if (isViolation)
			{
				sym = "!";
				badgeFill = sf::Color(165, 32, 45, 240);
				badgeOutline = sf::Color(255, 110, 115, 250);
			}
			else if (levelMode != LEVEL_MODE_BADGES && (bf == 1 || bf == -1))
			{
				sym = "~";
				badgeFill = sf::Color(135, 102, 20, 235);
				badgeOutline = sf::Color(255, 215, 80, 240);
			}

			if (isTaggedUnbalanced)
			{
				sym = "TAG";
				badgeFill = sf::Color(40, 145, 90, 245);
			}

			string badgeStr = "BF:" + bfSign + " " + sym;
			textItem.setString(badgeStr);
			textItem.setCharacterSize(GameFonts::scaleFont(10u));
			textItem.setStyle(sf::Text::Bold);
			sf::FloatRect bb = textItem.getLocalBounds();

			float bw = bb.width + 14.0f;
			float bh = 21.0f;
			float bx = cx - bw * 0.5f;
			float by = cy - r - bh - 5.0f;

			badgeRect.setSize(sf::Vector2f(bw, bh));
			badgeRect.setPosition(bx, by);
			badgeRect.setFillColor(badgeFill);
			badgeRect.setOutlineThickness(1.4f);
			badgeRect.setOutlineColor(badgeOutline);
			window.draw(badgeRect);

			textItem.setOrigin(bb.left + bb.width * 0.5f, bb.top + bb.height * 0.5f);
			textItem.setPosition(bx + bw * 0.5f, by + bh * 0.5f);
			window.draw(textItem);

			// Subtree size & height label below node
			string subLabel = "h:" + to_string(node->height) + " sz:" + to_string(node->size);
			textItem.setString(subLabel);
			textItem.setCharacterSize(GameFonts::scaleFont(10u));
			textItem.setStyle(sf::Text::Regular);
			textItem.setFillColor(sf::Color(190, 210, 245, 215));
			sf::FloatRect sb = textItem.getLocalBounds();
			textItem.setOrigin(sb.left + sb.width * 0.5f, sb.top);
			textItem.setPosition(cx, cy + r + 4.0f);
			window.draw(textItem);
		}
	}
}

void Renderer::drawHoverTooltip(sf::RenderWindow& window,
	const sf::Font& font,
	const NodeVisualLayout* hoveredNode,
	sf::Vector2f screenMousePos,
	sf::Vector2f windowSize)
{
	if (hoveredNode == nullptr)
	{
		return;
	}

	float w = 290.0f;
	float h = 148.0f;
	float x = screenMousePos.x + 20.0f;
	float y = screenMousePos.y - 14.0f;
	if (x + w > windowSize.x - 10.0f) x = screenMousePos.x - w - 16.0f;
	if (y + h > windowSize.y - 10.0f) y = windowSize.y - h - 10.0f;
	if (y < 10.0f) y = 10.0f;

	tooltipRect.setSize(sf::Vector2f(w, h));
	tooltipRect.setPosition(x, y);
	tooltipRect.setFillColor(sf::Color(18, 22, 44, 242));
	tooltipRect.setOutlineThickness(1.8f);
	tooltipRect.setOutlineColor(sf::Color(250, 156, 223, 220));
	window.draw(tooltipRect);

	const sf::Font* wormFont = GameFonts::manlineSlabsFont();
	const sf::Font& activeTooltipFont = (wormFont != nullptr) ? *wormFont : font;

	sf::Text t;
	t.setFont(activeTooltipFont);
	t.setCharacterSize(GameFonts::scaleFont(14u));
	t.setFillColor(sf::Color(250, 156, 223));
	t.setStyle(sf::Text::Bold);
	t.setString("ROOM KEY: " + to_string(hoveredNode->key) + " (ID #" + to_string(hoveredNode->id) + ")");
	t.setPosition(x + 14.0f, y + 10.0f);
	window.draw(t);

	t.setStyle(sf::Text::Regular);
	t.setCharacterSize(GameFonts::scaleFont(13u));
	t.setFillColor(sf::Color(215, 225, 248));

	int bf = hoveredNode->balanceFactor;
	string bfStatus = (bf >= -1 && bf <= 1) ? " [Balanced]" : " [VIOLATION!]";

	t.setString("Height: " + to_string(hoveredNode->height) + "   Depth: " + to_string(hoveredNode->depth));
	t.setPosition(x + 14.0f, y + 44.0f);
	window.draw(t);

	t.setString("Balance Factor: " + to_string(bf) + bfStatus);
	t.setPosition(x + 14.0f, y + 74.0f);
	window.draw(t);

	t.setString("Subtree Size: " + to_string(hoveredNode->size));
	t.setPosition(x + 14.0f, y + 104.0f);
	window.draw(t);
}

static const unsigned int PANEL_BUTTON_FONT_SIZE = 18u;

std::vector<PanelButtonRect> Renderer::computePanelButtons(const LevelManager& levelMgr,
	const sf::Font& font,
	int selectedNodeId,
	float panelX,
	float panelY,
	float panelW,
	float panelH) const
{
	std::vector<PanelButtonRect> buttons;
	const LevelDefinition* def = levelMgr.getCurrentLevelDef();
	int mode = (def != nullptr) ? def->mode : LEVEL_MODE_BADGES;

	// Check whether selected node legally supports Rotate Left / Rotate Right
	const AVLTree* tree = levelMgr.getTree();
	AVLNode* selNode = nullptr;
	if (tree != nullptr && selectedNodeId != 0)
	{
		AVLNode* stack[128];
		int top = 0;
		if (tree->getRoot() != nullptr) stack[top++] = tree->getRoot();
		while (top > 0)
		{
			top--;
			AVLNode* cur = stack[top];
			if (cur->id == selectedNodeId)
			{
				selNode = cur;
				break;
			}
			if (cur->left != nullptr && top < 127) stack[top++] = cur->left;
			if (cur->right != nullptr && top < 127) stack[top++] = cur->right;
		}
	}

	bool canRotLeft = (selNode != nullptr && selNode->right != nullptr);
	bool canRotRight = (selNode != nullptr && selNode->left != nullptr);
	if (mode == LEVEL_MODE_DOUBLE_ROT && levelMgr.getDoubleRotStep() == 0)
	{
		canRotLeft = false;
		canRotRight = false;
	}

	// Build exact per-mode button list (unchanged set and enable/disable logic)
	auto appendEntry = [&](int actId, const string& lbl, bool en)
	{
		PanelButtonRect r;
		r.actionId = actId;
		r.label = lbl;
		r.enabled = en;
		buttons.push_back(r);
	};

	if (mode == LEVEL_MODE_DOUBLE_ROT && levelMgr.getDoubleRotStep() == 0)
	{
		appendEntry(PANEL_ACT_IDENTIFY_LR, "Identify LR", true);
		appendEntry(PANEL_ACT_IDENTIFY_RL, "Identify RL", true);
	}
	else if (mode == LEVEL_MODE_PREDICT || mode == LEVEL_MODE_ENDLESS)
	{
		appendEntry(PANEL_ACT_PREDICT_NONE, "Predict NONE", true);
		appendEntry(PANEL_ACT_PREDICT_LL,   "Predict LL",   true);
		appendEntry(PANEL_ACT_PREDICT_RR,   "Predict RR",   true);
		appendEntry(PANEL_ACT_PREDICT_LR,   "Predict LR",   true);
		appendEntry(PANEL_ACT_PREDICT_RL,   "Predict RL",   true);
	}
	else if (mode == LEVEL_MODE_BOSS_OS)
	{
		appendEntry(PANEL_ACT_BOSS_AUTO, "Auto-Step", true);
	}

	// Always present in Act 3: Rotate Left, Rotate Right, Undo, Reset Level, Back to Map
	appendEntry(PANEL_ACT_ROTATE_LEFT,  "Rotate Left",  canRotLeft);
	appendEntry(PANEL_ACT_ROTATE_RIGHT, "Rotate Right", canRotRight);
	appendEntry(PANEL_ACT_UNDO,         "Undo",         levelMgr.canUndo());
	appendEntry(PANEL_ACT_RESET,        "Reset Level",  true);
	appendEntry(PANEL_ACT_BACK_TO_MAP,  "Back to Map",  true);

	// Measure the widest label in this mode to define a uniform column width with generous padding
	const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
	const sf::Font& measureFont = (bodyFont != nullptr) ? *bodyFont : font;
	sf::Text measureTxt("", measureFont, PANEL_BUTTON_FONT_SIZE);
	measureTxt.setStyle(sf::Text::Bold);

	float maxLabelW = 0.0f;
	for (size_t i = 0; i < buttons.size(); i++)
	{
		measureTxt.setString(buttons[i].label);
		float lw = measureTxt.getLocalBounds().width;
		if (lw > maxLabelW) maxLabelW = lw;
	}

	const float leftPad = 14.0f;
	const float horizontalPad = 48.0f; // 24px padding on left and right
	float maxAvailW = panelW - leftPad * 2.0f;
	float colW = maxLabelW + horizontalPad;
	if (colW < 220.0f) colW = 220.0f;
	if (colW > maxAvailW) colW = maxAvailW;

	float startY = (mode == LEVEL_MODE_ENDLESS) ? (panelY + 158.0f) : (panelY + 146.0f);
	float bottomPad = 12.0f;
	int stackedCount = static_cast<int>(buttons.size()) - 1; // all except Back to Map
	float btnH = (stackedCount >= 8) ? 43.0f : 46.0f;
	float gap = (stackedCount >= 8) ? 7.0f : 10.0f;

	float backBtnH = 44.0f;
	float backY = panelY + panelH - backBtnH - bottomPad;

	// Ensure stacked vertical buttons never collide with Back to Map on shorter windows
	float availStackH = backY - startY - 10.0f;
	float neededH = static_cast<float>(stackedCount) * btnH +
		static_cast<float>(stackedCount > 1 ? stackedCount - 1 : 0) * gap;
	if (stackedCount > 0 && neededH > availStackH && availStackH > 60.0f)
	{
		gap = 5.0f;
		btnH = (availStackH - static_cast<float>(stackedCount - 1) * gap) / static_cast<float>(stackedCount);
		if (btnH < 30.0f) btnH = 30.0f;
	}

	float x = panelX + leftPad;
	float y = startY;
	for (int i = 0; i < stackedCount; i++)
	{
		buttons[i].x = x;
		buttons[i].y = y;
		buttons[i].w = colW;
		buttons[i].h = btnH;
		y += btnH + gap;
	}

	// Bottom Back to Map button aligned to the same vertical column
	if (!buttons.empty())
	{
		PanelButtonRect& backBtn = buttons.back();
		backBtn.x = x;
		backBtn.y = backY;
		backBtn.w = colW;
		backBtn.h = backBtnH;
	}

	return buttons;
}

void Renderer::drawOperationPanel(sf::RenderWindow& window,
	const sf::Font& font,
	const LevelManager& levelMgr,
	const LayoutEngine& layout,
	int selectedNodeId,
	int hoveredActionId,
	float panelX,
	float panelY,
	float panelW,
	float panelH)
{
	sf::RectangleShape panel(sf::Vector2f(panelW, panelH));
	panel.setPosition(panelX, panelY);
	panel.setFillColor(sf::Color(18, 22, 46, 225));
	panel.setOutlineThickness(1.8f);
	panel.setOutlineColor(sf::Color(250, 156, 223, 155));
	window.draw(panel);

	const sf::Font* nodeFont = GameFonts::manlineSlabsFont();
	const sf::Font& infoFont = (nodeFont != nullptr) ? *nodeFont : font;

	sf::Text txt;
	txt.setFont(infoFont);
	txt.setCharacterSize(GameFonts::scaleFont(14u));
	txt.setStyle(sf::Text::Bold);
	txt.setFillColor(sf::Color(250, 156, 223));
	txt.setString("OPERATION PANEL");
	txt.setPosition(panelX + 14.0f, panelY + 10.0f);
	window.draw(txt);

	const LevelDefinition* def = levelMgr.getCurrentLevelDef();
	int mode = (def != nullptr) ? def->mode : LEVEL_MODE_BADGES;

	txt.setFont(infoFont);
	txt.setCharacterSize(GameFonts::scaleFont(13u));
	txt.setStyle(sf::Text::Regular);
	txt.setFillColor(sf::Color(210, 222, 248));

	string selLine = "Selected: NONE";
	if (selectedNodeId > 0)
	{
		const NodeVisualLayout* sel = layout.findNodeById(selectedNodeId);
		if (sel != nullptr)
		{
			selLine = "Selected: [" + to_string(sel->key) + "] (BF=" + to_string(sel->balanceFactor) + ")";
		}
	}

	if (mode == LEVEL_MODE_BADGES)
	{
		txt.setString("Tagged: " + to_string(levelMgr.getUnbalancedFoundCount()) + " / " +
			to_string(levelMgr.getUnbalancedTotal()) +
			"\n" + selLine +
			"\nClick all RED [!] rooms.\nGreen [OK]: -1, 0, +1.");
		txt.setPosition(panelX + 14.0f, panelY + 40.0f);
		window.draw(txt);
	}
	else if (mode == LEVEL_MODE_SINGLE_ROT)
	{
		txt.setString("Stage: " + to_string(levelMgr.getCurrentStage() + 1) + " / " +
			to_string(levelMgr.getTotalStages()) +
			"\n" + selLine +
			"\n1) Click gold-ring pivot\n2) Click Rotate Left/Right");
		txt.setPosition(panelX + 14.0f, panelY + 40.0f);
		window.draw(txt);
	}
	else if (mode == LEVEL_MODE_DOUBLE_ROT)
	{
		int dStep = levelMgr.getDoubleRotStep();
		string stepDesc = (dStep == 0) ? "Step 1/3: Identify LR/RL"
			: ((dStep == 1) ? "Step 2/3: Rotate Child" : "Step 3/3: Rotate Pivot");
		txt.setString("Stage: " + to_string(levelMgr.getCurrentStage() + 1) + " / " +
			to_string(levelMgr.getTotalStages()) +
			"\n" + stepDesc + "\n" + selLine);
		txt.setPosition(panelX + 14.0f, panelY + 40.0f);
		window.draw(txt);
	}
	else if (mode == LEVEL_MODE_PREDICT)
	{
		txt.setStyle(sf::Text::Bold);
		txt.setCharacterSize(GameFonts::scaleFont(18u));
		txt.setFillColor(sf::Color(255, 215, 70));
		txt.setString("Next key: " + to_string(levelMgr.getNextPredictionKey()));
		txt.setPosition(panelX + 14.0f, panelY + 42.0f);
		window.draw(txt);

		txt.setStyle(sf::Text::Regular);
		txt.setCharacterSize(GameFonts::scaleFont(13u));
		txt.setFillColor(sf::Color(200, 215, 245));
		int totalKeys = (def != nullptr) ? def->stageKeyCounts[0] : 8;
		txt.setString("Inserted: " + to_string(levelMgr.getCurrentSubIndex()) + " / " + to_string(totalKeys) +
			"\n" + selLine);
		txt.setPosition(panelX + 14.0f, panelY + 76.0f);
		window.draw(txt);
	}
	else if (mode == LEVEL_MODE_BOSS_OS)
	{
		int nextKey = levelMgr.getBossNextExpectedNodeKey();
		txt.setString("Target k: #" + to_string(levelMgr.getCurrentKMostValuable()) + " most valuable" +
			"\nSmallest idx: " + to_string(levelMgr.getCurrentTargetSmallestIndex()) +
			" of " + to_string(levelMgr.getBossTotalSize()) +
			"\nNext node key: " + (nextKey != 0 ? to_string(nextKey) : "DONE") +
			"\n" + selLine);
		txt.setPosition(panelX + 14.0f, panelY + 40.0f);
		window.draw(txt);
	}
	else if (mode == LEVEL_MODE_ENDLESS)
	{
		float barX = panelX + 14.0f;
		float barY = panelY + 42.0f;
		float barW = panelW - 28.0f;
		float barH = 18.0f;
		float interval = levelMgr.getEndlessOpInterval();
		float ratio = (interval > 0.01f) ? (levelMgr.getEndlessOpTimer() / interval) : 0.0f;
		if (ratio < 0.0f) ratio = 0.0f;
		if (ratio > 1.0f) ratio = 1.0f;

		sf::RectangleShape barBg(sf::Vector2f(barW, barH));
		barBg.setPosition(barX, barY);
		barBg.setFillColor(sf::Color(30, 35, 62, 230));
		barBg.setOutlineThickness(1.4f);
		barBg.setOutlineColor(sf::Color(180, 195, 235, 190));
		window.draw(barBg);

		sf::Uint8 rCol = static_cast<sf::Uint8>(70.0f + 175.0f * ratio);
		sf::Uint8 gCol = static_cast<sf::Uint8>(220.0f - 165.0f * ratio);
		sf::RectangleShape barFill(sf::Vector2f(barW * ratio, barH));
		barFill.setPosition(barX, barY);
		barFill.setFillColor(sf::Color(rCol, gCol, 75, 240));
		window.draw(barFill);

		txt.setStyle(sf::Text::Bold);
		txt.setCharacterSize(GameFonts::scaleFont(15u));
		txt.setFillColor(sf::Color(255, 220, 85));
		string opStr = levelMgr.isEndlessNextDelete() ? "DELETE " : "INSERT ";
		txt.setString("Next: " + opStr + to_string(levelMgr.getEndlessNextKey()));
		txt.setPosition(panelX + 14.0f, barY + 24.0f);
		window.draw(txt);

		txt.setStyle(sf::Text::Regular);
		txt.setCharacterSize(GameFonts::scaleFont(12u));
		txt.setFillColor(sf::Color(200, 215, 245));
		txt.setString("Ops: " + to_string(levelMgr.getEndlessOpsCompleted()) +
			"  |  Time: " + to_string(static_cast<int>(levelMgr.getEndlessElapsedSeconds())) + "s" +
			"\nAlarm: " + to_string(levelMgr.getScoreSystem().getAlarmSteps()) + " / " +
			to_string(levelMgr.getScoreSystem().getAlarmCapacity()));
		txt.setPosition(panelX + 14.0f, barY + 52.0f);
		window.draw(txt);
	}

	// Draw shared vertical operation buttons using computePanelButtons()
	std::vector<PanelButtonRect> buttons = computePanelButtons(
		levelMgr, font, selectedNodeId, panelX, panelY, panelW, panelH);

	sf::RectangleShape btnRect;
	sf::Text btnTxt;
	btnTxt.setFont(infoFont);

	for (size_t i = 0; i < buttons.size(); i++)
	{
		const PanelButtonRect& b = buttons[i];
		bool hov = (b.enabled && hoveredActionId == b.actionId);

		btnRect.setSize(sf::Vector2f(b.w, b.h));
		btnRect.setPosition(b.x, b.y);

		if (!b.enabled)
		{
			btnRect.setFillColor(sf::Color(60, 60, 60, 180));
			btnRect.setOutlineThickness(1.2f);
			btnRect.setOutlineColor(sf::Color(100, 100, 110, 140));
			btnTxt.setFillColor(sf::Color(145, 145, 155, 190));
		}
		else
		{
			if (b.actionId == PANEL_ACT_BACK_TO_MAP)
			{
				btnRect.setFillColor(hov ? sf::Color(80, 95, 150, 240) : sf::Color(48, 56, 98, 225));
				btnRect.setOutlineColor(hov ? sf::Color(255, 235, 250) : sf::Color(160, 180, 235, 195));
			}
			else
			{
				btnRect.setFillColor(hov ? sf::Color(180, 88, 200, 245) : sf::Color(130, 60, 155, 230));
				btnRect.setOutlineColor(hov ? sf::Color(255, 240, 250) : sf::Color(235, 150, 220, 205));
			}
			btnRect.setOutlineThickness(hov ? 2.2f : 1.6f);
			btnTxt.setFillColor(sf::Color::White);
		}
		window.draw(btnRect);

		btnTxt.setCharacterSize(PANEL_BUTTON_FONT_SIZE);
		btnTxt.setStyle(sf::Text::Bold);
		btnTxt.setString(b.label);
		sf::FloatRect tb = btnTxt.getLocalBounds();
		btnTxt.setOrigin(tb.left + tb.width * 0.5f, tb.top + tb.height * 0.5f);
		btnTxt.setPosition(b.x + b.w * 0.5f, b.y + b.h * 0.5f);
		window.draw(btnTxt);
	}
}

void Renderer::drawNotImplemented(sf::RenderWindow& window,
	const sf::Font& font,
	int actId,
	const string& label,
	float winW,
	float winH,
	bool backHovered,
	float& outBtnX,
	float& outBtnY,
	float& outBtnW,
	float& outBtnH)
{
	sf::RectangleShape bg(sf::Vector2f(winW, winH));
	bg.setFillColor(sf::Color(10, 13, 28));
	window.draw(bg);

	float cardW = 760.0f;
	float cardH = 360.0f;
	float cardX = (winW - cardW) * 0.5f;
	float cardY = (winH - cardH) * 0.5f;

	sf::RectangleShape card(sf::Vector2f(cardW, cardH));
	card.setPosition(cardX, cardY);
	card.setFillColor(sf::Color(24, 28, 52, 230));
	card.setOutlineThickness(2.0f);
	card.setOutlineColor(sf::Color(250, 156, 223, 180));
	window.draw(card);

	const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
	const sf::Font& body = (bodyFont != nullptr) ? *bodyFont : font;

	sf::Text header("ACT " + to_string(actId) + " - " + label, font, GameFonts::scaleFont(26u));
	header.setStyle(sf::Text::Bold);
	header.setFillColor(sf::Color(250, 156, 223));
	sf::FloatRect hb = header.getLocalBounds();
	header.setOrigin(hb.left + hb.width * 0.5f, hb.top);
	header.setPosition(winW * 0.5f, cardY + 62.0f);
	window.draw(header);

	sf::Text msg("Not yet implemented", body, GameFonts::scaleFont(22u));
	msg.setFillColor(sf::Color(245, 200, 90));
	sf::FloatRect mb = msg.getLocalBounds();
	msg.setOrigin(mb.left + mb.width * 0.5f, mb.top);
	msg.setPosition(winW * 0.5f, cardY + 148.0f);
	window.draw(msg);

	outBtnW = 280.0f;
	outBtnH = 56.0f;
	outBtnX = (winW - outBtnW) * 0.5f;
	outBtnY = cardY + cardH - 102.0f;

	sf::RectangleShape btn(sf::Vector2f(outBtnW, outBtnH));
	btn.setPosition(outBtnX, outBtnY);
	btn.setFillColor(backHovered ? sf::Color(175, 85, 195, 245) : sf::Color(135, 62, 155, 225));
	btn.setOutlineThickness(2.0f);
	btn.setOutlineColor(backHovered ? sf::Color::White : sf::Color(250, 156, 223, 200));
	window.draw(btn);

	sf::Text btnText("Back to Map", body, GameFonts::scaleFont(16u));
	btnText.setStyle(sf::Text::Bold);
	btnText.setFillColor(sf::Color::White);
	sf::FloatRect bb = btnText.getLocalBounds();
	btnText.setOrigin(bb.left + bb.width * 0.5f, bb.top + bb.height * 0.5f);
	btnText.setPosition(outBtnX + outBtnW * 0.5f, outBtnY + outBtnH * 0.5f);
	window.draw(btnText);
}
