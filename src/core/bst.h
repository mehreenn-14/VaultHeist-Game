#pragma once 
#include "core/nodearray.h"
#include "core/TreeNode.h"
#include "core/EventLog.h"

TreeNode* insertNode(TreeNode* root, int id, int value, EventLog* log = nullptr, int parentId = 0, int side = EVENT_SIDE_ROOT);
TreeNode* searchNode(TreeNode* root, int value, EventLog* log = nullptr);
TreeNode* findMinNode(TreeNode* root, EventLog* log = nullptr);
TreeNode* findMaxNode(TreeNode* root, EventLog* log = nullptr);
TreeNode* deleteNode(TreeNode* root, int value, EventLog* log = nullptr, int parentId = 0, int side = EVENT_SIDE_ROOT);
TreeNode* successor(TreeNode* root, int targetkey, EventLog* log = nullptr);
TreeNode* predecessor(TreeNode* root, int targetkey, EventLog* log = nullptr);
void rangeQuery(TreeNode* root, int lo, int hi, Nodearray& result, EventLog* log = nullptr);
TreeNode* kthHelper(TreeNode* root, int k, int& count, EventLog* log = nullptr);
TreeNode* kthSmallest(TreeNode* root, int k, EventLog* log = nullptr);
TreeNode* lcaBST(TreeNode* root, int a, int b, EventLog* log = nullptr);

class BST
{
protected:
	TreeNode* root;
	int nextId;
	int stepCount;
	int comparisonCount;
	bool insertedFlag;
	bool removedFlag;
	EventLog eventLog;

private:
	void destroyTree(TreeNode* node);
	TreeNode* insertRecursive(TreeNode* node, int key, int parentId, int side);
	TreeNode* deleteRecursive(TreeNode* node, int key, int parentId, int side);
	TreeNode* findMinInternal(TreeNode* node);
	TreeNode* deleteMinUnlink(TreeNode* node, int parentId, int side);
	TreeNode* findNodeByIdRecursive(TreeNode* node, int targetId);
	int countNodesInternal(TreeNode* node) const;

	bool writeBufferNode(TreeNode* node, char* buffer, int capacity, int& length) const;
	bool appendBufferCharacter(char* buffer, int capacity, int& length, char value) const;
	bool appendBufferInteger(char* buffer, int capacity, int& length, int value) const;
	TreeNode* readBufferNode(const char* buffer, int& position, bool& success);

public:
	BST();
	virtual ~BST();
	BST(const BST&) = delete;
	BST& operator=(const BST&) = delete;

	virtual TreeNode* getRoot() const;
	void setRoot(TreeNode* newRoot);
	int getNextId();
	virtual void clear();

	virtual bool insert(int key);
	virtual TreeNode* search(int key);
	virtual bool remove(int key);
	virtual TreeNode* findMin();
	TreeNode* findMax();
	TreeNode* successor(int key);
	TreeNode* predecessor(int key);
	void rangeQuery(int lo, int hi, Nodearray& result);
	TreeNode* kthSmallest(int k);
	TreeNode* lca(int a, int b);
	int countNodes() const;
	virtual int getHeight() const;
	virtual TreeNode* findNodeById(int targetId);
	virtual bool isValid();

	int getStepCount() const;
	int getComparisonCount() const;
	void resetStepCount();
	void setEventRecording(bool enabled);
	EventLog& getEventLog();

	void recordVisit(int nodeId);
	void recordCompare(int nodeId, int key, int result);
	void logEvent(int type, int nodeId = 0, int otherNodeId = 0, int parentId = 0,
		int side = EVENT_SIDE_ROOT, int key = 0, int result = 0,
		int oldValue = 0, int newValue = 0, int rotation = 0, int mode = 0);

	virtual bool serializeToBuffer(char* buffer, int capacity, int& length) const;
	virtual bool restoreFromBuffer(const char* buffer);
};
