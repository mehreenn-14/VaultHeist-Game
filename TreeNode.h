#pragma once

struct TreeNode
{
	int id;
	int key;
	TreeNode* left;
	TreeNode* right;
	TreeNode* parent;
	int height;//height of the node in the tree - so we dont have to recalculate each time
	int size; //no.of rooms in subtree including the current room

	TreeNode(int newId, int newKey)
	{
		id = newId;
		key = newKey;
		left = nullptr;
		right = nullptr;
		parent = nullptr;
		height = 1;
		size = 1;
	}

};