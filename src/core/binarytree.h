#pragma once 
#include "core/nodearray.h"
#include "core/TreeNode.h"
#include "core/EventLog.h"

TreeNode* buildPreIn(Nodearray& pre, Nodearray& in, EventLog* log = nullptr, int parentId = 0, int side = EVENT_SIDE_ROOT);
TreeNode* buildPostIn(Nodearray& post, Nodearray& in, EventLog* log = nullptr, int parentId = 0, int side = EVENT_SIDE_ROOT);
TreeNode* lcaById(TreeNode* root, int idA, int idB, EventLog* log = nullptr);
TreeNode* lcaByKey(TreeNode* root, int keyA, int keyB, EventLog* log = nullptr);
TreeNode* lca(TreeNode* root, int a, int b, EventLog* log = nullptr);
Nodearray pathTo(TreeNode* node, EventLog* log = nullptr);

class BinaryTree
{
private:
	TreeNode* root;
	int nextId;
	int stepCount;
	EventLog eventLog;

	void destroyTree(TreeNode* node);
	TreeNode* findNodeByIdRecursive(TreeNode* node, int targetId);
	bool writeBufferNode(TreeNode* node, char* buffer, int capacity, int& length) const;
	bool appendBufferCharacter(char* buffer, int capacity, int& length, char value) const;
	bool appendBufferInteger(char* buffer, int capacity, int& length, int value) const;
	TreeNode* readBufferNode(const char* buffer, int& position, bool& success);

public:
	BinaryTree();
	~BinaryTree();
	BinaryTree(const BinaryTree&) = delete;
	BinaryTree& operator=(const BinaryTree&) = delete;

	TreeNode* getRoot() const;
	void setRoot(TreeNode* newRoot);
	int getNextId();
	void clear();

	bool buildFromPreIn(Nodearray& pre, Nodearray& in);
	bool buildFromPostIn(Nodearray& post, Nodearray& in);
	TreeNode* findLCA(int a, int b);
	TreeNode* findLCAById(int idA, int idB);
	TreeNode* findLCAByKey(int keyA, int keyB);
	Nodearray getPathTo(int targetId);
	void mirrorTree();
	bool isValid() const;

	void getPreorder(Nodearray& result, bool recursive = true);
	void getInorder(Nodearray& result, bool recursive = true);
	void getPostorder(Nodearray& result, bool recursive = true);
	void getLevelorder(Nodearray& result, bool recursive = true);

	int getHeight() const;
	int getDiameter() const;
	bool isSymmetric() const;
	int countNodes() const;

	TreeNode* findNodeById(int targetId);

	int getStepCount() const;
	void resetStepCount();
	void setEventRecording(bool enabled);
	EventLog& getEventLog();

	void recordVisit(int nodeId);
	void logEvent(int type, int nodeId = 0, int otherNodeId = 0, int parentId = 0,
		int side = EVENT_SIDE_ROOT, int key = 0, int result = 0,
		int oldValue = 0, int newValue = 0, int rotation = 0, int mode = 0);

	bool serializeToBuffer(char* buffer, int capacity, int& length) const;
	bool restoreFromBuffer(const char* buffer);
};
