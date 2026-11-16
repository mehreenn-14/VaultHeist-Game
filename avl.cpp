#include "avl.h"
#include<iostream>
using namespace std;

AVLTree::AVLTree()
{
	root = nullptr;
	nextId = 1;
	lastRotation = NONE;
	rotationCount = 0;
}

void AVLTree::destroyTree(AVLNode* node)
{
	if (node == nullptr)
		return;
	destroyTree(node->left);
	destroyTree(node->right);
	delete node;
}

int AVLTree::getNextId()
{
	return nextId++;
}

int AVLTree::getHeight(AVLNode* node)
{
	if (node == nullptr)
		return 0;
	return node->height;
}

int AVLTree::getSize(AVLNode* node)
{
	if (node == nullptr)
		return 0;
	return node->size;
}

int AVLTree::getBalanceFactor(AVLNode* node)
{
	if (node == nullptr)
		return 0;
	return getHeight(node->left) - getHeight(node->right);
}

int AVLTree::maxOf(int a, int b)
{
	if (a > b)
	{
		return a;
	}
	return b;
}

AVLNode* AVLTree::rotateLeft(AVLNode* z)
{
	AVLNode* y = z->right;
	AVLNode* T2 = y->left;

	y->left = z;
	z->right = T2;

	z->height = 1 + maxOf(getHeight(z->left), getHeight(z->right));
	z->size = 1 + getSize(z->left) + getSize(z->right);

	y->height = 1 + maxOf(getHeight(y->left), getHeight(y->right));
	y->size = 1 + getSize(y->left) + getSize(y->right);

	return y;
}

AVLNode* AVLTree::rotateRight(AVLNode* z)
{
	AVLNode* y = z->left;
	AVLNode* T2 = y->right;

	y->right = z;
	z->left = T2;

	z->height = 1 + maxOf(getHeight(z->left), getHeight(z->right));
	z->size = 1 + getSize(z->left) + getSize(z->right);

	y->height = 1 + maxOf(getHeight(y->left), getHeight(y->right));
	y->size = 1 + getSize(y->left) + getSize(y->right);

	return y;
}

int AVLTree::getLastRotation()
{
	return lastRotation;
}

int AVLTree::getRotationCount()
{
	return rotationCount;
}

string AVLTree::rotationName(int code)
{
	switch (code)
	{
	case LL:
		return "LL";
	case RR:
		return "RR";
	case LR:
		return "LR";
	case RL:
		return "RL";
	default:
		return "NONE";
	}
}

AVLNode* AVLTree::rebalance(AVLNode* node)
{
	node->height = 1 + maxOf(getHeight(node->left), getHeight(node->right));
	node->size = 1 + getSize(node->left) + getSize(node->right);

	int balance = getBalanceFactor(node);

	if (balance > 1)
	{
		if (getBalanceFactor(node->left) < 0)
		{
			node->left = rotateLeft(node->left);
			lastRotation = LR;
		}
		else
		{
			lastRotation = LL;
		}
		node = rotateRight(node);
		rotationCount++;
	}
	else if (balance < -1)
	{
		if (getBalanceFactor(node->right) > 0)
		{
			node->right = rotateRight(node->right);
			lastRotation = RL;
		}
		else
		{
			lastRotation = RR;
		}
		node = rotateLeft(node);
		rotationCount++;
	}

	return node;
}

AVLNode* AVLTree::findMin(AVLNode* node)
{
	if (node == NULL)
	{
		return NULL;
	}
	while (node->left != NULL)
	{
		node = node->left;
	}
	return node;
}

AVLNode* AVLTree::deleteNode(AVLNode* node, int key)
{
	if (node == NULL)
	{
		return NULL;
	}

	if (key < node->key)
	{
		node->left = deleteNode(node->left, key);
	}
	else if (key > node->key)
	{
		node->right = deleteNode(node->right, key);
	}
	else
	{
		if (node->left == NULL || node->right == NULL)
		{
			AVLNode* child = node->left;
			if (child == NULL)
			{
				child = node->right;
			}
			delete node;
			return child;
		}

		AVLNode* successor = findMin(node->right);
		node->key = successor->key;
		node->right = deleteNode(node->right, successor->key);
	}

	return rebalance(node);
}
AVLNode* AVLTree::getRoot()
{
	return root;
}

void AVLTree::remove(int key)
{
	lastRotation = NONE;
	root = deleteNode(root, key);
}

AVLTree::~AVLTree()
{
	destroyTree(root);
}

AVLNode* AVLTree::insertNode(AVLNode* node, int key)
{
	if (node == nullptr)
	{
		return new AVLNode(getNextId(), key);
	}

	if (key < node->key)
	{
		node->left = insertNode(node->left, key);
	}
	else if (key > node->key)
	{
		node->right = insertNode(node->right, key);
	}
	else
	{
		return node;
	}

	return rebalance(node);
}

void AVLTree::insert(int key)
{
	lastRotation = NONE;
	root = insertNode(root, key);
}