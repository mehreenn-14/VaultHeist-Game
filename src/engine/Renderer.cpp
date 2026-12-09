#include "engine/Renderer.h"
#include "engine/GameFonts.h"
#include "engine/GameSettings.h"
#include "screens/StartupScreen.h"
using namespace std;

namespace VaultBackdrop
{
	static inline sf::Uint8 clampByte(int v)
	{
		if (v < 0) return 0;
		if (v > 255) return 255;
		return static_cast<sf::Uint8>(v);
	}

	void buildVerticalGradient(sf::VertexArray& va, float x, float y, float w, float h)
	{
		va.clear();
		va.setPrimitiveType(sf::Triangles);
		va.append(sf::Vertex(sf::Vector2f(x,     y),     COL_BG_TOP));
		va.append(sf::Vertex(sf::Vector2f(x + w, y),     COL_BG_TOP));
		va.append(sf::Vertex(sf::Vector2f(x + w, y + h), COL_BG_BOTTOM));
		va.append(sf::Vertex(sf::Vector2f(x,     y),     COL_BG_TOP));
		va.append(sf::Vertex(sf::Vector2f(x + w, y + h), COL_BG_BOTTOM));
		va.append(sf::Vertex(sf::Vector2f(x,     y + h), COL_BG_BOTTOM));
	}

	void buildBlueprintGridTexture(sf::Texture& outTex)
	{
		// Faint vault schematic grid: thin (90, 205, 255, 18) lines every 48px
		const unsigned int S = 192u; // 4 x 48px tile
		sf::Image img;
		img.create(S, S, sf::Color(0, 0, 0, 0));

		for (unsigned int y = 0; y < S; ++y)
		{
			bool rowMinor = (y % 48u == 0u);
			bool rowMajor = (y == 0u);
			for (unsigned int x = 0; x < S; ++x)
			{
				bool colMinor = (x % 48u == 0u);
				bool colMajor = (x == 0u);

				if (rowMinor || colMinor)
				{
					sf::Uint8 a = 18u;
					if (rowMajor || colMajor) a = 24u;
					// Tiny faint crosshair accent at major 192px intersections
					unsigned int dx = (x < 96u) ? x : (S - x);
					unsigned int dy = (y < 96u) ? y : (S - y);
					if ((dx <= 4u && dy == 0u) || (dy <= 4u && dx == 0u))
					{
						a = 38u;
					}
					img.setPixel(x, y, sf::Color(90, 205, 255, a));
				}
			}
		}

		outTex.loadFromImage(img);
		outTex.setRepeated(true);
		outTex.setSmooth(false);
	}

	void buildVignetteTexture(sf::Texture& outTex)
	{
		const unsigned int S = 256u;
		sf::Image img;
		img.create(S, S, sf::Color(0, 0, 0, 0));

		const float invHalf = 2.0f / static_cast<float>(S - 1u);
		for (unsigned int y = 0; y < S; ++y)
		{
			float ny = static_cast<float>(y) * invHalf - 1.0f;
			for (unsigned int x = 0; x < S; ++x)
			{
				float nx = static_cast<float>(x) * invHalf - 1.0f;
				float r = std::sqrt(nx * nx + ny * ny);
				float t = (r - 0.40f) / (1.36f - 0.40f);
				if (t < 0.0f) t = 0.0f;
				if (t > 1.0f) t = 1.0f;
				float s = t * t * (3.0f - 2.0f * t);
				sf::Uint8 a = static_cast<sf::Uint8>(s * 212.0f);
				img.setPixel(x, y, sf::Color(3, 5, 12, a));
			}
		}

		outTex.loadFromImage(img);
		outTex.setSmooth(true);
	}

	void buildRadialGlowTexture(sf::Texture& outTex, sf::Color col, sf::Uint8 peakAlpha)
	{
		const unsigned int S = 256u;
		sf::Image img;
		img.create(S, S, sf::Color(col.r, col.g, col.b, 0));

		const float invHalf = 2.0f / static_cast<float>(S - 1u);
		for (unsigned int y = 0; y < S; ++y)
		{
			float ny = static_cast<float>(y) * invHalf - 1.0f;
			for (unsigned int x = 0; x < S; ++x)
			{
				float nx = static_cast<float>(x) * invHalf - 1.0f;
				float r = std::sqrt(nx * nx + ny * ny);
				if (r >= 1.0f) continue;
				float falloff = 1.0f - r;
				falloff = falloff * falloff;
				sf::Uint8 a = static_cast<sf::Uint8>(static_cast<float>(peakAlpha) * falloff);
				img.setPixel(x, y, sf::Color(col.r, col.g, col.b, a));
			}
		}

		outTex.loadFromImage(img);
		outTex.setSmooth(true);
	}

	void buildNodeGradientTexture(sf::Texture& outTex, sf::Color topLeftCol, sf::Color bottomRightCol)
	{
		// Antialiased 128x128 circle with radial highlight at top-left, shading darker toward bottom-right
		const unsigned int S = 128u;
		sf::Image img;
		img.create(S, S, sf::Color(0, 0, 0, 0));

		const float center = (static_cast<float>(S) - 1.0f) * 0.5f;
		const float radius = center - 1.5f;
		// Off-center highlight source at top-left of disc
		const float hiX = center - radius * 0.34f;
		const float hiY = center - radius * 0.36f;
		const float maxGradDist = radius * 1.68f;

		for (unsigned int y = 0; y < S; ++y)
		{
			float fy = static_cast<float>(y);
			float dyC = fy - center;
			for (unsigned int x = 0; x < S; ++x)
			{
				float fx = static_cast<float>(x);
				float dxC = fx - center;
				float distC = std::sqrt(dxC * dxC + dyC * dyC);
				if (distC > radius + 1.0f) continue;

				// Smooth edge antialiasing
				float alphaF = 1.0f;
				if (distC > radius - 1.0f)
				{
					alphaF = (radius + 1.0f - distC) * 0.5f;
					if (alphaF < 0.0f) alphaF = 0.0f;
					if (alphaF > 1.0f) alphaF = 1.0f;
				}

				float dxH = fx - hiX;
				float dyH = fy - hiY;
				float t = std::sqrt(dxH * dxH + dyH * dyH) / maxGradDist;
				if (t < 0.0f) t = 0.0f;
				if (t > 1.0f) t = 1.0f;
				// Smooth curved specular falloff
				float s = std::pow(t, 0.82f);

				sf::Uint8 r = clampByte(static_cast<int>(topLeftCol.r + (bottomRightCol.r - topLeftCol.r) * s));
				sf::Uint8 g = clampByte(static_cast<int>(topLeftCol.g + (bottomRightCol.g - topLeftCol.g) * s));
				sf::Uint8 b = clampByte(static_cast<int>(topLeftCol.b + (bottomRightCol.b - topLeftCol.b) * s));
				sf::Uint8 a = static_cast<sf::Uint8>(alphaF * 255.0f);
				img.setPixel(x, y, sf::Color(r, g, b, a));
			}
		}

		outTex.loadFromImage(img);
		outTex.setSmooth(true);
	}
}

Renderer::Renderer()
	: treeStyleInitialized(false)
	, niBgInitialized(false)
	, niCachedW(0.0f)
	, niCachedH(0.0f)
	, niCachedActId(-1)
	, niCachedLabel("")
	, niCachedHover(false)
	, niGeometryBuilt(false)
{
	nodeCircle.setPointCount(48);
	glowCircle.setPointCount(48);
}

void Renderer::initTreeNodeStyle()
{
	if (treeStyleInitialized) return;
	VaultBackdrop::buildRadialGlowTexture(treeGlowTex, sf::Color::White, 255u);
	treeGlowSprite.setTexture(treeGlowTex, true);
	treeGlowSprite.setOrigin(128.0f, 128.0f);

	// 0: Balanced emerald, 1: Warning amber/gold, 2: Violation crimson, 3: Visited/focus blue
	VaultBackdrop::buildNodeGradientTexture(treeDiscTex[0], sf::Color(68, 178, 128), sf::Color(14, 42, 34));
	VaultBackdrop::buildNodeGradientTexture(treeDiscTex[1], sf::Color(175, 138, 48), sf::Color(44, 34, 14));
	VaultBackdrop::buildNodeGradientTexture(treeDiscTex[2], sf::Color(192, 54, 76),  sf::Color(58, 14, 24));
	VaultBackdrop::buildNodeGradientTexture(treeDiscTex[3], sf::Color(70, 170, 240), sf::Color(18, 46, 98));
	// 4: Neutral slate grey for pruned / skipped subtrees (distinct from visited blue)
	VaultBackdrop::buildNodeGradientTexture(treeDiscTex[4], sf::Color(118, 124, 140), sf::Color(36, 40, 50));

	treeDiscSprite.setTexture(treeDiscTex[0], true);
	treeDiscSprite.setOrigin(64.0f, 64.0f);
	treeStyleInitialized = true;
}

