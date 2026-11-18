#pragma once
#include <cstdlib>
#include <fstream>
#include <string>
#include "EventLog.h"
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

	AVLNode(int newId, int newKey)
	{
		id = newId;
		key = newKey;
		height = 1;
		size = 1;
		left = nullptr;
		right = nullptr;
	}

};


class AVLTree
{
	AVLNode* root;
	int nextId;
	int lastRotation;
	int rotationCount;
	int stepCount;
	int comparisonCount;
	bool insertedFlag;
	bool removedFlag;
	EventLog eventLog;

public:
	AVLTree();
	AVLTree(const AVLTree&) = delete;
	AVLTree& operator=(const AVLTree&) = delete;
	int getNextId();
	AVLNode* insertNode(AVLNode* node, int key);
	bool insert(int key);
	void destroyTree(AVLNode* node);
	AVLNode* getRoot() const;
	int getHeight(const AVLNode* node) const;
	int getSize(const AVLNode* node) const;
	int getBalanceFactor(const AVLNode* node) const;
	AVLNode* rotateRight(AVLNode* node);
	AVLNode* rotateLeft(AVLNode* node);
	int maxOf(int a, int b) const;
	int getLastRotation() const;
	int getRotationCount() const;
	string rotationName(int code) const;
	AVLNode* rebalance(AVLNode* node);
	AVLNode* findMin(AVLNode* node);
	bool remove(int key);
	AVLNode* deleteNode(AVLNode* node, int key);
	bool isBalanced();
	bool isValid();
	bool isBalancedNode(AVLNode* node);
	bool checkNode(AVLNode* node, AVLNode* low, AVLNode* high);
	AVLNode* kth(int k);
	int rank(int key);
	int countInRange(int low, int high);
	AVLNode* search(int key);
	AVLNode* findNodeById(int targetId);
	bool insertUnbalanced(int key);
	bool rotateAtNode(int pivotId, bool leftRotation);
	bool validateSizes();
	void clear();
	int getStepCount() const;
	int getComparisonCount() const;
	void resetStepCount();
	void setEventRecording(bool enabled);
	EventLog& getEventLog();
	void writePreorder(fstream& file) const;
	bool readPreorder(fstream& file);
	bool serializeToBuffer(char* buffer, int capacity, int& length) const;
	bool restoreFromBuffer(const char* buffer);
	~AVLTree();

private:
	AVLNode* findMinNode(AVLNode* node);
	AVLNode* findMinInternal(AVLNode* node);
	AVLNode* deleteMinUnlink(AVLNode* node, int parentId, int side);
	AVLNode* findNodeByIdRecursive(AVLNode* node, int targetId);
	AVLNode* insertUnbalancedRecursive(AVLNode* node, int key, int parentId, int side);
	AVLNode* rotateAtNodeRecursive(AVLNode* node, int pivotId, bool leftRotation, bool& rotated);
	bool validateSizesNode(AVLNode* node);
	AVLNode* insertRecursive(AVLNode* node, int key, int parentId, int side);
	AVLNode* deleteRecursive(AVLNode* node, int key, int parentId, int side);
	AVLNode* readPreorderNode(fstream& file, bool& success);
	AVLNode* readBufferNode(const char* buffer, int& position, bool& success);
	bool writeBufferNode(AVLNode* node, char* buffer, int capacity, int& length) const;
	bool appendBufferCharacter(char* buffer, int capacity, int& length, char value) const;
	bool appendBufferInteger(char* buffer, int capacity, int& length, int value) const;
	int rankInternal(int key);
	int rankLessThanInternal(int key);
	int rankLessThan(int key);
	void logEvent(int type, int nodeId = 0, int otherNodeId = 0, int parentId = 0,
		int side = EVENT_SIDE_ROOT, int key = 0, int result = 0,
		int oldValue = 0, int newValue = 0, int rotation = 0, int mode = 0);
	void recordVisit(int nodeId);
	void recordCompare(int nodeId, int key, int result);
};