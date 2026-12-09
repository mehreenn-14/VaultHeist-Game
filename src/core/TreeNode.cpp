#include "core/TreeNode.h"
#include "core/stack.h"
#include "core/queue.h"
#include <iostream>
using namespace std;

TreeNode::TreeNode(int ID, int val)
{
	id = ID;
	key = val;
	left = nullptr;
	right = nullptr;
	parent = nullptr;
}

static inline void recordVisit(EventLog* log, TreeNode* node)
{
	if (log != nullptr && node != nullptr)
	{
		AVLTreeEvent ev;
		ev.type = EVENT_VISIT;
		ev.nodeId = node->id;
		ev.key = node->key;
		log->add(ev);
	}
}

int TreeNode::countnodes(TreeNode* root)
{
	if (root == nullptr)
	{
		return 0;
	}
	Stack s;
	s.push(root);
	int total = 0;
	while (!s.isEmpty())
	{
		TreeNode* cur = s.pop();
		total++;
		if (cur->left != nullptr) s.push(cur->left);
		if (cur->right != nullptr) s.push(cur->right);
	}
	return total;
}

void TreeNode::preorder_recursive(TreeNode* root, Nodearray& result, EventLog* log)
{
	if (root != nullptr)
	{
		result.checksize(root->id);
		recordVisit(log, root);
		preorder_recursive(root->left, result, log);
		preorder_recursive(root->right, result, log);
	}
}

void TreeNode::postorder_recursive(TreeNode* root, Nodearray& result, EventLog* log)
{
	if (root != nullptr)
	{
		postorder_recursive(root->left, result, log);
		postorder_recursive(root->right, result, log);
		result.checksize(root->id);
		recordVisit(log, root);
	}
}

void TreeNode::inorder_recursive(TreeNode* root, Nodearray& result, EventLog* log)
{
	if (root != nullptr)
	{
		inorder_recursive(root->left, result, log);
		result.checksize(root->id);
		recordVisit(log, root);
		inorder_recursive(root->right, result, log);
	}
}

void TreeNode::preorder_iterative(TreeNode* root, Nodearray& result, EventLog* log)
{
	if (root == nullptr)
	{
		return;
	}

	Stack s;
	s.push(root);
	while (!s.isEmpty())
	{
		TreeNode* current = s.pop();
		result.checksize(current->id);
		recordVisit(log, current);

		if (current->right != nullptr)
		{
			s.push(current->right);
		}
		if (current->left != nullptr)
		{
			s.push(current->left);
		}
	}
}

void TreeNode::inorder_iterative(TreeNode* root, Nodearray& result, EventLog* log)
{
	if (root == nullptr)
	{
		return;
	}

	Stack s;
	TreeNode* current = root;

	while (current != nullptr || !s.isEmpty())
	{
		while (current != nullptr)
		{
			s.push(current);
			current = current->left;
		}

		current = s.pop();
		result.checksize(current->id);
		recordVisit(log, current);
		current = current->right;
	}
}

void TreeNode::postorder_iterative(TreeNode* root, Nodearray& result, EventLog* log)
{
	if (root == nullptr)
	{
		return;
	}

	Stack s;
	TreeNode* current = root;
	TreeNode* lastvisited = nullptr;

	while (current != nullptr || !s.isEmpty())
	{
		if (current != nullptr)
		{
			s.push(current);
			current = current->left;
		}
		else
		{
			TreeNode* checknode = s.peek();
			if (checknode->right != nullptr && lastvisited != checknode->right)
			{
				current = checknode->right;
			}
			else
			{
				result.checksize(checknode->id);
				recordVisit(log, checknode);
				lastvisited = s.pop();
			}
		}
	}
}

void TreeNode::levelorder(TreeNode* root, Nodearray& result, EventLog* log)
{
	if (root == nullptr)
	{
		return;
	}

	Queue q;
	q.enqueue(root);
	TreeNode* current = nullptr;
	while (!q.isEmpty())
	{
		current = q.dequeue();
		result.checksize(current->id);
		recordVisit(log, current);

		if (current->left != nullptr)
		{
			q.enqueue(current->left);
		}
		if (current->right != nullptr)
		{
			q.enqueue(current->right);
		}
	}
}