void Renderer::drawCurvyGlowArc(sf::RenderWindow& window, float cx, float cy, float radius,
	float startAngle, float sweepAngle, float maxThickness, sf::Color color)
{
	const int SEGS = 22;
	const float PI_F = 3.14159265358979323846f;

	treeArcVA.clear();
	treeArcVA.setPrimitiveType(sf::TriangleStrip);

	for (int s = 0; s <= SEGS; ++s)
	{
		float frac = static_cast<float>(s) / static_cast<float>(SEGS);
		float ang = startAngle + sweepAngle * frac;
		// Smooth sine taper so arc ribbons curve gracefully to fine glowing tips
		float taper = std::sin(frac * PI_F);
		float halfW = maxThickness * 0.5f * (0.15f + 0.85f * taper);
		sf::Uint8 a = static_cast<sf::Uint8>(static_cast<float>(color.a) * (0.18f + 0.82f * taper));
		sf::Color vCol(color.r, color.g, color.b, a);

		float ca = std::cos(ang);
		float sa = std::sin(ang);
		float rOut = radius + halfW;
		float rIn  = radius - halfW;
		treeArcVA.append(sf::Vertex(sf::Vector2f(cx + ca * rOut, cy + sa * rOut), vCol));
		treeArcVA.append(sf::Vertex(sf::Vector2f(cx + ca * rIn,  cy + sa * rIn),  vCol));
	}

	window.draw(treeArcVA);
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

	sf::Vertex quad[6];
	quad[0] = sf::Vertex(sf::Vector2f(x1 + nx, y1 + ny), color);
	quad[1] = sf::Vertex(sf::Vector2f(x2 + nx, y2 + ny), color);
	quad[2] = sf::Vertex(sf::Vector2f(x2 - nx, y2 - ny), color);
	quad[3] = sf::Vertex(sf::Vector2f(x1 + nx, y1 + ny), color);
	quad[4] = sf::Vertex(sf::Vector2f(x2 - nx, y2 - ny), color);
	quad[5] = sf::Vertex(sf::Vector2f(x1 - nx, y1 - ny), color);
	window.draw(quad, 6, sf::Triangles);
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
	sf::Vector2f dragWorldPos,
	bool showAvlBadges,
	bool showHintHighlight)
{
	int count = layout.getNodeCount();
	int levelMode = 0;
	int bossTargetKey = -999999;
	int expectedPivotId = 0;
	bool isAct1Or2 = false;
	if (levelMgr != nullptr && levelMgr->getCurrentLevelDef() != nullptr)
	{
		levelMode = levelMgr->getCurrentLevelDef()->mode;
		isAct1Or2 = (levelMgr->isAct1Mode(levelMode) || levelMgr->isAct2Mode(levelMode));
		if (showHintHighlight)
		{
			expectedPivotId = levelMgr->getExpectedPivotId();
			if (levelMode == LEVEL_MODE_BOSS_OS)
			{
				bossTargetKey = levelMgr->getCurrentTargetKey();
			}
		}
	}
	bool avlVisualMode = showAvlBadges && !isAct1Or2;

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
		if (isAct1Or2 && levelMgr != nullptr &&
			(levelMgr->isAct2NodeSkipped(node->id) || levelMgr->isAct2NodeSkipped(parent->id)))
		{
			edgeColor = sf::Color(95, 102, 118, 95);
		}
		else if (animator.getActiveVisitNodeId() == node->id)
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

	// 3. Draw fancy glowing curvy nodes, pulsing gold pivot ring, and badges
	initTreeNodeStyle();
	sf::Text textItem;
	const sf::Font* nodeFont = GameFonts::manlineSlabsFont();
	const sf::Font& keyFontRef = (nodeFont != nullptr) ? *nodeFont : font;
	textItem.setFont(keyFontRef);
	float elapsed = pulseClock.getElapsedTime().asSeconds();
	float pulse = 0.5f + 0.5f * sin(elapsed * 3.6f);
	const float PI_F = 3.14159265358979323846f;
	bool colorblind = GameSettings::get().colorblindBadges;

	for (int i = 0; i < count; i++)
	{
		const NodeVisualLayout* node = layout.getNodeAt(i);
		if (node == nullptr) continue;

		float cx = node->x;
		float cy = node->y;
		animator.getAnimatedPosition(node->id, cx, cy);
		float r = node->radius;

		int bf = node->balanceFactor;
		int hlMode = animator.getNodeHighlightMode(node->id);
		bool isViolation = avlVisualMode && (bf < -1 || bf > 1);
		bool isVisited = (animator.getActiveVisitNodeId() == node->id || animator.getActiveCompareNodeId() == node->id);
		bool isRotatePivot = (animator.getActiveRotatePivotId() == node->id);
		bool isAlertNode = (animator.getActiveAlertNodeId() == node->id);
		bool isDupNode = (animator.getActiveDuplicateNodeId() == node->id);
		bool isInsertedNode = (animator.getActiveInsertNodeId() == node->id);
		bool isSwapNode = (animator.getActiveSwapNodeA() == node->id || animator.getActiveSwapNodeB() == node->id);
		bool isBossTarget = (levelMode == LEVEL_MODE_BOSS_OS && node->key == bossTargetKey);
		bool isTaggedUnbalanced = (levelMode == LEVEL_MODE_BADGES && levelMgr != nullptr && levelMgr->isUnbalancedNodeFound(node->id));
		bool isAct12Skipped = (hlMode == HIGHLIGHT_SKIPPED) ||
			(isAct1Or2 && levelMgr != nullptr && levelMgr->isAct2NodeSkipped(node->id));
		bool isHlResult = (hlMode == HIGHLIGHT_RESULT);
		bool isAct12Tagged = (isAct1Or2 && levelMgr != nullptr && levelMgr->isAct12NodeTagged(node->id));
		bool isAct12Target = (isAct1Or2 && levelMgr != nullptr && levelMgr->isAct12TargetNode(node->id));
		bool isSelected = (node->id == selectedNodeId);
		bool isHovered = (node->id == hoveredNodeId);
		bool isExpectedPivot = (expectedPivotId != 0 && node->id == expectedPivotId);

		int discIdx = 0; // balanced emerald
		sf::Color outlineColor(75, 225, 135, 245);

		if (avlVisualMode)
		{
			if (isViolation)
			{
				discIdx = 2; // violation crimson
				outlineColor = sf::Color(245, 75, 85, 255);
			}
			else if (levelMode != LEVEL_MODE_BADGES && (bf == 1 || bf == -1))
			{
				discIdx = 1; // warning amber/gold
				outlineColor = sf::Color(245, 200, 65, 245);
			}
			if (isAct12Skipped)
			{
				discIdx = 4;
				outlineColor = sf::Color(115, 122, 140, 165);
			}
		}
		else
		{
			if (isAct12Skipped)
			{
				discIdx = 4; // neutral slate grey (distinct from visited blue)
				outlineColor = sf::Color(115, 122, 140, 165);
			}
			else if (isAct12Tagged || isHlResult)
			{
				discIdx = 0;
				outlineColor = sf::Color(90, 245, 150, 255);
			}
			else if (isAct12Target)
			{
				discIdx = 1;
				outlineColor = sf::Color(255, 215, 0, 255);
			}
			else
			{
				discIdx = 0; // neutral emerald base for general BinaryTree / plain BST (visited stays cyan-blue)
				outlineColor = sf::Color(110, 210, 170, 235);
			}
		}

		if (isBossTarget)
		{
			outlineColor = sf::Color(255, 215, 0, 255);
		}
		if (isVisited || isRotatePivot || isInsertedNode || isSwapNode)
		{
			discIdx = 3; // visited/rotate blue
			outlineColor = sf::Color(90, 205, 255, 255);
		}
		if (isAlertNode || isDupNode)
		{
			discIdx = 2;
			outlineColor = sf::Color(255, 95, 105, 255);
		}

		float nodePhase = static_cast<float>(node->id) * 0.73f;
		float nodePulse = 0.5f + 0.5f * std::sin(elapsed * 2.1f + nodePhase);

		// A. Soft ambient radial glow halo behind every node
		sf::Color auraCol = outlineColor;
		float auraRadius = r * (2.05f + 0.12f * nodePulse);
		sf::Uint8 auraAlpha = static_cast<sf::Uint8>(72.0f + 26.0f * nodePulse);

		if (isSelected)
		{
			auraCol = sf::Color(250, 156, 223);
			auraRadius = r * 2.45f;
			auraAlpha = 155u;
		}
		else if (isVisited || isRotatePivot)
		{
			auraCol = sf::Color(90, 205, 255);
			auraRadius = r * 2.35f;
			auraAlpha = 145u;
		}
		else if (isTaggedUnbalanced)
		{
			auraCol = sf::Color(90, 245, 150);
			auraRadius = r * 2.30f;
			auraAlpha = 140u;
		}
		else if (isHovered)
		{
			auraRadius = r * 2.30f;
			auraAlpha = 135u;
		}

		float glowScale = (auraRadius * 2.0f) / 256.0f;
		treeGlowSprite.setScale(glowScale, glowScale);
		treeGlowSprite.setPosition(cx, cy);
		treeGlowSprite.setColor(sf::Color(auraCol.r, auraCol.g, auraCol.b, auraAlpha));
		window.draw(treeGlowSprite);

		// B. Soft drop shadow beneath the orb
		glowCircle.setRadius(r * 1.04f);
		glowCircle.setOrigin(r * 1.04f, r * 1.04f);
		glowCircle.setPosition(cx, cy + 4.5f);
		glowCircle.setFillColor(sf::Color(4, 6, 16, 118));
		glowCircle.setOutlineThickness(0.0f);
		window.draw(glowCircle);

		// C. Curvy, glowy orbital ring system around every node
		float orbitR = r + 4.4f + (isHovered ? 1.2f : 0.0f);
		float orbitRot = elapsed * 0.55f + nodePhase;

		// Faint continuous ethereal outer halo ring
		nodeCircle.setRadius(orbitR);
		nodeCircle.setOrigin(orbitR, orbitR);
		nodeCircle.setPosition(cx, cy);
		nodeCircle.setFillColor(sf::Color::Transparent);
		nodeCircle.setOutlineThickness(1.3f);
		nodeCircle.setOutlineColor(sf::Color(
			outlineColor.r, outlineColor.g, outlineColor.b,
			static_cast<sf::Uint8>((isHovered || isSelected) ? 125u : 68u)));
		window.draw(nodeCircle);

		// Two opposing sweeping curvy glowing arc crescents orbiting the node
		sf::Color arcTint = isSelected ? sf::Color(250, 175, 232, 225)
			: sf::Color(
				static_cast<sf::Uint8>((outlineColor.r + 255) / 2),
				static_cast<sf::Uint8>((outlineColor.g + 255) / 2),
				static_cast<sf::Uint8>((outlineColor.b + 255) / 2),
				static_cast<sf::Uint8>(isHovered ? 235u : 175u));
		drawCurvyGlowArc(window, cx, cy, orbitR, orbitRot,        1.75f, 2.8f, arcTint);
		drawCurvyGlowArc(window, cx, cy, orbitR, orbitRot + PI_F, 1.75f, 2.8f, arcTint);

		// Tiny glowing pearl accents at the mid-crest of each curvy arc
		for (int p = 0; p < 2; ++p)
		{
			float pAng = orbitRot + 0.875f + (p == 1 ? PI_F : 0.0f);
			float px = cx + std::cos(pAng) * orbitR;
			float py = cy + std::sin(pAng) * orbitR;
			glowCircle.setRadius(2.0f);
			glowCircle.setOrigin(2.0f, 2.0f);
			glowCircle.setPosition(px, py);
			glowCircle.setFillColor(sf::Color(255, 252, 255, isHovered ? 235u : 175u));
			glowCircle.setOutlineThickness(0.0f);
			window.draw(glowCircle);
		}

		// D. Glossy radial-gradient node circle body
		treeDiscSprite.setTexture(treeDiscTex[discIdx], false);
		float discScale = (r * 2.0f) / 128.0f;
		treeDiscSprite.setScale(discScale, discScale);
		treeDiscSprite.setPosition(cx, cy);
		treeDiscSprite.setColor(isAct12Skipped ? sf::Color(110, 115, 130, 155) : sf::Color::White);
		window.draw(treeDiscSprite);

		// Curved specular glass highlight crescent inside top-left of circle
		drawCurvyGlowArc(window, cx, cy, r - 3.6f, -PI_F * 0.92f, PI_F * 0.56f, 3.0f,
			sf::Color(255, 255, 255, 95));

		// Subtle 1px inner glassy rim
		nodeCircle.setRadius(r - 2.0f);
		nodeCircle.setOrigin(r - 2.0f, r - 2.0f);
		nodeCircle.setPosition(cx, cy);
		nodeCircle.setFillColor(sf::Color::Transparent);
		nodeCircle.setOutlineThickness(1.0f);
		nodeCircle.setOutlineColor(sf::Color(255, 255, 255, 72));
		window.draw(nodeCircle);

		// Crisp luminous main circle outline
		nodeCircle.setRadius(r);
		nodeCircle.setOrigin(r, r);
		nodeCircle.setPosition(cx, cy);
		nodeCircle.setFillColor(sf::Color::Transparent);
		nodeCircle.setOutlineThickness(isSelected ? 3.2f : 2.4f);
		nodeCircle.setOutlineColor(isSelected ? sf::Color(255, 232, 250) : outlineColor);
		window.draw(nodeCircle);

		// E. Pulsing glowy curvy gold ring on the expected pivot / next boss node
		if (isExpectedPivot)
		{
			float goldR = r + 7.2f + pulse * 2.4f;

			// Soft warm golden radial halo
			float goldGlowScale = ((goldR + 18.0f) * 2.0f) / 256.0f;
			treeGlowSprite.setScale(goldGlowScale, goldGlowScale);
			treeGlowSprite.setPosition(cx, cy);
			treeGlowSprite.setColor(sf::Color(255, 215, 65, static_cast<sf::Uint8>(75.0f + 55.0f * pulse)));
			window.draw(treeGlowSprite);

			// Soft continuous golden ring
			nodeCircle.setRadius(goldR);
			nodeCircle.setOrigin(goldR, goldR);
			nodeCircle.setPosition(cx, cy);
			nodeCircle.setFillColor(sf::Color::Transparent);
			nodeCircle.setOutlineThickness(1.8f);
			nodeCircle.setOutlineColor(sf::Color(255, 215, 60, static_cast<sf::Uint8>(120.0f + 95.0f * pulse)));
			window.draw(nodeCircle);

			// Two counter-rotating curvy glowing gold ribbon arcs + bright sparks
			float goldRot = -elapsed * 1.15f;
			sf::Color goldArc(255, 228, 105, static_cast<sf::Uint8>(190.0f + 65.0f * pulse));
			drawCurvyGlowArc(window, cx, cy, goldR, goldRot,        2.05f, 3.8f, goldArc);
			drawCurvyGlowArc(window, cx, cy, goldR, goldRot + PI_F, 2.05f, 3.8f, goldArc);

			for (int p = 0; p < 2; ++p)
			{
				float sAng = goldRot + 1.025f + (p == 1 ? PI_F : 0.0f);
				float sx = cx + std::cos(sAng) * goldR;
				float sy = cy + std::sin(sAng) * goldR;
				glowCircle.setRadius(3.0f);
				glowCircle.setOrigin(3.0f, 3.0f);
				glowCircle.setPosition(sx, sy);
				glowCircle.setFillColor(sf::Color(255, 248, 200, static_cast<sf::Uint8>(195.0f + 60.0f * pulse)));
				glowCircle.setOutlineThickness(0.0f);
				window.draw(glowCircle);
			}
		}

		// Key label centred inside node
		textItem.setFont(keyFontRef);
		textItem.setString(to_string(node->key));
		textItem.setCharacterSize(r < 20.0f ? GameFonts::scaleFont(11u) : GameFonts::scaleFont(15u));
		textItem.setStyle(sf::Text::Bold);
		textItem.setFillColor(sf::Color::White);
		sf::FloatRect kb = textItem.getLocalBounds();
		textItem.setOrigin(kb.left + kb.width * 0.5f, kb.top + kb.height * 0.5f);
		textItem.setPosition(cx, cy - 2.0f);
		window.draw(textItem);

		// Draw Balance Factor Badge (Act 3 / AVL ONLY — untouched!)
		if (avlVisualMode && count <= 80)
		{
			string bfSign = (bf > 0) ? ("+" + to_string(bf)) : to_string(bf);
			string sym = "OK";
			sf::Color badgeFillL(16, 76, 52, 236);
			sf::Color badgeFillR(28, 126, 78, 240);
			sf::Color badgeOutline(90, 235, 145, 242);

			if (isViolation)
			{
				sym = "!";
				badgeFillL = sf::Color(108, 20, 34, 242);
				badgeFillR = sf::Color(172, 34, 52, 246);
				badgeOutline = sf::Color(255, 110, 118, 250);
			}
			else if (levelMode != LEVEL_MODE_BADGES && (bf == 1 || bf == -1))
			{
				sym = "~";
				badgeFillL = sf::Color(86, 62, 14, 238);
				badgeFillR = sf::Color(146, 106, 22, 242);
				badgeOutline = sf::Color(255, 215, 80, 245);
			}

			if (isTaggedUnbalanced)
			{
				sym = "TAG";
				badgeFillL = sf::Color(22, 92, 62, 242);
				badgeFillR = sf::Color(42, 152, 94, 246);
				badgeOutline = sf::Color(110, 248, 165, 250);
			}

			string badgeStr = "BF:" + bfSign + " " + sym;
			unsigned int bfCharSz = GameFonts::scaleFont(10u);
			sf::Vector2f bbSz = GameFonts::measureGartuxText(badgeStr, bfCharSz, sf::Text::Bold, keyFontRef);

			float bw = bbSz.x + 24.0f;
			float bh = 22.0f;
			float br = bh * 0.5f;
			float bx = cx - bw * 0.5f;
			float by = cy - r - bh - 7.0f;

			// 1. Soft drop shadow beneath curved badge
			UIProcedural::buildRoundedRectangle(badgeShadowVA,
				bx + 1.0f, by + 2.5f, bw, bh, br,
				sf::Color(4, 6, 16, 135), sf::Color(4, 6, 16, 135), 8);
			window.draw(badgeShadowVA);

			// 2. Subtle outer glow around curved pill
			UIProcedural::buildRoundedRectangleOutline(badgeGlowVA,
				bx - 2.5f, by - 2.5f, bw + 5.0f, bh + 5.0f, br + 2.5f, 3.0f,
				sf::Color(badgeOutline.r, badgeOutline.g, badgeOutline.b, 58),
				sf::Color(badgeOutline.r, badgeOutline.g, badgeOutline.b, 58), 8);
			window.draw(badgeGlowVA);

			// 3. Curved gradient pill body
			UIProcedural::buildRoundedRectangle(badgeBodyVA,
				bx, by, bw, bh, br, badgeFillL, badgeFillR, 8);
			window.draw(badgeBodyVA);

			// 4. Crisp curved border outline
			UIProcedural::buildRoundedRectangleOutline(badgeOutlineVA,
				bx, by, bw, bh, br, 1.5f, badgeOutline,
				sf::Color(
					static_cast<sf::Uint8>((badgeOutline.r + 255) / 2),
					static_cast<sf::Uint8>((badgeOutline.g + 255) / 2),
					static_cast<sf::Uint8>((badgeOutline.b + 255) / 2),
					badgeOutline.a), 8);
			window.draw(badgeOutlineVA);

			// 5. Aesthetic badge design: top glass highlight, left/right diamond pips & bottom pointer notch
			badgeDecorVA.clear();
			badgeDecorVA.setPrimitiveType(sf::Triangles);

			// Top subtle glass sheen strip inside the pill
			float sheenX0 = bx + br * 0.85f;
			float sheenX1 = bx + bw - br * 0.85f;
			float sheenY0 = by + 2.0f;
			float sheenY1 = by + 3.4f;
			sf::Color sheenFade(255, 255, 255, 10);
			sf::Color sheenMid(255, 255, 255, 78);
			float sheenMidX = (sheenX0 + sheenX1) * 0.5f;
			// Left half of sheen
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(sheenX0,   sheenY0), sheenFade));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(sheenMidX, sheenY0), sheenMid));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(sheenMidX, sheenY1), sheenMid));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(sheenX0,   sheenY0), sheenFade));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(sheenMidX, sheenY1), sheenMid));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(sheenX0,   sheenY1), sheenFade));
			// Right half of sheen
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(sheenMidX, sheenY0), sheenMid));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(sheenX1,   sheenY0), sheenFade));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(sheenX1,   sheenY1), sheenFade));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(sheenMidX, sheenY0), sheenMid));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(sheenX1,   sheenY1), sheenFade));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(sheenMidX, sheenY1), sheenMid));

			// Left & right tiny diamond accents tucked inside the curved ends
			sf::Color pipCol(
				static_cast<sf::Uint8>((badgeOutline.r + 255) / 2),
				static_cast<sf::Uint8>((badgeOutline.g + 255) / 2),
				static_cast<sf::Uint8>((badgeOutline.b + 255) / 2),
				225);
			float pipXs[2] = { bx + 6.5f, bx + bw - 6.5f };
			float pipY = by + bh * 0.5f;
			for (int p = 0; p < 2; ++p)
			{
				float px = pipXs[p];
				const float pr = 2.4f;
				badgeDecorVA.append(sf::Vertex(sf::Vector2f(px,      pipY - pr), pipCol));
				badgeDecorVA.append(sf::Vertex(sf::Vector2f(px + pr, pipY),      pipCol));
				badgeDecorVA.append(sf::Vertex(sf::Vector2f(px,      pipY + pr), pipCol));
				badgeDecorVA.append(sf::Vertex(sf::Vector2f(px,      pipY - pr), pipCol));
				badgeDecorVA.append(sf::Vertex(sf::Vector2f(px,      pipY + pr), pipCol));
				badgeDecorVA.append(sf::Vertex(sf::Vector2f(px - pr, pipY),      pipCol));
			}

			// Small centred pointer jewel notch on bottom edge pointing toward the node
			float tipY = by + bh + 4.0f;
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(cx - 4.2f, by + bh - 0.5f), badgeOutline));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(cx + 4.2f, by + bh - 0.5f), badgeOutline));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(cx,        tipY),           badgeOutline));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(cx - 2.6f, by + bh - 0.8f), badgeFillR));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(cx + 2.6f, by + bh - 0.8f), badgeFillR));
			badgeDecorVA.append(sf::Vertex(sf::Vector2f(cx,        tipY - 1.4f),    badgeFillR));

			window.draw(badgeDecorVA);

			// 6. Crisp centred BF text (GartuxGrid letters + clean fallback digits/symbols)
			GameFonts::drawGartuxText(window, badgeStr,
				bx + bw * 0.5f, by + bh * 0.5f, bfCharSz,
				sf::Color::White, sf::Text::Bold, keyFontRef, true, true);

			// Subtree size & height label below node
			string subLabel = "h:" + to_string(node->height) + " sz:" + to_string(node->size);
			GameFonts::drawGartuxText(window, subLabel,
				cx, cy + r + 5.0f, GameFonts::scaleFont(10u),
				sf::Color(190, 210, 245, 215), sf::Text::Regular, keyFontRef, true, false);
		}
		else if (!avlVisualMode && count <= 80)
		{
			// Act 1 / Act 2 / Sandbox BT/BST contextual pill badge (SKIP / order # / height / TARGET / colorblind)
			string tagStr = "";
			sf::Color tagFill(22, 92, 62, 235);
			sf::Color tagOut(110, 248, 165, 245);
			if (isAct12Skipped)
			{
				tagStr = "SKIP";
				tagFill = sf::Color(55, 60, 76, 225);
				tagOut = sf::Color(145, 152, 172, 210);
			}
			else if (isAct12Tagged && levelMgr != nullptr)
			{
				if (levelMode == LEVEL_MODE_HEIGHT_DIAMETER)
					tagStr = "H:" + to_string(node->height);
				else if (levelMode == LEVEL_MODE_TRAVERSAL)
					tagStr = "#" + to_string(levelMgr->getAct12NodeOrderTag(node->id));
				else if (levelMode == LEVEL_MODE_LCA_PATH)
					tagStr = "PATH #" + to_string(levelMgr->getAct12NodeOrderTag(node->id));
				else
					tagStr = "IN";
			}
			else if (isHlResult)
			{
				tagStr = "IN";
			}
			else if (isAct12Target)
			{
				tagStr = "TARGET";
				tagFill = sf::Color(102, 74, 18, 240);
				tagOut = sf::Color(255, 215, 75, 250);
			}
			else if (colorblind)
			{
				tagStr = "H:" + to_string(node->height);
				tagFill = sf::Color(28, 48, 72, 220);
				tagOut = sf::Color(125, 205, 245, 220);
			}

			if (!tagStr.empty())
			{
				unsigned int tCharSz = GameFonts::scaleFont(10u);
				sf::Vector2f ts = GameFonts::measureGartuxText(tagStr, tCharSz, sf::Text::Bold, keyFontRef);
				float bw = ts.x + 18.0f;
				float bh = 20.0f;
				float bx = cx - bw * 0.5f;
				float by = cy - r - bh - 6.0f;
				UIProcedural::buildRoundedRectangle(badgeBodyVA, bx, by, bw, bh, bh * 0.5f, tagFill, tagFill, 8);
				window.draw(badgeBodyVA);
				UIProcedural::buildRoundedRectangleOutline(badgeOutlineVA, bx, by, bw, bh, bh * 0.5f, 1.5f, tagOut, tagOut, 8);
				window.draw(badgeOutlineVA);
				GameFonts::drawGartuxText(window, tagStr, bx + bw * 0.5f, by + bh * 0.5f, tCharSz,
					sf::Color::White, sf::Text::Bold, keyFontRef, true, true);
			}
		}

		// Non-colour animation & accessibility status pill (COMPARE / ROTATE / ALERT / DUP / TARGET)
		if (count <= 80)
		{
			string evtTag = "";
			sf::Color evtFill(24, 58, 96, 238);
			sf::Color evtOut(110, 225, 255, 250);
			if (isDupNode)
			{
				evtTag = "DUP!";
				evtFill = sf::Color(115, 22, 36, 242);
				evtOut = sf::Color(255, 110, 120, 255);
			}
			else if (isAlertNode)
			{
				evtTag = "ALERT!";
				evtFill = sf::Color(115, 22, 36, 242);
				evtOut = sf::Color(255, 110, 120, 255);
			}
			else if (isRotatePivot)
			{
				int rt = animator.getActiveRotateType();
				string rLbl = (rt == LL) ? "LL" : ((rt == RR) ? "RR" : ((rt == LR) ? "LR" : ((rt == RL) ? "RL" : "ROT")));
				evtTag = "ROT " + rLbl;
				evtFill = sf::Color(96, 68, 16, 242);
				evtOut = sf::Color(255, 215, 80, 255);
			}
			else if (animator.getActiveCompareNodeId() == node->id)
			{
				int cr = animator.getActiveCompareResult();
				evtTag = string("CMP ") + ((cr < 0) ? "<" : ((cr > 0) ? ">" : "="));
			}
			else if (animator.getActiveVisitNodeId() == node->id)
			{
				evtTag = "VISIT";
			}
			else if (isBossTarget)
			{
				evtTag = "TARGET";
				evtFill = sf::Color(102, 74, 18, 240);
				evtOut = sf::Color(255, 215, 75, 250);
			}
			else if (isSelected && colorblind)
			{
				evtTag = "SEL";
				evtFill = sf::Color(86, 34, 96, 238);
				evtOut = sf::Color(250, 165, 230, 250);
			}

			if (!evtTag.empty())
			{
				unsigned int eCharSz = GameFonts::scaleFont(9u);
				sf::Vector2f es = GameFonts::measureGartuxText(evtTag, eCharSz, sf::Text::Bold, keyFontRef);
				float ew = es.x + 14.0f;
				float eh = 17.0f;
				float ex = cx + r * 0.55f;
				float ey = cy - r * 0.35f;
				UIProcedural::buildRoundedRectangle(badgeBodyVA, ex, ey, ew, eh, eh * 0.5f, evtFill, evtFill, 6);
				window.draw(badgeBodyVA);
				UIProcedural::buildRoundedRectangleOutline(badgeOutlineVA, ex, ey, ew, eh, eh * 0.5f, 1.3f, evtOut, evtOut, 6);
				window.draw(badgeOutlineVA);
				GameFonts::drawGartuxText(window, evtTag, ex + ew * 0.5f, ey + eh * 0.5f, eCharSz,
					sf::Color::White, sf::Text::Bold, keyFontRef, true, true);
			}
		}
	}
}

