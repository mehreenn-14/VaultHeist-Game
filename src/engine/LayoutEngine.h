#pragma once
#include <cmath>
#include "core/avl.h"
#include "core/heap.h"
#include "core/TreeNode.h"

const int MAX_LAYOUT_NODES = 512;

struct HeapNodeVisualLayout
{
	int index;
	int value;
	int parentIdx;
	int leftIdx;
	int rightIdx;
	int depth;
	float x;
	float y;
	float radius;
	bool isRoot;
	bool isViolation;

	HeapNodeVisualLayout()
	{
		index = -1;
		value = 0;
		parentIdx = -1;
		leftIdx = -1;
		rightIdx = -1;
		depth = 0;
		x = 0.0f;
		y = 0.0f;
		radius = 26.0f;
		isRoot = false;
		isViolation = false;
	}
};

struct HeapArrayCellLayout
{
	int index;
	int value;
	float x;
	float y;
	float w;
	float h;
	bool inActiveHeap;
	bool isSorted;
	bool isRoot;
	bool isViolation;

	HeapArrayCellLayout()
	{
		index = -1;
		value = 0;
		x = 0.0f;
		y = 0.0f;
		w = 56.0f;
		h = 52.0f;
		inActiveHeap = false;
		isSorted = false;
		isRoot = false;
		isViolation = false;
	}
};

class HeapLayoutEngine
{
	HeapNodeVisualLayout treeNodes[MAX_LAYOUT_NODES];
	int treeNodeCount;
	HeapArrayCellLayout arrayCells[MAX_LAYOUT_NODES];
	int arrayCellCount;
	int activeHeapSize;
	float arrayTopY;
	float minX;
	float maxX;
	float minY;
	float maxY;

public:
	HeapLayoutEngine();
	void computeLayout(const int* values, int totalSize, int heapSize,
		float centerX, float topY, float canvasWidth);
	void computeLayout(const MaxHeap& heap, float centerX, float topY, float canvasWidth);

	int getTreeNodeCount() const;
	const HeapNodeVisualLayout* getTreeNodeAt(int index) const;
	int getArrayCellCount() const;
	const HeapArrayCellLayout* getArrayCellAt(int index) const;
	int getActiveHeapSize() const;
	float getArrayTopY() const;

	int hitTestTreeNode(float worldX, float worldY) const;
	int hitTestArrayCell(float worldX, float worldY) const;
	int hitTestAny(float worldX, float worldY) const;
	void getBounds(float& outMinX, float& outMaxX, float& outMinY, float& outMaxY) const;
};

struct NodeVisualLayout
{
	int id;
	int key;
	int parentId;
	int leftId;
	int rightId;
	int height;
	int size;
	int balanceFactor;
	int depth;
	float x;
	float y;
	float radius;

	NodeVisualLayout()
	{
		id = 0;
		key = 0;
		parentId = 0;
		leftId = 0;
		rightId = 0;
		height = 1;
		size = 1;
		balanceFactor = 0;
		depth = 0;
		x = 0.0f;
		y = 0.0f;
		radius = 24.0f;
	}
};

class LayoutEngine
{
	NodeVisualLayout nodes[MAX_LAYOUT_NODES];
	int nodeCount;
	float minX;
	float maxX;
	float minY;
	float maxY;

public:
	LayoutEngine();
	void computeLayout(AVLTree& tree, float centerX, float topY, float horizontalSpacing, float verticalSpacing);
	void computeLayout(TreeNode* root, float centerX, float topY, float horizontalSpacing, float verticalSpacing);
	int getNodeCount() const;
	const NodeVisualLayout* getNodeAt(int index) const;
	const NodeVisualLayout* findNodeById(int nodeId) const;
	int hitTestNode(float worldX, float worldY) const;
	void getBounds(float& outMinX, float& outMaxX, float& outMinY, float& outMaxY) const;

private:
	void assignInorderPositions(AVLTree& tree, AVLNode* node, int parentId, int depth,
		int& inorderCounter, float horizontalSpacing, float topY, float verticalSpacing, float radius);
	void assignInorderPositionsTreeNode(TreeNode* node, int parentId, int depth,
		int& inorderCounter, float horizontalSpacing, float topY, float verticalSpacing, float radius,
		int& outHeight, int& outSize);
};
