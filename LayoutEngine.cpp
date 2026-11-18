#include "LayoutEngine.h"
using namespace std;

LayoutEngine::LayoutEngine()
{
	nodeCount = 0;
	minX = 0.0f;
	maxX = 0.0f;
	minY = 0.0f;
	maxY = 0.0f;
}

void LayoutEngine::computeLayout(AVLTree& tree, float centerX, float topY, float horizontalSpacing, float verticalSpacing)
{
	nodeCount = 0;
	AVLNode* root = tree.getRoot();
	if (root == nullptr)
	{
		minX = centerX - 100.0f;
		maxX = centerX + 100.0f;
		minY = topY;
		maxY = topY + 100.0f;
		return;
	}

	int totalNodes = tree.getSize(root);
	float radius = 29.0f;
	if (totalNodes > 60)
	{
		radius = 18.0f;
		horizontalSpacing = 40.0f;
		verticalSpacing = 74.0f;
	}
	else if (totalNodes > 25)
	{
		radius = 23.0f;
		horizontalSpacing = 52.0f;
		verticalSpacing = 88.0f;
	}

	int inorderCounter = 0;
	assignInorderPositions(tree, root, 0, 0, inorderCounter, horizontalSpacing, topY, verticalSpacing, radius);

	// Recenter horizontally around centerX based on root or midpoint
	float spanWidth = static_cast<float>(inorderCounter > 1 ? inorderCounter - 1 : 0) * horizontalSpacing;
	float shiftX = centerX - spanWidth * 0.5f;

	minX = 999999.0f;
	maxX = -999999.0f;
	minY = 999999.0f;
	maxY = -999999.0f;

	for (int i = 0; i < nodeCount; i++)
	{
		nodes[i].x += shiftX;
		if (nodes[i].x - nodes[i].radius < minX) minX = nodes[i].x - nodes[i].radius;
		if (nodes[i].x + nodes[i].radius > maxX) maxX = nodes[i].x + nodes[i].radius;
		if (nodes[i].y - nodes[i].radius < minY) minY = nodes[i].y - nodes[i].radius;
		if (nodes[i].y + nodes[i].radius > maxY) maxY = nodes[i].y + nodes[i].radius;
	}
}

void LayoutEngine::assignInorderPositions(AVLTree& tree, AVLNode* node, int parentId, int depth,
	int& inorderCounter, float horizontalSpacing, float topY, float verticalSpacing, float radius)
{
	if (node == nullptr || nodeCount >= MAX_LAYOUT_NODES)
	{
		return;
	}

	assignInorderPositions(tree, node->left, node->id, depth + 1,
		inorderCounter, horizontalSpacing, topY, verticalSpacing, radius);

	if (nodeCount < MAX_LAYOUT_NODES)
	{
		NodeVisualLayout item;
		item.id = node->id;
		item.key = node->key;
		item.parentId = parentId;
		item.leftId = node->left != nullptr ? node->left->id : 0;
		item.rightId = node->right != nullptr ? node->right->id : 0;
		item.height = node->height;
		item.size = node->size;
		item.balanceFactor = tree.getBalanceFactor(node);
		item.depth = depth;
		item.x = static_cast<float>(inorderCounter) * horizontalSpacing;
		item.y = topY + static_cast<float>(depth) * verticalSpacing;
		item.radius = radius;

		nodes[nodeCount] = item;
		nodeCount++;
		inorderCounter++;
	}

	assignInorderPositions(tree, node->right, node->id, depth + 1,
		inorderCounter, horizontalSpacing, topY, verticalSpacing, radius);
}

int LayoutEngine::getNodeCount() const
{
	return nodeCount;
}

const NodeVisualLayout* LayoutEngine::getNodeAt(int index) const
{
	if (index < 0 || index >= nodeCount)
	{
		return nullptr;
	}
	return &nodes[index];
}

const NodeVisualLayout* LayoutEngine::findNodeById(int nodeId) const
{
	for (int i = 0; i < nodeCount; i++)
	{
		if (nodes[i].id == nodeId)
		{
			return &nodes[i];
		}
	}
	return nullptr;
}

int LayoutEngine::hitTestNode(float worldX, float worldY) const
{
	for (int i = nodeCount - 1; i >= 0; i--)
	{
		float dx = worldX - nodes[i].x;
		float dy = worldY - nodes[i].y;
		float r = nodes[i].radius + 4.0f;
		if (dx * dx + dy * dy <= r * r)
		{
			return nodes[i].id;
		}
	}
	return 0;
}

void LayoutEngine::getBounds(float& outMinX, float& outMaxX, float& outMinY, float& outMaxY) const
{
	outMinX = minX;
	outMaxX = maxX;
	outMinY = minY;
	outMaxY = maxY;
}