void Renderer::drawHoverTooltip(sf::RenderWindow& window,
	const sf::Font& font,
	const NodeVisualLayout* hoveredNode,
	sf::Vector2f screenMousePos,
	sf::Vector2f windowSize,
	bool showAvlBadges)
{
	if (hoveredNode == nullptr)
	{
		return;
	}
	(void)showAvlBadges;

	float w = 295.0f;
	float h = 148.0f;
	float x = screenMousePos.x + 20.0f;
	float y = screenMousePos.y - 14.0f;
	if (x + w > windowSize.x - 10.0f) x = screenMousePos.x - w - 16.0f;
	if (x < 10.0f) x = 10.0f;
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

	int bf = hoveredNode->balanceFactor;
	string bfStatus = (bf == 0) ? " [Balanced]"
		: ((bf == 1 || bf == -1) ? " [Warning]" : " [VIOLATION!]");
	sf::Color bodyCol(215, 225, 248);
	unsigned int bodySz = GameFonts::scaleFont(13u);

	GameFonts::drawGartuxText(window,
		"Height: " + to_string(hoveredNode->height) + "   Depth: " + to_string(hoveredNode->depth),
		x + 14.0f, y + 44.0f, bodySz, bodyCol, sf::Text::Regular, font);

	GameFonts::drawGartuxText(window,
		"Balance Factor: " + to_string(bf) + bfStatus,
		x + 14.0f, y + 74.0f, bodySz, bodyCol, sf::Text::Regular, font);

	GameFonts::drawGartuxText(window,
		"Subtree Size: " + to_string(hoveredNode->size),
		x + 14.0f, y + 104.0f, bodySz, bodyCol, sf::Text::Regular, font);
}

