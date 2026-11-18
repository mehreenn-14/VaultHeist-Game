#pragma once
#include <cmath>
#include "avl.h"
using namespace std;

const int MAX_LAYOUT_NODES = 512;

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
	int getNodeCount() const;
	const NodeVisualLayout* getNodeAt(int index) const;
	const NodeVisualLayout* findNodeById(int nodeId) const;
	int hitTestNode(float worldX, float worldY) const;
	void getBounds(float& outMinX, float& outMaxX, float& outMinY, float& outMaxY) const;

private:
	void assignInorderPositions(AVLTree& tree, AVLNode* node, int parentId, int depth,
		int& inorderCounter, float horizontalSpacing, float topY, float verticalSpacing, float radius);
};
