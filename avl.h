#pragma once
#include <cstdlib>
#include <string>
using namespace std;

const int NONE = -1;
const int LL = 1;
const int RR = 2;
const int LR = 3;
const int RL = 4;
class AVLNode 
{
public:
	int id;
	int key;
	int height;
	int size;
	AVLNode* left;
	AVLNode* right;

	AVLNode(int id, int key)
	{
		this->id = id;
		this->key = key;
		this->height = 1;
		this->size = 1;
		this->left = nullptr;
		this->right = nullptr;
	}

};


class AVLTree
{
	AVLNode* root;
	int nextId;
	int lastRotation;
	int rotationCount;

public:
	AVLTree();
	int getNextId();
	AVLNode* insertNode(AVLNode* node, int key);
	void insert(int key);
	void destroyTree(AVLNode* node);
	AVLNode* getRoot();
	int getHeight(AVLNode* node);
	int getSize(AVLNode* node);
	int getBalanceFactor(AVLNode* node);
	AVLNode* rotateRight(AVLNode* node);
	AVLNode* rotateLeft(AVLNode* node);
	int maxOf(int a, int b);
	int getLastRotation();
	int getRotationCount();
	string rotationName(int code);
	AVLNode* rebalance(AVLNode* node);
	AVLNode* findMin(AVLNode* node);
	void remove(int key);
	AVLNode* deleteNode(AVLNode* node, int key);
	bool isBalanced();
	bool isValid();
	~AVLTree();
};