static const unsigned int PANEL_BUTTON_FONT_SIZE = 18u;

void Renderer::computePanelButtons(const LevelManager& levelMgr,
	const sf::Font& font,
	int selectedNodeId,
	float panelX,
	float panelY,
	float panelW,
	float panelH,
	PanelButtonRect outButtons[MAX_PANEL_BUTTONS],
	int& outCount) const
{
	outCount = 0;
	const LevelDefinition* def = levelMgr.getCurrentLevelDef();
	int mode = (def != nullptr) ? def->mode : LEVEL_MODE_BADGES;

	// Check whether selected node legally supports Rotate Left / Rotate Right
	const AVLTree* tree = levelMgr.getTree();
	AVLNode* selNode = (tree != nullptr && selectedNodeId != 0) ? tree->findNodeById(selectedNodeId) : nullptr;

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
		if (outCount >= MAX_PANEL_BUTTONS) return;
		PanelButtonRect r;
		r.actionId = actId;
		r.label = lbl;
		r.enabled = en;
		outButtons[outCount] = r;
		outCount++;
	};

	if (levelMgr.isHeapMode(mode))
	{
		const MaxHeap* heap = levelMgr.getHeap();
		bool hasHeap = (heap != nullptr);
		bool isMax = hasHeap && heap->isMaxHeap();
		int hSize = hasHeap ? heap->getHeapSize() : 0;
		bool canBuild = (mode == LEVEL_MODE_HEAP_BUILD || mode == LEVEL_MODE_HEAP_RACE || mode == LEVEL_MODE_HEAP_BOSS) && !isMax && hSize > 0;
		bool canHeapify = hSize > 0 && (!isMax || levelMgr.getHeapSelectedIndex() >= 0);
		bool canExtract = (mode == LEVEL_MODE_HEAP_EXTRACT || mode == LEVEL_MODE_HEAP_RACE || mode == LEVEL_MODE_HEAP_BOSS) && hSize > 0;
		bool canSort = (mode == LEVEL_MODE_HEAP_RACE || mode == LEVEL_MODE_HEAP_BOSS) && hSize > 0;

		appendEntry(PANEL_ACT_HEAP_BUILD,   "Build Max Heap", canBuild);
		appendEntry(PANEL_ACT_HEAPIFY,      "Heapify",        canHeapify);
		appendEntry(PANEL_ACT_HEAP_EXTRACT, "Extract Max",    canExtract);
		appendEntry(PANEL_ACT_HEAP_SORT,    (mode == LEVEL_MODE_HEAP_RACE) ? "Heap Sort Step" : "Heap Sort", canSort);
		appendEntry(PANEL_ACT_UNDO,         "Undo",           levelMgr.canUndo());
		appendEntry(PANEL_ACT_REPLAY,       "Replay",         hasHeap && heap->getEventLog().getCount() > 0);
		appendEntry(PANEL_ACT_RESET,        "Reset Level",    true);
		appendEntry(PANEL_ACT_BACK_TO_MAP,  "Back to Map",    true);
	}
	else if (levelMgr.isAct1Mode(mode))
	{
		if (mode == LEVEL_MODE_TRAVERSAL)
		{
			appendEntry(PANEL_ACT_ACT1_AUTO,    "Auto-Step",     true);
			appendEntry(PANEL_ACT_ACT1_PREVIEW, "Preview Route", true);
		}
		else if (mode == LEVEL_MODE_RECONSTRUCT)
		{
			appendEntry(PANEL_ACT_BUILD_PRE_IN,  "Build Pre+In",  true);
			appendEntry(PANEL_ACT_BUILD_POST_IN, "Build Post+In", true);
		}
		else if (mode == LEVEL_MODE_HEIGHT_DIAMETER)
		{
			appendEntry(PANEL_ACT_ACT1_AUTO,   "Auto-Step",       !levelMgr.isAct1HeightsDone());
			appendEntry(PANEL_ACT_REPORT_DIAM, "Report Diameter", true);
		}
		else if (mode == LEVEL_MODE_LCA_PATH)
		{
			appendEntry(PANEL_ACT_ACT1_AUTO, "Auto-Step", true);
		}
		else if (mode == LEVEL_MODE_MIRROR)
		{
			appendEntry(PANEL_ACT_AUTO_MIRROR, "Auto Mirror", true);
		}
		appendEntry(PANEL_ACT_UNDO,        "Undo",        levelMgr.canUndo());
		appendEntry(PANEL_ACT_REPLAY,      "Replay",      levelMgr.getActiveTreeLog().getCount() > 0);
		appendEntry(PANEL_ACT_RESET,       "Reset Level", true);
		appendEntry(PANEL_ACT_BACK_TO_MAP, "Back to Map", true);
	}
	else if (levelMgr.isAct2Mode(mode))
	{
		if (mode == LEVEL_MODE_BST_SEARCH || mode == LEVEL_MODE_BST_BOSS)
		{
			appendEntry(PANEL_ACT_ACT2_AUTO, "Auto-Step", true);
		}
		else if (mode == LEVEL_MODE_BST_INSERT)
		{
			appendEntry(PANEL_ACT_ACT2_AUTO,  "Auto-Step",        true);
			appendEntry(PANEL_ACT_REJECT_DUP, "Reject Duplicate", true);
		}
		else if (mode == LEVEL_MODE_BST_DELETE)
		{
			appendEntry(PANEL_ACT_DEL_LEAF, "Case: Leaf",       true);
			appendEntry(PANEL_ACT_DEL_ONE,  "Case: 1 Child",    true);
			appendEntry(PANEL_ACT_DEL_TWO,  "Case: 2 Children", true);
		}
		else if (mode == LEVEL_MODE_BST_RANGE)
		{
			appendEntry(PANEL_ACT_RUN_RANGE, "Run Range Query", true);
		}
		appendEntry(PANEL_ACT_UNDO,        "Undo",        levelMgr.canUndo());
		appendEntry(PANEL_ACT_REPLAY,      "Replay",      levelMgr.getActiveTreeLog().getCount() > 0);
		appendEntry(PANEL_ACT_RESET,       "Reset Level", true);
		appendEntry(PANEL_ACT_BACK_TO_MAP, "Back to Map", true);
	}
	else
	{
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
	}

	// Measure the widest label in this mode to define a uniform column width with generous padding
	float maxLabelW = 0.0f;
	for (int i = 0; i < outCount; i++)
	{
		float lw = GameFonts::measureGartuxText(outButtons[i].label, PANEL_BUTTON_FONT_SIZE, sf::Text::Bold, font).x;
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
	int stackedCount = outCount - 1; // all except Back to Map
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
		outButtons[i].x = x;
		outButtons[i].y = y;
		outButtons[i].w = colW;
		outButtons[i].h = btnH;
		y += btnH + gap;
	}

	// Bottom Back to Map button aligned to the same vertical column
	if (outCount > 0)
	{
		PanelButtonRect& backBtn = outButtons[outCount - 1];
		backBtn.x = x;
		backBtn.y = backY;
		backBtn.w = colW;
		backBtn.h = backBtnH;
	}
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
	float panelH,
	bool showHintInfo)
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
		string infoStr = "Tagged: " + to_string(levelMgr.getUnbalancedFoundCount()) + " / " +
			to_string(levelMgr.getUnbalancedTotal()) +
			"\n" + selLine +
			"\nClick all RED [!] rooms.\nGreen [OK]: -1, 0, +1.";
		GameFonts::drawGartuxText(window, infoStr, panelX + 14.0f, panelY + 40.0f,
			GameFonts::scaleFont(13u), sf::Color(210, 222, 248), sf::Text::Regular, font);
	}
	else if (mode == LEVEL_MODE_SINGLE_ROT)
	{
		string infoStr = "Stage: " + to_string(levelMgr.getCurrentStage() + 1) + " / " +
			to_string(levelMgr.getTotalStages()) +
			"\n" + selLine +
			"\n1) Click unbalanced pivot\n2) Click Rotate Left/Right";
		GameFonts::drawGartuxText(window, infoStr, panelX + 14.0f, panelY + 40.0f,
			GameFonts::scaleFont(13u), sf::Color(210, 222, 248), sf::Text::Regular, font);
	}
	else if (mode == LEVEL_MODE_DOUBLE_ROT)
	{
		int dStep = levelMgr.getDoubleRotStep();
		string stepDesc = (dStep == 0) ? "Step 1/3: Identify LR/RL"
			: ((dStep == 1) ? "Step 2/3: Rotate Child" : "Step 3/3: Rotate Pivot");
		string infoStr = "Stage: " + to_string(levelMgr.getCurrentStage() + 1) + " / " +
			to_string(levelMgr.getTotalStages()) +
			"\n" + stepDesc + "\n" + selLine;
		GameFonts::drawGartuxText(window, infoStr, panelX + 14.0f, panelY + 40.0f,
			GameFonts::scaleFont(13u), sf::Color(210, 222, 248), sf::Text::Regular, font);
	}
	else if (mode == LEVEL_MODE_PREDICT)
	{
		GameFonts::drawGartuxText(window, "Next key: " + to_string(levelMgr.getNextPredictionKey()),
			panelX + 14.0f, panelY + 42.0f, GameFonts::scaleFont(18u),
			sf::Color(255, 215, 70), sf::Text::Bold, font);

		int totalKeys = (def != nullptr) ? def->stageKeyCounts[0] : 8;
		string infoStr = "Inserted: " + to_string(levelMgr.getCurrentSubIndex()) + " / " + to_string(totalKeys) +
			"\n" + selLine;
		GameFonts::drawGartuxText(window, infoStr, panelX + 14.0f, panelY + 76.0f,
			GameFonts::scaleFont(13u), sf::Color(200, 215, 245), sf::Text::Regular, font);
	}
	else if (mode == LEVEL_MODE_BOSS_OS)
	{
		string infoStr = "Target k: #" + to_string(levelMgr.getCurrentKMostValuable()) + " most valuable" +
			"\nSmallest idx: " + to_string(levelMgr.getCurrentTargetSmallestIndex()) +
			" of " + to_string(levelMgr.getBossTotalSize());
		if (showHintInfo)
		{
			int nextKey = levelMgr.getBossNextExpectedNodeKey();
			infoStr += "\nHint next key: " + (nextKey != 0 ? to_string(nextKey) : "DONE");
		}
		infoStr += "\n" + selLine;
		GameFonts::drawGartuxText(window, infoStr, panelX + 14.0f, panelY + 40.0f,
			GameFonts::scaleFont(13u), sf::Color(210, 222, 248), sf::Text::Regular, font);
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

		string opStr = levelMgr.isEndlessNextDelete() ? "DELETE " : "INSERT ";
		GameFonts::drawGartuxText(window, "Next: " + opStr + to_string(levelMgr.getEndlessNextKey()),
			panelX + 14.0f, barY + 24.0f, GameFonts::scaleFont(15u),
			sf::Color(255, 220, 85), sf::Text::Bold, font);

		string infoStr = "Ops: " + to_string(levelMgr.getEndlessOpsCompleted()) +
			"  |  Time: " + to_string(static_cast<int>(levelMgr.getEndlessElapsedSeconds())) + "s" +
			"\nAlarm: " + to_string(levelMgr.getScoreSystem().getAlarmSteps()) + " / " +
			to_string(levelMgr.getScoreSystem().getAlarmCapacity());
		GameFonts::drawGartuxText(window, infoStr, panelX + 14.0f, barY + 52.0f,
			GameFonts::scaleFont(12u), sf::Color(200, 215, 245), sf::Text::Regular, font);
	}
	else if (levelMgr.isHeapMode(mode))
	{
		const MaxHeap* heap = levelMgr.getHeap();
		int hSize = heap ? heap->getHeapSize() : 0;
		int sCount = heap ? heap->getSortedCount() : 0;
		int swaps = heap ? heap->getSwapCount() : 0;
		int comps = heap ? heap->getComparisonCount() : 0;
		bool valid = heap && heap->isMaxHeap();
		int selIdx = levelMgr.getHeapSelectedIndex();

		string line1 = (mode == LEVEL_MODE_HEAP_BUILD || mode == LEVEL_MODE_HEAP_REPAIR)
			? ("Stage: " + to_string(levelMgr.getCurrentStage() + 1) + " / " + to_string(levelMgr.getTotalStages()))
			: ("Extracted: " + to_string(levelMgr.getHeapExtractedCount()) + " / " + to_string(levelMgr.getHeapTargetExtractions()));
		string line2 = "Heap: " + to_string(hSize) + "  |  Sorted: " + to_string(sCount);
		string line3 = string("MaxHeap: ") + (valid ? "VALID [OK]" : "VIOLATION [!]");
		string line4 = (selIdx >= 0 && heap != nullptr && selIdx < heap->getTotalSize())
			? ("Selected: [" + to_string(selIdx) + "] val=" + to_string(heap->getValueAt(selIdx)))
			: ("Swaps: " + to_string(swaps) + " | Cmp: " + to_string(comps));

		GameFonts::drawGartuxText(window, line1 + "\n" + line2 + "\n" + line3 + "\n" + line4,
			panelX + 14.0f, panelY + 38.0f, GameFonts::scaleFont(12u),
			valid ? sf::Color(150, 240, 195) : sf::Color(255, 200, 150), sf::Text::Regular, font);
	}
	else if (levelMgr.isAct1Mode(mode) || levelMgr.isAct2Mode(mode))
	{
		string summary = levelMgr.getAct12PanelSummary();
		GameFonts::drawGartuxText(window, summary,
			panelX + 14.0f, panelY + 38.0f, GameFonts::scaleFont(12u),
			sf::Color(210, 222, 248), sf::Text::Regular, font);
	}

	// Draw shared vertical operation buttons — glassmorphic pill-rounded with GartuxGrid font
	PanelButtonRect buttons[MAX_PANEL_BUTTONS];
	int buttonCount = 0;
	computePanelButtons(levelMgr, font, selectedNodeId, panelX, panelY, panelW, panelH, buttons, buttonCount);

	for (int i = 0; i < buttonCount; i++)
	{
		const PanelButtonRect& b = buttons[i];
		bool hov = (b.enabled && hoveredActionId == b.actionId);
		float r = b.h * 0.5f;

		sf::Color fillL, fillR, outL, outR;
		if (!b.enabled)
		{
			fillL = sf::Color(44, 48, 72, 128);
			fillR = sf::Color(34, 38, 60, 142);
			outL  = sf::Color(120, 130, 165, 95);
			outR  = sf::Color(100, 110, 145, 95);
		}
		else
		{
			if (b.actionId == PANEL_ACT_BACK_TO_MAP)
			{
				fillL = hov ? sf::Color(72, 90, 156, 205) : sf::Color(46, 58, 108, 162);
				fillR = hov ? sf::Color(54, 70, 132, 215) : sf::Color(34, 44, 86, 178);
				outL  = hov ? sf::Color(255, 232, 250, 245) : sf::Color(165, 185, 240, 195);
				outR  = hov ? sf::Color(250, 156, 223, 240) : sf::Color(140, 165, 225, 175);
			}
			else
			{
				fillL = hov ? sf::Color(178, 86, 204, 212) : sf::Color(135, 62, 158, 162);
				fillR = hov ? sf::Color(235, 122, 222, 222) : sf::Color(198, 92, 190, 176);
				outL  = hov ? sf::Color(245, 200, 90, 250) : sf::Color(250, 168, 228, 205);
				outR  = hov ? sf::Color(255, 238, 250, 250) : sf::Color(225, 135, 218, 190);
			}
		}

		// Soft outer glow on hover
		if (hov)
		{
			sf::Color glowCol = (b.actionId == PANEL_ACT_BACK_TO_MAP)
				? sf::Color(170, 195, 255, 72)
				: sf::Color(250, 156, 223, 82);
			UIProcedural::buildRoundedRectangleOutline(opBtnGlowVA,
				b.x - 4.0f, b.y - 4.0f, b.w + 8.0f, b.h + 8.0f, r + 4.0f, 5.0f,
				glowCol, glowCol, 12);
			window.draw(opBtnGlowVA);
		}

		// Frosted glass body
		UIProcedural::buildRoundedRectangle(opBtnBodyVA, b.x, b.y, b.w, b.h, r, fillL, fillR, 12);
		window.draw(opBtnBodyVA);

		// Upper frosted glass specular sheen
		float sheenH = b.h * 0.44f;
		sf::Uint8 sheenA = b.enabled ? (hov ? 52u : 36u) : 16u;
		UIProcedural::buildRoundedRectangle(opBtnSheenVA,
			b.x + 2.0f, b.y + 1.5f, b.w - 4.0f, sheenH, sheenH * 0.5f,
			sf::Color(255, 248, 255, sheenA), sf::Color(255, 248, 255, static_cast<sf::Uint8>(sheenA / 3u)), 10);
		window.draw(opBtnSheenVA);

		// Crisp glowing rounded border
		UIProcedural::buildRoundedRectangleOutline(opBtnOutlineVA,
			b.x, b.y, b.w, b.h, r, hov ? 2.2f : 1.5f, outL, outR, 12);
		window.draw(opBtnOutlineVA);

		sf::Color lblCol = b.enabled ? sf::Color::White : sf::Color(152, 160, 185, 175);
		GameFonts::drawGartuxText(window, b.label,
			b.x + b.w * 0.5f, b.y + b.h * 0.5f, PANEL_BUTTON_FONT_SIZE,
			lblCol, sf::Text::Bold, infoFont, true, true);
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
	if (!niBgInitialized)
	{
		VaultBackdrop::buildBlueprintGridTexture(niBlueprintTex);
		VaultBackdrop::buildVignetteTexture(niVignetteTex);
		niBlueprintSprite.setTexture(niBlueprintTex);
		niVignetteSprite.setTexture(niVignetteTex);
		niDiamond.setPointCount(4);
		niBgInitialized = true;
	}

	float cardW = (winW - 80.0f < 780.0f) ? (winW - 80.0f) : 780.0f;
	float cardH = 380.0f;
	float cardX = (winW - cardW) * 0.5f;
	float cardY = (winH - cardH) * 0.5f;

	outBtnW = 280.0f;
	outBtnH = 54.0f;
	outBtnX = (winW - outBtnW) * 0.5f;
	outBtnY = cardY + cardH - 94.0f;

	bool sizeChanged = (std::fabs(winW - niCachedW) > 1.0f || std::fabs(winH - niCachedH) > 1.0f);
	bool contentChanged = (!niGeometryBuilt || sizeChanged || actId != niCachedActId || label != niCachedLabel);
	bool hoverChanged = (backHovered != niCachedHover);

	if (contentChanged)
	{
		VaultBackdrop::buildVerticalGradient(niBgGradVA, 0.0f, 0.0f, winW, winH);

		sf::Vector2u vigSz = niVignetteTex.getSize();
		if (vigSz.x > 0u && vigSz.y > 0u)
		{
			niVignetteSprite.setScale(winW / static_cast<float>(vigSz.x), winH / static_cast<float>(vigSz.y));
			niVignetteSprite.setPosition(0.0f, 0.0f);
		}

		UIProcedural::buildRoundedRectangle(niCardShadowVA,
			cardX + 4.0f, cardY + 10.0f, cardW, cardH, 26.0f,
			sf::Color(3, 5, 12, 160), sf::Color(3, 5, 12, 160), 12);
		UIProcedural::buildRoundedRectangle(niCardBodyVA,
			cardX, cardY, cardW, cardH, 26.0f,
			sf::Color(30, 35, 62, 225), sf::Color(22, 26, 48, 236), 12);
		UIProcedural::buildRoundedRectangleOutline(niCardGlowVA,
			cardX - 5.0f, cardY - 5.0f, cardW + 10.0f, cardH + 10.0f, 31.0f, 6.0f,
			sf::Color(250, 156, 223, 45),
			sf::Color(140, 66, 157, 36), 12);
		UIProcedural::buildRoundedRectangleOutline(niCardOutlineVA,
			cardX, cardY, cardW, cardH, 26.0f, 2.0f,
			sf::Color(245, 200, 90, 200),
			sf::Color(250, 156, 223, 200), 12);

		niCardTopHighlight.setSize(sf::Vector2f(cardW - 52.0f, 1.0f));
		niCardTopHighlight.setPosition(cardX + 26.0f, cardY + 2.0f);
		niCardTopHighlight.setFillColor(sf::Color(250, 156, 223, 70));

		float divY = cardY + 116.0f;
		float divHalfW = 190.0f;
		niDividerL.setSize(sf::Vector2f(divHalfW - 16.0f, 1.5f));
		niDividerL.setPosition(winW * 0.5f - divHalfW, divY);
		niDividerL.setFillColor(sf::Color(250, 156, 223, 155));

		niDividerR.setSize(sf::Vector2f(divHalfW - 16.0f, 1.5f));
		niDividerR.setPosition(winW * 0.5f + 16.0f, divY);
		niDividerR.setFillColor(sf::Color(250, 156, 223, 155));

		niDiamond.setPoint(0, sf::Vector2f(0.0f, -6.0f));
		niDiamond.setPoint(1, sf::Vector2f(6.0f,  0.0f));
		niDiamond.setPoint(2, sf::Vector2f(0.0f,  6.0f));
		niDiamond.setPoint(3, sf::Vector2f(-6.0f, 0.0f));
		niDiamond.setPosition(winW * 0.5f, divY + 0.75f);
		niDiamond.setFillColor(sf::Color(245, 200, 90));
		niDiamond.setOutlineThickness(1.0f);
		niDiamond.setOutlineColor(sf::Color(250, 156, 223, 220));

		const sf::Font* bodyFont = GameFonts::manlineSlabsFont();
		const sf::Font& body = (bodyFont != nullptr) ? *bodyFont : font;
		const sf::Font* gartuxFont = GameFonts::gartuxGridFont();
		const sf::Font& btnFont = (gartuxFont != nullptr) ? *gartuxFont : body;

		niHeaderText.setFont(font);
		niHeaderText.setCharacterSize(GameFonts::scaleFont(25u));
		niHeaderText.setStyle(sf::Text::Bold);
		niHeaderText.setFillColor(sf::Color(250, 156, 223));
		niHeaderText.setOutlineThickness(1.4f);
		niHeaderText.setOutlineColor(sf::Color(85, 28, 92, 220));
		string headerStr = label;
		if (label.rfind("Act ", 0) != 0 && label.rfind("ACT ", 0) != 0)
		{
			headerStr = "ACT " + to_string(actId) + " - " + label;
		}
		niHeaderText.setString(headerStr);
		sf::FloatRect hb = niHeaderText.getLocalBounds();
		niHeaderText.setOrigin(hb.left + hb.width * 0.5f, hb.top);
		niHeaderText.setPosition(winW * 0.5f, cardY + 52.0f);

		niMsgText.setFont(body);
		niMsgText.setCharacterSize(GameFonts::scaleFont(22u));
		niMsgText.setStyle(sf::Text::Bold);
		niMsgText.setFillColor(sf::Color(245, 200, 90));
		niMsgText.setString("Not yet implemented");
		sf::FloatRect mb = niMsgText.getLocalBounds();
		niMsgText.setOrigin(mb.left + mb.width * 0.5f, mb.top);
		niMsgText.setPosition(winW * 0.5f, cardY + 148.0f);

		niSubText.setFont(body);
		niSubText.setCharacterSize(GameFonts::scaleFont(14u));
		niSubText.setStyle(sf::Text::Regular);
		niSubText.setFillColor(sf::Color(200, 210, 238, 225));
		niSubText.setString("This vault wing is sealed for now. Select any unlocked level across all four Acts on the Campaign Map.");
		sf::FloatRect sb = niSubText.getLocalBounds();
		niSubText.setOrigin(sb.left + sb.width * 0.5f, sb.top);
		niSubText.setPosition(winW * 0.5f, cardY + 206.0f);

		niBtnText.setFont(btnFont);
		niBtnText.setCharacterSize(GameFonts::scaleFont(16u));
		niBtnText.setStyle(sf::Text::Bold);
		niBtnText.setFillColor(sf::Color::White);
		niBtnText.setString("Back to Map");
		sf::FloatRect bb = niBtnText.getLocalBounds();
		niBtnText.setOrigin(bb.left + bb.width * 0.5f, bb.top + bb.height * 0.5f);
		niBtnText.setPosition(outBtnX + outBtnW * 0.5f, outBtnY + outBtnH * 0.5f);

		niCachedW = winW;
		niCachedH = winH;
		niCachedActId = actId;
		niCachedLabel = label;
	}

	if (contentChanged || hoverChanged)
	{
		float r = outBtnH * 0.5f;
		sf::Color fillL = backHovered ? sf::Color(170, 85, 192, 245) : sf::Color(140, 66, 157, 225);
		sf::Color fillR = backHovered ? sf::Color(235, 125, 222, 245) : sf::Color(211, 100, 197, 225);
		sf::Color outCol = backHovered ? sf::Color(245, 200, 90, 255) : sf::Color(250, 156, 223, 210);
		UIProcedural::buildRoundedRectangle(niBtnBodyVA, outBtnX, outBtnY, outBtnW, outBtnH, r, fillL, fillR, 12);
		UIProcedural::buildRoundedRectangleOutline(niBtnOutlineVA, outBtnX, outBtnY, outBtnW, outBtnH, r,
			backHovered ? 2.4f : 1.8f, outCol, outCol, 12);
		if (backHovered)
		{
			UIProcedural::buildRoundedRectangleOutline(niBtnGlowVA,
				outBtnX - 5.0f, outBtnY - 5.0f, outBtnW + 10.0f, outBtnH + 10.0f, r + 5.0f, 6.0f,
				sf::Color(250, 156, 223, 85), sf::Color(245, 200, 90, 85), 12);
		}
		else
		{
			niBtnGlowVA.clear();
		}
		niCachedHover = backHovered;
		niGeometryBuilt = true;
	}

	// Slow parallax drift on the faint 48px blueprint grid
	float t = pulseClock.getElapsedTime().asSeconds();
	float driftX = std::sin(t * 0.20f) * 8.0f;
	float driftY = std::cos(t * 0.16f) * 6.0f;
	int rectX = static_cast<int>(driftX);
	int rectY = static_cast<int>(driftY);
	niBlueprintSprite.setTextureRect(sf::IntRect(rectX, rectY, static_cast<int>(winW) + 32, static_cast<int>(winH) + 32));
	niBlueprintSprite.setPosition(-16.0f - (driftX - static_cast<float>(rectX)),
		-16.0f - (driftY - static_cast<float>(rectY)));

	window.draw(niBgGradVA);
	window.draw(niBlueprintSprite);
	window.draw(niVignetteSprite);

	window.draw(niCardShadowVA);
	window.draw(niCardGlowVA);
	window.draw(niCardBodyVA);
	window.draw(niCardOutlineVA);
	window.draw(niCardTopHighlight);

	window.draw(niDividerL);
	window.draw(niDividerR);
	window.draw(niDiamond);

	window.draw(niHeaderText);
	window.draw(niMsgText);
	GameFonts::drawGartuxText(window, niSubText.getString().toAnsiString(),
		niSubText.getPosition().x, niSubText.getPosition().y,
		niSubText.getCharacterSize(), niSubText.getFillColor(),
		niSubText.getStyle(), font, true, false);

	if (niBtnGlowVA.getVertexCount() > 0) window.draw(niBtnGlowVA);
	window.draw(niBtnBodyVA);
	window.draw(niBtnOutlineVA);
	window.draw(niBtnText);
}

