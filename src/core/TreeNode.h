#pragma once 
#include "core/nodearray.h"
#include "core/EventLog.h"

class TreeNode
{
public:
	int id;
	int key;
	TreeNode* left;
	TreeNode* right;
	TreeNode* parent;

	TreeNode(int ID, int val);
	virtual ~TreeNode() = default;
	static int countnodes(TreeNode* root);

	static void preorder_recursive(TreeNode* root, Nodearray& result, EventLog* log = nullptr);
	static void postorder_recursive(TreeNode* root, Nodearray& result, EventLog* log = nullptr);
	static void inorder_recursive(TreeNode* root, Nodearray& result, EventLog* log = nullptr);
	static void preorder_iterative(TreeNode* root, Nodearray& result, EventLog* log = nullptr);
	static void inorder_iterative(TreeNode* root, Nodearray& result, EventLog* log = nullptr);
	static void postorder_iterative(TreeNode* root, Nodearray& result, EventLog* log = nullptr);

	static void levelorder(TreeNode* root, Nodearray& result, EventLog* log = nullptr);
	static void levelorder_recursive(TreeNode* root, Nodearray& result, EventLog* log = nullptr);
	static int height(TreeNode* node);
	static int diameter(TreeNode* node);
	static void mirror(TreeNode* root, EventLog* log = nullptr);
	static bool isSameTree(TreeNode* a, TreeNode* b);
	static bool isSymmetric(TreeNode* root);
	static bool isSymmetric(TreeNode* a, TreeNode* b);
};

void deleteTree(TreeNode* root);