static void getLevelRecursiveHelper(TreeNode* node, int level, Nodearray& result, EventLog* log)
{
	if (node == nullptr)
	{
		return;
	}
	if (level == 1)
	{
		result.checksize(node->id);
		recordVisit(log, node);
	}
	else if (level > 1)
	{
		getLevelRecursiveHelper(node->left, level - 1, result, log);
		getLevelRecursiveHelper(node->right, level - 1, result, log);
	}
}

void TreeNode::levelorder_recursive(TreeNode* root, Nodearray& result, EventLog* log)
{
	int h = height(root);
	for (int i = 1; i <= h; i++)
	{
		getLevelRecursiveHelper(root, i, result, log);
	}
}

int TreeNode::height(TreeNode* node)
{
	if (node == nullptr)
	{
		return 0;
	}
	Queue q;
	q.enqueue(node);
	int h = 0;
	while (!q.isEmpty())
	{
		int levelSize = q.count;
		h++;
		for (int i = 0; i < levelSize; i++)
		{
			TreeNode* cur = q.dequeue();
			if (cur->left != nullptr) q.enqueue(cur->left);
			if (cur->right != nullptr) q.enqueue(cur->right);
		}
	}
	return h;
}

static int diameterHelper(TreeNode* node, int& outHeight)
{
	if (node == nullptr)
	{
		outHeight = 0;
		return 0;
	}
	int lh = 0;
	int rh = 0;
	int ld = diameterHelper(node->left, lh);
	int rd = diameterHelper(node->right, rh);
	outHeight = (lh > rh ? lh : rh) + 1;
	int throughRoot = lh + rh + 1;
	int bestChild = (ld > rd) ? ld : rd;
	return (throughRoot > bestChild) ? throughRoot : bestChild;
}

int TreeNode::diameter(TreeNode* node)
{
	int h = 0;
	return diameterHelper(node, h);
}

void TreeNode::mirror(TreeNode* root, EventLog* log)
{
	if (root == nullptr)
	{
		return;
	}

	if (root->left != nullptr || root->right != nullptr)
	{
		TreeNode* temp = root->left;
		root->left = root->right;
		root->right = temp;

		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_SWAP_VALUE;
			ev.nodeId = root->left ? root->left->id : 0;
			ev.otherNodeId = root->right ? root->right->id : 0;
			ev.parentId = root->id;
			ev.key = root->key;
			ev.oldValue = root->left ? root->left->key : 0;
			ev.newValue = root->right ? root->right->key : 0;
			log->add(ev);
		}
	}

	mirror(root->left, log);
	mirror(root->right, log);
}

bool TreeNode::isSameTree(TreeNode* a, TreeNode* b)
{
	if (a == nullptr && b == nullptr)
	{
		return true;
	}

	if (a == nullptr || b == nullptr)
	{
		return false;
	}

	if (a->key != b->key)
	{
		return false;
	}

	return isSameTree(a->left, b->left) && isSameTree(a->right, b->right);
}

bool TreeNode::isSymmetric(TreeNode* root)
{
	if (root == nullptr)
	{
		return true;
	}
	return isSymmetric(root->left, root->right);
}

bool TreeNode::isSymmetric(TreeNode* a, TreeNode* b)
{
	if (a == nullptr && b == nullptr)
	{
		return true;
	}

	if (a == nullptr || b == nullptr)
	{
		return false;
	}

	if (a->key != b->key)
	{
		return false;
	}

	return isSymmetric(a->left, b->right) && isSymmetric(a->right, b->left);
}

void deleteTree(TreeNode* root)
{
	if (root == nullptr)
	{
		return;
	}
	Stack s;
	s.push(root);
	while (!s.isEmpty())
	{
		TreeNode* cur = s.pop();
		if (cur->left != nullptr) s.push(cur->left);
		if (cur->right != nullptr) s.push(cur->right);
		delete cur;
	}
}