// ---------------------------------------------------------------------------
// Act 4: Synchronised Heap Tree View + Array View Renderer
// ---------------------------------------------------------------------------
void Renderer::drawHeap(sf::RenderWindow& window,
	const sf::Font& font,
	const HeapLayoutEngine& layout,
	const HeapAnimationController& animator,
	int selectedIndex,
	int hoveredIndex,
	int recommendedIndex)
{
	initTreeNodeStyle();
	treeDiscSprite.setColor(sf::Color::White);

	const sf::Font* subFontPtr = GameFonts::manlineSlabsFont();
	const sf::Font& subFont = (subFontPtr != nullptr) ? *subFontPtr : font;

	int treeCount = layout.getTreeNodeCount();
	int arrayCount = layout.getArrayCellCount();
	int activeHeapSize = layout.getActiveHeapSize();

	float bMinX = 0.0f, bMaxX = 1280.0f, bMinY = 0.0f, bMaxY = 680.0f;
	layout.getBounds(bMinX, bMaxX, bMinY, bMaxY);
	float boundsMidX = (bMinX + bMaxX) * 0.5f;
	float boundsMidY = (bMinY + bMaxY) * 0.5f;

	if (arrayCount <= 0)
	{
		GameFonts::drawGartuxText(window, "Empty Heap -- Insert values or click Random to begin.",
			boundsMidX, boundsMidY, GameFonts::scaleFont(16u), sf::Color(180, 195, 230),
			sf::Text::Regular, font, true, true);
		return;
	}

	float t = pulseClock.getElapsedTime().asSeconds();
	float pulse = 0.5f + 0.5f * std::sin(t * 4.2f);
	bool sortCelebrate = animator.isSortCompleteActive() || (treeCount == 0 && arrayCount > 0);

	int swapA = animator.getActiveSwapA();
	int swapB = animator.getActiveSwapB();
	float swapT = animator.getSwapTween01();
	bool animatingSwap = animator.isSwapAnimating() && swapA != swapB;
	bool hasSwapHighlight = (swapA >= 0 && swapB >= 0 && swapA != swapB);
	int cmpA = animator.getActiveCompareA();
	int cmpB = animator.getActiveCompareB();
	int heapifyIdx = animator.getActiveHeapifyIndex();
	int extractIdx = animator.getActiveExtractIndex();
	int markSortedIdx = animator.getActiveMarkSortedIndex();

	// ---- PASS 1: Heap Tree Edges ----
	for (int i = 1; i < treeCount; i++)
	{
		const HeapNodeVisualLayout* child = layout.getTreeNodeAt(i);
		if (child == nullptr || child->parentIdx < 0) continue;
		const HeapNodeVisualLayout* parent = layout.getTreeNodeAt(child->parentIdx);
		if (parent == nullptr) continue;

		bool edgeViolates = (parent->value < child->value);
		bool edgeSwapping = (hasSwapHighlight &&
			((swapA == parent->index && swapB == child->index) ||
			 (swapB == parent->index && swapA == child->index)));
		bool edgeComparing = ((cmpA == parent->index && cmpB == child->index) ||
			(cmpB == parent->index && cmpA == child->index));

		sf::Color edgeCol(145, 165, 220, 185);
		float thickness = 3.0f;
		if (edgeSwapping)
		{
			edgeCol = sf::Color(255, 215, 75, 245);
			thickness = 4.6f;
		}
		else if (edgeComparing)
		{
			edgeCol = sf::Color(90, 215, 255, 240);
			thickness = 4.0f;
		}
		else if (edgeViolates)
		{
			edgeCol = sf::Color(250, 75, 90, 235);
			thickness = 4.0f;
		}

		drawEdgeLine(window, parent->x, parent->y, child->x, child->y, thickness, edgeCol);
	}

	// ---- PASS 2: Heap Tree Nodes (2 Z-order sub-passes so flying swap nodes render on top) ----
	for (int zPass = 0; zPass < 2; zPass++)
	{
		for (int i = 0; i < treeCount; i++)
		{
			bool isFlyingNode = (animatingSwap && (i == swapA || i == swapB));
			if ((zPass == 0 && isFlyingNode) || (zPass == 1 && !isFlyingNode)) continue;

			const HeapNodeVisualLayout* node = layout.getTreeNodeAt(i);
			if (node == nullptr) continue;

			float cx = node->x;
			float cy = node->y;

			// Synchronised animated swap interpolation in Tree View
			if (isFlyingNode)
			{
				int otherIdx = (i == swapA) ? swapB : swapA;
				const HeapNodeVisualLayout* otherTree = layout.getTreeNodeAt(otherIdx);
				if (otherTree != nullptr)
				{
					cx = node->x + (otherTree->x - node->x) * swapT;
					cy = node->y + (otherTree->y - node->y) * swapT;
					float arc = std::sin(swapT * 3.14159265f) * 18.0f * ((i == swapA) ? -1.0f : 1.0f);
					cy += arc;
				}
			}

			float r = node->radius;
			bool isSelected = (selectedIndex == i);
			bool isHovered = (hoveredIndex == i);
			bool isRecommended = (recommendedIndex == i);
			bool isSwapping = (hasSwapHighlight && (i == swapA || i == swapB));
			bool isComparing = (i == cmpA || i == cmpB);
			bool isHeapify = (i == heapifyIdx);
			bool isExtract = (i == extractIdx);

			int discIdx = 0; // emerald (valid active heap node)
			sf::Color auraCol(75, 225, 135);
			sf::Color outlineCol(135, 248, 185, 230);

			if (isSwapping || isExtract)
			{
				discIdx = 1; // gold/amber
				auraCol = sf::Color(255, 212, 72);
				outlineCol = sf::Color(255, 235, 130, 250);
			}
			else if (isComparing || isHeapify || isSelected)
			{
				discIdx = 3; // bright cyan/blue
				auraCol = sf::Color(90, 215, 255);
				outlineCol = sf::Color(150, 238, 255, 250);
			}
			else if (node->isViolation)
			{
				discIdx = 2; // crimson violation
				auraCol = sf::Color(250, 75, 90);
				outlineCol = sf::Color(255, 135, 145, 250);
			}
			else if (node->isRoot)
			{
				discIdx = 1; // gold root MAX
				auraCol = sf::Color(245, 200, 65);
				outlineCol = sf::Color(255, 232, 140, 245);
			}

			// Radial aura
			float auraRadius = r * (isSelected || isSwapping || node->isRoot ? (2.35f + 0.16f * pulse) : 1.95f);
			treeGlowSprite.setPosition(cx, cy);
			treeGlowSprite.setScale(auraRadius / 128.0f, auraRadius / 128.0f);
			treeGlowSprite.setColor(sf::Color(auraCol.r, auraCol.g, auraCol.b,
				static_cast<sf::Uint8>(isSelected || isSwapping ? 150 : 92)));
			window.draw(treeGlowSprite);

			// Drop shadow
			glowCircle.setRadius(r * 1.03f);
			glowCircle.setOrigin(r * 1.03f, r * 1.03f);
			glowCircle.setPosition(cx + 4.0f, cy + 5.0f);
			glowCircle.setFillColor(sf::Color(5, 8, 20, 110));
			glowCircle.setOutlineThickness(0.0f);
			window.draw(glowCircle);

			// Glossy disc
			treeDiscSprite.setTexture(treeDiscTex[discIdx], false);
			treeDiscSprite.setColor(sf::Color::White);
			treeDiscSprite.setPosition(cx, cy);
			float discScale = r / 64.0f;
			treeDiscSprite.setScale(discScale, discScale);
			window.draw(treeDiscSprite);

			// Crisp outline
			nodeCircle.setRadius(r);
			nodeCircle.setOrigin(r, r);
			nodeCircle.setPosition(cx, cy);
			nodeCircle.setFillColor(sf::Color::Transparent);
			nodeCircle.setOutlineThickness(isSelected || isHovered || isSwapping ? 3.5f : (node->isRoot ? 3.0f : 2.0f));
			nodeCircle.setOutlineColor(isHovered ? sf::Color(255, 245, 210, 255) : outlineCol);
			window.draw(nodeCircle);

			// Recommended / root outer animated ring
			if (isRecommended || isSelected || isSwapping)
			{
				sf::Color ringCol = isSelected ? sf::Color(110, 235, 255, 235)
					: (isSwapping ? sf::Color(255, 215, 70, 245) : sf::Color(255, 195, 75, 215));
				float ringR = r + 6.5f + 2.0f * pulse;
				drawCurvyGlowArc(window, cx, cy, ringR, t * 1.8f, 1.8f, 2.8f, ringCol);
				drawCurvyGlowArc(window, cx, cy, ringR, t * 1.8f + 3.14159f, 1.8f, 2.8f, ringCol);
			}

			// Node value
			unsigned int valFontSz = (r < 20.0f) ? GameFonts::scaleFont(11u) : GameFonts::scaleFont(14u);
			sf::Text valTxt(to_string(node->value), subFont, valFontSz);
			valTxt.setStyle(sf::Text::Bold);
			valTxt.setFillColor(sf::Color::White);
			sf::FloatRect vb = valTxt.getLocalBounds();
			valTxt.setOrigin(vb.left + vb.width * 0.5f, vb.top + vb.height * 0.5f);
			valTxt.setPosition(cx, cy - 1.5f);
			window.draw(valTxt);

			// Accessibility badges above node & array index below node (when not overcrowded)
			if (treeCount <= 48)
			{
				string topTag = "";
				sf::Color tagBg(28, 38, 68, 220);
				sf::Color tagBorder(130, 220, 180, 220);
				sf::Color tagFg(230, 250, 240);

				if (isSwapping)
				{
					topTag = "SWP";
					tagBg = sf::Color(92, 68, 16, 238);
					tagBorder = sf::Color(255, 215, 75, 250);
					tagFg = sf::Color(255, 244, 195);
				}
				else if (isExtract)
				{
					topTag = "EXT";
					tagBg = sf::Color(92, 68, 16, 238);
					tagBorder = sf::Color(255, 215, 75, 250);
					tagFg = sf::Color(255, 244, 195);
				}
				else if (isSelected)
				{
					topTag = "SEL";
					tagBg = sf::Color(22, 65, 98, 235);
					tagBorder = sf::Color(100, 225, 255, 245);
					tagFg = sf::Color(220, 250, 255);
				}
				else if (isComparing)
				{
					topTag = "CMP";
					tagBg = sf::Color(22, 65, 98, 235);
					tagBorder = sf::Color(100, 225, 255, 245);
					tagFg = sf::Color(220, 250, 255);
				}
				else if (node->isViolation)
				{
					topTag = "!";
					tagBg = sf::Color(108, 22, 34, 238);
					tagBorder = sf::Color(255, 105, 115, 250);
					tagFg = sf::Color(255, 235, 235);
				}
				else if (node->isRoot)
				{
					topTag = "MAX";
					tagBg = sf::Color(92, 68, 16, 238);
					tagBorder = sf::Color(255, 215, 75, 250);
					tagFg = sf::Color(255, 244, 195);
				}

				if (!topTag.empty())
				{
					unsigned int tagSz = GameFonts::scaleFont(10u);
					sf::Vector2f tb = GameFonts::measureGartuxText(topTag, tagSz, sf::Text::Bold, font);
					float bw = tb.x + 14.0f;
					float bh = 20.0f;
					float bx = cx - bw * 0.5f;
					float by = cy - r - bh - 5.0f;

					UIProcedural::buildRoundedRectangle(badgeBodyVA, bx, by, bw, bh, bh * 0.5f, tagBg, tagBg, 8);
					UIProcedural::buildRoundedRectangleOutline(badgeOutlineVA, bx, by, bw, bh, bh * 0.5f, 1.5f, tagBorder, tagBorder, 8);
					window.draw(badgeBodyVA);
					window.draw(badgeOutlineVA);

					GameFonts::drawGartuxText(window, topTag, cx, by + bh * 0.5f, tagSz,
						tagFg, sf::Text::Bold, font, true, true);
				}

				// Index label below tree node: [0], [1], ...
				sf::Text idxTxt("[" + to_string(i) + "]", subFont, GameFonts::scaleFont(10u));
				idxTxt.setFillColor(sf::Color(185, 205, 240, 225));
				sf::FloatRect ib = idxTxt.getLocalBounds();
				idxTxt.setOrigin(ib.left + ib.width * 0.5f, ib.top);
				idxTxt.setPosition(cx, cy + r + 4.0f);
				window.draw(idxTxt);
			}
		}
	}

	// If active heap is empty because Heap Sort completed, show completion header above Array View
	if (treeCount == 0 && arrayCount > 0)
	{
		float msgY = layout.getArrayTopY() - 78.0f;

		sf::Text doneBanner("HEAP SORT COMPLETE - ALL TREASURES SORTED ASCENDING!", font, GameFonts::scaleFont(18u));
		doneBanner.setStyle(sf::Text::Bold);
		doneBanner.setFillColor(sf::Color(255, 220, 88));
		sf::FloatRect db = doneBanner.getLocalBounds();
		doneBanner.setOrigin(db.left + db.width * 0.5f, db.top + db.height * 0.5f);
		doneBanner.setPosition(boundsMidX, msgY);
		window.draw(doneBanner);
	}

	// ---- PASS 3: Synchronised Array View Region Headers (Accessibility Rule) ----
	if (arrayCount <= 20)
	{
		if (activeHeapSize > 0)
		{
			const HeapArrayCellLayout* a0 = layout.getArrayCellAt(0);
			const HeapArrayCellLayout* aLast = layout.getArrayCellAt(activeHeapSize - 1);
			if (a0 != nullptr && aLast != nullptr)
			{
				float x1 = a0->x;
				float x2 = aLast->x + aLast->w;
				float yBracket = a0->y - 12.0f;

				sf::RectangleShape bar(sf::Vector2f(x2 - x1, 2.5f));
				bar.setPosition(x1, yBracket);
				bar.setFillColor(sf::Color(95, 230, 155, 220));
				window.draw(bar);

				sf::Text hdr("ACTIVE HEAP [0.." + to_string(activeHeapSize - 1) + "]  (Size: " + to_string(activeHeapSize) + ")",
					subFont, GameFonts::scaleFont(11u));
				hdr.setStyle(sf::Text::Bold);
				hdr.setFillColor(sf::Color(120, 240, 175));
				sf::FloatRect hb = hdr.getLocalBounds();
				hdr.setOrigin(hb.left + hb.width * 0.5f, hb.top + hb.height);
				hdr.setPosition((x1 + x2) * 0.5f, yBracket - 5.0f);
				window.draw(hdr);
			}
		}

		if (activeHeapSize < arrayCount)
		{
			const HeapArrayCellLayout* s0 = layout.getArrayCellAt(activeHeapSize);
			const HeapArrayCellLayout* sLast = layout.getArrayCellAt(arrayCount - 1);
			if (s0 != nullptr && sLast != nullptr)
			{
				float x1 = s0->x;
				float x2 = sLast->x + sLast->w;
				float yBracket = s0->y - 12.0f;

				sf::RectangleShape bar(sf::Vector2f(x2 - x1, 2.5f));
				bar.setPosition(x1, yBracket);
				bar.setFillColor(sf::Color(250, 200, 75, 235));
				window.draw(bar);

				int sortedCnt = arrayCount - activeHeapSize;
				sf::Text hdr("SORTED REGION [" + to_string(activeHeapSize) + ".." + to_string(arrayCount - 1) +
					"]  (" + to_string(sortedCnt) + ")", subFont, GameFonts::scaleFont(11u));
				hdr.setStyle(sf::Text::Bold);
				hdr.setFillColor(sf::Color(255, 220, 105));
				sf::FloatRect hb = hdr.getLocalBounds();
				hdr.setOrigin(hb.left + hb.width * 0.5f, hb.top + hb.height);
				hdr.setPosition((x1 + x2) * 0.5f, yBracket - 5.0f);
				window.draw(hdr);
			}
		}
	}
	else
	{
		// Compact multi-row region header above the top row
		string regStr = "";
		if (activeHeapSize > 0)
		{
			regStr += "ACTIVE HEAP [0.." + to_string(activeHeapSize - 1) + "] (" + to_string(activeHeapSize) + ")";
		}
		if (activeHeapSize < arrayCount)
		{
			if (!regStr.empty()) regStr += "   |   ";
			regStr += "SORTED REGION [" + to_string(activeHeapSize) + ".." + to_string(arrayCount - 1) +
				"] (" + to_string(arrayCount - activeHeapSize) + ")";
		}
		sf::Text hdr(regStr, subFont, GameFonts::scaleFont(11u));
		hdr.setStyle(sf::Text::Bold);
		hdr.setFillColor(sf::Color(195, 235, 210));
		sf::FloatRect hb = hdr.getLocalBounds();
		hdr.setOrigin(hb.left + hb.width * 0.5f, hb.top + hb.height);
		hdr.setPosition(boundsMidX, layout.getArrayTopY() - 14.0f);
		window.draw(hdr);
	}

	// ---- PASS 4: Synchronised Array Cells (2 Z-order sub-passes so flying swap cells render on top) ----
	for (int zPass = 0; zPass < 2; zPass++)
	{
		for (int i = 0; i < arrayCount; i++)
		{
			bool isFlyingCell = (animatingSwap && (i == swapA || i == swapB));
			if ((zPass == 0 && isFlyingCell) || (zPass == 1 && !isFlyingCell)) continue;

			const HeapArrayCellLayout* cell = layout.getArrayCellAt(i);
			if (cell == nullptr) continue;

			float x = cell->x;
			float y = cell->y;

			// Synchronised animated swap interpolation in Array View!
			if (isFlyingCell)
			{
				int otherIdx = (i == swapA) ? swapB : swapA;
				const HeapArrayCellLayout* otherCell = layout.getArrayCellAt(otherIdx);
				if (otherCell != nullptr)
				{
					x = cell->x + (otherCell->x - cell->x) * swapT;
					y = cell->y + (otherCell->y - cell->y) * swapT;
					float hop = std::sin(swapT * 3.14159265f) * 16.0f * ((i == swapA) ? -1.0f : 1.0f);
					y += hop;
				}
			}

			bool isSelected = (selectedIndex == i);
			bool isHovered = (hoveredIndex == i);
			bool isRecommended = (recommendedIndex == i);
			bool isSwapping = (hasSwapHighlight && (i == swapA || i == swapB));
			bool isComparing = (i == cmpA || i == cmpB);
			bool isHeapify = (i == heapifyIdx);
			bool isExtract = (i == extractIdx);
			bool isJustSorted = (i == markSortedIdx);

			sf::Color fillCol(22, 42, 66, 225);
			sf::Color borderCol(90, 210, 155, 215);
			float borderThick = 2.0f;

			if (cell->isSorted)
			{
				fillCol = (isJustSorted || sortCelebrate) ? sf::Color(92, 68, 22, 240) : sf::Color(54, 42, 22, 225);
				borderCol = sf::Color(250, 200, 75, 240);
				borderThick = isJustSorted ? 3.2f : 2.2f;
			}
			else if (isSwapping || isExtract)
			{
				fillCol = sf::Color(98, 72, 20, 240);
				borderCol = sf::Color(255, 225, 95, 255);
				borderThick = 3.2f;
			}
			else if (isSelected || isComparing || isHeapify)
			{
				fillCol = sf::Color(22, 64, 98, 238);
				borderCol = sf::Color(100, 225, 255, 250);
				borderThick = 3.0f;
			}
			else if (cell->isViolation)
			{
				fillCol = sf::Color(92, 24, 38, 235);
				borderCol = sf::Color(255, 95, 105, 245);
				borderThick = 2.8f;
			}
			else if (cell->isRoot || isRecommended)
			{
				fillCol = sf::Color(72, 56, 20, 235);
				borderCol = sf::Color(255, 215, 80, 245);
				borderThick = 2.6f;
			}

			if (isHovered)
			{
				borderCol = sf::Color(255, 248, 220, 255);
				borderThick = 3.2f;
			}

			sf::RectangleShape box(sf::Vector2f(cell->w, cell->h));
			box.setPosition(x, y);
			box.setFillColor(fillCol);
			box.setOutlineThickness(borderThick);
			box.setOutlineColor(borderCol);
			window.draw(box);

			// Subtle inner double-border for sorted region cells (accessibility shape distinction)
			if (cell->isSorted)
			{
				sf::RectangleShape inner(sf::Vector2f(cell->w - 6.0f, cell->h - 6.0f));
				inner.setPosition(x + 3.0f, y + 3.0f);
				inner.setFillColor(sf::Color::Transparent);
				inner.setOutlineThickness(1.0f);
				inner.setOutlineColor(sf::Color(255, 225, 120, 120));
				window.draw(inner);
			}

			// Cell value
			sf::Text valTxt(to_string(cell->value), subFont, GameFonts::scaleFont(14u));
			valTxt.setStyle(sf::Text::Bold);
			valTxt.setFillColor(cell->isSorted ? sf::Color(255, 238, 175) : sf::Color::White);
			sf::FloatRect vb = valTxt.getLocalBounds();
			valTxt.setOrigin(vb.left + vb.width * 0.5f, vb.top + vb.height * 0.5f);
			valTxt.setPosition(x + cell->w * 0.5f, y + cell->h * 0.45f);
			window.draw(valTxt);

			// Tiny corner status tag inside cell (SRT / SWP / EXT / SEL / CMP / ! / MAX)
			string cellTag = "";
			if (cell->isSorted) cellTag = "SRT";
			else if (isSwapping) cellTag = "SWP";
			else if (isExtract) cellTag = "EXT";
			else if (isSelected) cellTag = "SEL";
			else if (isComparing) cellTag = "CMP";
			else if (cell->isViolation) cellTag = "!";
			else if (cell->isRoot) cellTag = "MAX";

			if (!cellTag.empty())
			{
				GameFonts::drawGartuxText(window, cellTag,
					x + cell->w * 0.5f, y + cell->h - 9.0f, GameFonts::scaleFont(8u),
					cell->isViolation ? sf::Color(255, 145, 150) : sf::Color(255, 225, 120),
					sf::Text::Bold, font, true, true);
			}

			// Fixed array slot index below cell (anchored at slot position cell->x, cell->y)
			if (zPass == 0 || !isFlyingCell)
			{
				sf::Text idxTxt("[" + to_string(i) + "]", subFont, GameFonts::scaleFont(10u));
				idxTxt.setFillColor(cell->isSorted ? sf::Color(245, 205, 100, 220) : sf::Color(175, 198, 238, 220));
				sf::FloatRect ib = idxTxt.getLocalBounds();
				idxTxt.setOrigin(ib.left + ib.width * 0.5f, ib.top);
				idxTxt.setPosition(cell->x + cell->w * 0.5f, cell->y + cell->h + 5.0f);
				window.draw(idxTxt);
			}
		}
	}
}

