#pragma once
#include <cstdlib>
#include <fstream>
#include <string>
#include "core/bst.h"

const int NONE = -1;
const int LL = 1;
const int RR = 2;
const int LR = 3;
const int RL = 4;

class AVLNode : public TreeNode
{
public:
	int height;
	int size;

	AVLNode(int newId, int newKey) : TreeNode(newId, newKey)
	{
		height = 1;
		size = 1;
	}

	AVLNode* leftAVL() const { return static_cast<AVLNode*>(left); }
	AVLNode* rightAVL() const { return static_cast<AVLNode*>(right); }
	AVLNode* parentAVL() const { return static_cast<AVLNode*>(parent); }
};

class AVLTree : public BST
{
	int lastRotation;
	int rotationCount;

public:
	AVLTree();
	AVLTree(const AVLTree&) = delete;
	AVLTree& operator=(const AVLTree&) = delete;
	~AVLTree() override;

	AVLNode* insertNode(AVLNode* node, int key);
	bool insert(int key) override;
	void destroyTree(AVLNode* node);
	AVLNode* getRoot() const override;
	int getHeight() const override;
	int getHeight(const AVLNode* node) const;
	int getSize(const AVLNode* node) const;
	int balanceFactor(const AVLNode* node) const;
	AVLNode* rotateRight(AVLNode* node);
	AVLNode* rotateLeft(AVLNode* node);
	int maxOf(int a, int b) const;
	int getLastRotation() const;
	int getRotationCount() const;
	std::string rotationName(int code) const;
	AVLNode* rebalance(AVLNode* node);
	AVLNode* findMin() override;
	AVLNode* findMin(AVLNode* node);
	bool remove(int key) override;
	AVLNode* deleteNode(AVLNode* node, int key);
	bool isBalanced();
	bool isValid() override;
	bool isBalancedNode(AVLNode* node);
	bool checkNode(AVLNode* node, AVLNode* low, AVLNode* high);
	bool checkNodeStructure(AVLNode* node, AVLNode* low, AVLNode* high);
	AVLNode* kth(int k);
	int rank(int key);
	int countInRange(int low, int high);
	AVLNode* search(int key) override;
	AVLNode* findNodeById(int targetId) override;
	AVLNode* findNodeById(int targetId) const;
	bool insertUnbalanced(int key);
	bool rotateAtNode(int pivotId, bool leftRotation);
	bool validateSizes();
	void clear() override;
	void writePreorder(std::fstream& file) const;
	bool readPreorder(std::fstream& file);
	bool serializeToBuffer(char* buffer, int capacity, int& length) const override;
	bool restoreFromBuffer(const char* buffer) override;
	bool restoreFromBufferUnchecked(const char* buffer);

private:
	int getNodeId(const AVLNode* node) const;
	void updateNode(AVLNode* node);
	AVLNode* walkMin(AVLNode* node);
	AVLNode* unlinkMin(AVLNode* node, int parentId, int side);
	AVLNode* findById(AVLNode* node, int targetId) const;
	AVLNode* insertHelper(AVLNode* node, int key, int parentId, int side, bool autoBalance);
	bool insertKey(int key, bool autoBalance);
	AVLNode* deleteHelper(AVLNode* node, int key, int parentId, int side);
	AVLNode* rotateNode(AVLNode* node, int pivotId, bool leftRotation, bool& rotated);
	bool checkSizes(AVLNode* node);
	int countRank(int key, bool includeEqual);
	AVLNode* readNode(std::fstream& file, bool& success);
	AVLNode* parseNode(const char* buffer, int& position, bool& success);
	bool writeNodeBuf(AVLNode* node, char* buffer, int capacity, int& length) const;
	void skipSpaces(const char* buffer, int& position) const;
	bool putChar(char* buffer, int capacity, int& length, char value) const;
	bool putInt(char* buffer, int capacity, int& length, int value) const;
	bool finishLoad(AVLNode* newRoot, AVLNode* oldRoot, int oldNextId, bool success, bool wasRecording, bool requireBalanced = true);
};
