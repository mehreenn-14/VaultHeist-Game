#include "engine/LayoutEngine.h"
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

	assignInorderPositions(tree, node->leftAVL(), node->id, depth + 1,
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
		item.balanceFactor = tree.balanceFactor(node);
		item.depth = depth;
		item.x = static_cast<float>(inorderCounter) * horizontalSpacing;
		item.y = topY + static_cast<float>(depth) * verticalSpacing;
		item.radius = radius;

		nodes[nodeCount] = item;
		nodeCount++;
		inorderCounter++;
	}

	assignInorderPositions(tree, node->rightAVL(), node->id, depth + 1,
		inorderCounter, horizontalSpacing, topY, verticalSpacing, radius);
}

void LayoutEngine::computeLayout(TreeNode* root, float centerX, float topY, float horizontalSpacing, float verticalSpacing)
{
	nodeCount = 0;
	if (root == nullptr)
	{
		minX = centerX - 100.0f;
		maxX = centerX + 100.0f;
		minY = topY;
		maxY = topY + 100.0f;
		return;
	}

	int totalNodes = TreeNode::countnodes(root);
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
	int rootH = 0;
	int rootSz = 0;
	assignInorderPositionsTreeNode(root, 0, 0, inorderCounter, horizontalSpacing, topY, verticalSpacing, radius, rootH, rootSz);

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

void LayoutEngine::assignInorderPositionsTreeNode(TreeNode* node, int parentId, int depth,
	int& inorderCounter, float horizontalSpacing, float topY, float verticalSpacing, float radius,
	int& outHeight, int& outSize)
{
	if (node == nullptr)
	{
		outHeight = 0;
		outSize = 0;
		return;
	}

	int lh = 0, lsz = 0;
	assignInorderPositionsTreeNode(node->left, node->id, depth + 1,
		inorderCounter, horizontalSpacing, topY, verticalSpacing, radius, lh, lsz);

	int myIdx = -1;
	if (nodeCount < MAX_LAYOUT_NODES)
	{
		myIdx = nodeCount;
		NodeVisualLayout item;
		item.id = node->id;
		item.key = node->key;
		item.parentId = parentId;
		item.leftId = node->left != nullptr ? node->left->id : 0;
		item.rightId = node->right != nullptr ? node->right->id : 0;
		item.depth = depth;
		item.x = static_cast<float>(inorderCounter) * horizontalSpacing;
		item.y = topY + static_cast<float>(depth) * verticalSpacing;
		item.radius = radius;

		nodes[myIdx] = item;
		nodeCount++;
		inorderCounter++;
	}

	int rh = 0, rsz = 0;
	assignInorderPositionsTreeNode(node->right, node->id, depth + 1,
		inorderCounter, horizontalSpacing, topY, verticalSpacing, radius, rh, rsz);

	outHeight = (lh > rh ? lh : rh) + 1;
	outSize = lsz + rsz + 1;
	if (myIdx >= 0)
	{
		nodes[myIdx].height = outHeight;
		nodes[myIdx].size = outSize;
		nodes[myIdx].balanceFactor = lh - rh;
	}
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

// ---------------------------------------------------------------------------
// HeapLayoutEngine — Synchronised Complete Binary Tree + Array Strip Layout
// ---------------------------------------------------------------------------
HeapLayoutEngine::HeapLayoutEngine()
{
	treeNodeCount = 0;
	arrayCellCount = 0;
	activeHeapSize = 0;
	arrayTopY = 440.0f;
	minX = 0.0f;
	maxX = 0.0f;
	minY = 0.0f;
	maxY = 0.0f;
}

void HeapLayoutEngine::computeLayout(const MaxHeap& heap, float centerX, float topY, float canvasWidth)
{
	computeLayout(heap.getRawArray(), heap.getTotalSize(), heap.getHeapSize(), centerX, topY, canvasWidth);
}

void HeapLayoutEngine::computeLayout(const int* values, int totalSize, int heapSize,
	float centerX, float topY, float canvasWidth)
{
	treeNodeCount = 0;
	arrayCellCount = 0;
	activeHeapSize = 0;

	if (values == nullptr || totalSize <= 0)
	{
		arrayTopY = topY + 180.0f;
		minX = centerX - 160.0f;
		maxX = centerX + 160.0f;
		minY = topY;
		maxY = arrayTopY + 80.0f;
		return;
	}

	int clampedTotal = (totalSize > MAX_LAYOUT_NODES) ? MAX_LAYOUT_NODES : totalSize;
	int clampedHeap = (heapSize > clampedTotal) ? clampedTotal : (heapSize < 0 ? 0 : heapSize);
	activeHeapSize = clampedHeap;

	// Compute complete binary tree height for active heap
	int height = 0;
	int nodesCovered = 0;
	int levelWidth = 1;
	while (nodesCovered < clampedHeap)
	{
		nodesCovered += levelWidth;
		levelWidth *= 2;
		height++;
	}

	float radius = 27.0f;
	float vertStep = 94.0f;
	float leafGap = 86.0f;
	if (clampedHeap > 63)
	{
		radius = 16.0f;
		vertStep = 64.0f;
		leafGap = 42.0f;
	}
	else if (clampedHeap > 31)
	{
		radius = 19.0f;
		vertStep = 74.0f;
		leafGap = 54.0f;
	}
	else if (clampedHeap > 15)
	{
		radius = 23.0f;
		vertStep = 84.0f;
		leafGap = 68.0f;
	}

	int maxLeaves = (height > 0) ? (1 << (height - 1)) : 1;
	float desiredTreeW = static_cast<float>(maxLeaves) * leafGap;
	float minSpan = (canvasWidth > 420.0f) ? (canvasWidth * 0.62f) : 420.0f;
	if (clampedHeap <= 15 && desiredTreeW < minSpan)
	{
		desiredTreeW = minSpan;
	}

	minX = 999999.0f;
	maxX = -999999.0f;
	minY = 999999.0f;
	maxY = -999999.0f;

	float maxTreeBottomY = topY + 60.0f;

	// 1. Lay out active heap nodes in complete binary tree slots
	int curDepth = 0;
	int nextLevelStart = 1;
	int levelStart = 0;
	for (int i = 0; i < clampedHeap; i++)
	{
		if (i >= nextLevelStart)
		{
			curDepth++;
			levelStart = nextLevelStart;
			nextLevelStart = levelStart + (1 << curDepth);
		}
		int slotsInLevel = 1 << curDepth;
		int slotIdx = i - levelStart;

		float x = centerX - desiredTreeW * 0.5f +
			((static_cast<float>(slotIdx) + 0.5f) / static_cast<float>(slotsInLevel)) * desiredTreeW;
		float y = topY + static_cast<float>(curDepth) * vertStep;

		int left = 2 * i + 1;
		int right = 2 * i + 2;
		bool violation = false;
		if (left < clampedHeap && values[i] < values[left]) violation = true;
		if (right < clampedHeap && values[i] < values[right]) violation = true;

		HeapNodeVisualLayout node;
		node.index = i;
		node.value = values[i];
		node.parentIdx = (i > 0) ? ((i - 1) / 2) : -1;
		node.leftIdx = (left < clampedHeap) ? left : -1;
		node.rightIdx = (right < clampedHeap) ? right : -1;
		node.depth = curDepth;
		node.x = x;
		node.y = y;
		node.radius = radius;
		node.isRoot = (i == 0);
		node.isViolation = violation;

		treeNodes[treeNodeCount] = node;
		treeNodeCount++;

		if (x - radius < minX) minX = x - radius;
		if (x + radius > maxX) maxX = x + radius;
		if (y - radius < minY) minY = y - radius;
		if (y + radius > maxY) maxY = y + radius;
		if (y + radius > maxTreeBottomY) maxTreeBottomY = y + radius;
	}

	// 2. Lay out synchronised Array View directly below the Heap Tree
	arrayTopY = (clampedHeap > 0) ? (maxTreeBottomY + 86.0f) : (topY + 120.0f);

	int maxPerRow = (clampedTotal <= 20) ? clampedTotal : 20;
	float cellW = (clampedTotal <= 12) ? 64.0f : (clampedTotal <= 20 ? 52.0f : 44.0f);
	float cellH = (clampedTotal <= 12) ? 54.0f : 46.0f;
	float cellGap = 6.0f;
	float regionSplitGap = (clampedHeap > 0 && clampedHeap < clampedTotal) ? 24.0f : 0.0f;

	for (int i = 0; i < clampedTotal; i++)
	{
		int row = i / maxPerRow;
		int col = i % maxPerRow;
		int rowStart = row * maxPerRow;
		int rowEnd = rowStart + maxPerRow;
		if (rowEnd > clampedTotal) rowEnd = clampedTotal;
		int itemsInRow = rowEnd - rowStart;

		bool splitInThisRow = (regionSplitGap > 0.0f && clampedHeap > rowStart && clampedHeap < rowEnd);
		float rowW = static_cast<float>(itemsInRow) * cellW +
			static_cast<float>(itemsInRow > 1 ? itemsInRow - 1 : 0) * cellGap +
			(splitInThisRow ? regionSplitGap : 0.0f);
		float startX = centerX - rowW * 0.5f;

		float cx = startX + static_cast<float>(col) * (cellW + cellGap);
		if (splitInThisRow && i >= clampedHeap)
		{
			cx += regionSplitGap;
		}
		float cy = arrayTopY + static_cast<float>(row) * (cellH + 34.0f);

		bool inActive = (i < clampedHeap);
		bool violation = false;
		if (inActive)
		{
			int left = 2 * i + 1;
			int right = 2 * i + 2;
			if (left < clampedHeap && values[i] < values[left]) violation = true;
			if (right < clampedHeap && values[i] < values[right]) violation = true;
		}

		HeapArrayCellLayout cell;
		cell.index = i;
		cell.value = values[i];
		cell.x = cx;
		cell.y = cy;
		cell.w = cellW;
		cell.h = cellH;
		cell.inActiveHeap = inActive;
		cell.isSorted = !inActive;
		cell.isRoot = (inActive && i == 0);
		cell.isViolation = violation;

		arrayCells[arrayCellCount] = cell;
		arrayCellCount++;

		if (cx < minX) minX = cx;
		if (cx + cellW > maxX) maxX = cx + cellW;
		if (cy - 26.0f < minY) minY = cy - 26.0f;
		if (cy + cellH + 28.0f > maxY) maxY = cy + cellH + 28.0f;
	}

	if (clampedHeap == 0 && clampedTotal > 0)
	{
		float bannerTop = arrayTopY - 96.0f;
		if (bannerTop < minY) minY = bannerTop;
	}
}

int HeapLayoutEngine::getTreeNodeCount() const
{
	return treeNodeCount;
}

const HeapNodeVisualLayout* HeapLayoutEngine::getTreeNodeAt(int index) const
{
	if (index < 0 || index >= treeNodeCount)
	{
		return nullptr;
	}
	return &treeNodes[index];
}

int HeapLayoutEngine::getArrayCellCount() const
{
	return arrayCellCount;
}

const HeapArrayCellLayout* HeapLayoutEngine::getArrayCellAt(int index) const
{
	if (index < 0 || index >= arrayCellCount)
	{
		return nullptr;
	}
	return &arrayCells[index];
}

int HeapLayoutEngine::getActiveHeapSize() const
{
	return activeHeapSize;
}

float HeapLayoutEngine::getArrayTopY() const
{
	return arrayTopY;
}

int HeapLayoutEngine::hitTestTreeNode(float worldX, float worldY) const
{
	for (int i = treeNodeCount - 1; i >= 0; i--)
	{
		float dx = worldX - treeNodes[i].x;
		float dy = worldY - treeNodes[i].y;
		float r = treeNodes[i].radius + 5.0f;
		if (dx * dx + dy * dy <= r * r)
		{
			return treeNodes[i].index;
		}
	}
	return -1;
}

int HeapLayoutEngine::hitTestArrayCell(float worldX, float worldY) const
{
	for (int i = 0; i < arrayCellCount; i++)
	{
		const HeapArrayCellLayout& c = arrayCells[i];
		if (worldX >= c.x && worldX <= c.x + c.w &&
			worldY >= c.y && worldY <= c.y + c.h)
		{
			return c.index;
		}
	}
	return -1;
}

int HeapLayoutEngine::hitTestAny(float worldX, float worldY) const
{
	int hitTree = hitTestTreeNode(worldX, worldY);
	if (hitTree >= 0)
	{
		return hitTree;
	}
	return hitTestArrayCell(worldX, worldY);
}

void HeapLayoutEngine::getBounds(float& outMinX, float& outMaxX, float& outMinY, float& outMaxY) const
{
	outMinX = minX;
	outMaxX = maxX;
	outMinY = minY;
	outMaxY = maxY;
}