void Renderer::drawHeapHoverTooltip(sf::RenderWindow& window,
	const sf::Font& font,
	const HeapLayoutEngine& layout,
	int hoveredIndex,
	sf::Vector2f screenMousePos,
	sf::Vector2f windowSize)
{
	if (hoveredIndex < 0 || hoveredIndex >= layout.getArrayCellCount())
	{
		return;
	}
	const HeapArrayCellLayout* cell = layout.getArrayCellAt(hoveredIndex);
	if (cell == nullptr) return;

	const sf::Font* subFontPtr = GameFonts::manlineSlabsFont();
	const sf::Font& subFont = (subFontPtr != nullptr) ? *subFontPtr : font;

	float boxW = 315.0f;
	float boxH = 152.0f;
	float bx = screenMousePos.x + 18.0f;
	float by = screenMousePos.y + 18.0f;
	if (bx + boxW > windowSize.x - 10.0f) bx = screenMousePos.x - boxW - 14.0f;
	if (by + boxH > windowSize.y - 10.0f) by = screenMousePos.y - boxH - 14.0f;
	if (bx < 8.0f) bx = 8.0f;
	if (by < 8.0f) by = 8.0f;

	tooltipRect.setSize(sf::Vector2f(boxW, boxH));
	tooltipRect.setPosition(bx, by);
	tooltipRect.setFillColor(sf::Color(16, 20, 42, 242));
	tooltipRect.setOutlineThickness(1.8f);
	tooltipRect.setOutlineColor(cell->isViolation ? sf::Color(255, 95, 105)
		: (cell->isSorted ? sf::Color(250, 205, 85) : sf::Color(110, 225, 195)));
	window.draw(tooltipRect);

	int activeSz = layout.getActiveHeapSize();
	int pIdx = (hoveredIndex > 0) ? ((hoveredIndex - 1) / 2) : -1;
	int lIdx = 2 * hoveredIndex + 1;
	int rIdx = 2 * hoveredIndex + 2;

	const HeapArrayCellLayout* pCell = (cell->inActiveHeap && pIdx >= 0 && pIdx < activeSz) ? layout.getArrayCellAt(pIdx) : nullptr;
	const HeapArrayCellLayout* lCell = (cell->inActiveHeap && lIdx < activeSz) ? layout.getArrayCellAt(lIdx) : nullptr;
	const HeapArrayCellLayout* rCell = (cell->inActiveHeap && rIdx < activeSz) ? layout.getArrayCellAt(rIdx) : nullptr;
	const HeapNodeVisualLayout* tNode = cell->inActiveHeap ? layout.getTreeNodeAt(hoveredIndex) : nullptr;

	string parentStr = (pCell != nullptr) ? ("[" + to_string(pIdx) + "]=" + to_string(pCell->value)) : "none";
	string leftStr = (lCell != nullptr) ? ("[" + to_string(lIdx) + "]=" + to_string(lCell->value)) : "none";
	string rightStr = (rCell != nullptr) ? ("[" + to_string(rIdx) + "]=" + to_string(rCell->value)) : "none";
	string depthStr = (tNode != nullptr) ? ("   |   Depth: " + to_string(tNode->depth)) : "";
	string statusStr = cell->isSorted ? "SORTED REGION (Locked)"
		: (cell->isViolation ? "VIOLATION [!] (Parent < Child)"
			: (cell->isRoot ? "ROOT MAXIMUM [MAX]" : "ACTIVE HEAP [OK]"));

	sf::Text header("SLOT [" + to_string(hoveredIndex) + "]  |  VALUE: " + to_string(cell->value),
		subFont, GameFonts::scaleFont(13u));
	header.setStyle(sf::Text::Bold);
	header.setFillColor(sf::Color(255, 225, 115));
	header.setPosition(bx + 12.0f, by + 10.0f);
	window.draw(header);

	string bodyStr =
		"Status: " + statusStr + "\n" +
		"Parent: " + parentStr + depthStr + "\n" +
		"Left: " + leftStr + "   Right: " + rightStr + "\n" +
		"Region: " + string(cell->inActiveHeap ? "Active Heap" : "Sorted Suffix");
	GameFonts::drawGartuxText(window, bodyStr, bx + 12.0f, by + 40.0f,
		GameFonts::scaleFont(11u), sf::Color(215, 228, 250), sf::Text::Regular, font);
}
