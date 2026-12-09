#include "core/bst.h"
#include "core/stack.h"
#include <iostream>
using namespace std;


TreeNode* insertNode(TreeNode* root, int id, int value, EventLog* log, int parentId, int side)
{
	if (root == nullptr)
	{
		TreeNode* newNode = new TreeNode(id, value);
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_INSERT;
			ev.nodeId = newNode->id;
			ev.parentId = parentId;
			ev.side = side;
			ev.key = value;
			log->add(ev);
		}
		return newNode;
	}

	if (log != nullptr)
	{
		AVLTreeEvent ev;
		ev.type = EVENT_VISIT;
		ev.nodeId = root->id;
		ev.key = root->key;
		log->add(ev);
	}

	if (value == root->key)
	{
		if (log != nullptr)
		{
			AVLTreeEvent evComp;
			evComp.type = EVENT_COMPARE;
			evComp.nodeId = root->id;
			evComp.key = value;
			evComp.result = 0;
			log->add(evComp);

			AVLTreeEvent evDup;
			evDup.type = EVENT_DUPLICATE;
			evDup.nodeId = root->id;
			evDup.parentId = parentId;
			evDup.side = side;
			evDup.key = value;
			log->add(evDup);
		}
		return root;
	}

	if (value < root->key)
	{
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_COMPARE;
			ev.nodeId = root->id;
			ev.key = value;
			ev.result = -1;
			log->add(ev);
		}
		root->left = insertNode(root->left, id, value, log, root->id, EVENT_SIDE_LEFT);
		root->left->parent = root;
	}
	else if (value > root->key)
	{
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_COMPARE;
			ev.nodeId = root->id;
			ev.key = value;
			ev.result = 1;
			log->add(ev);
		}
		root->right = insertNode(root->right, id, value, log, root->id, EVENT_SIDE_RIGHT);
		root->right->parent = root;
	}

	return root;
}

TreeNode* searchNode(TreeNode* root, int value, EventLog* log)
{
	if (root == nullptr)
	{
		return nullptr;
	}

	if (log != nullptr)
	{
		AVLTreeEvent ev;
		ev.type = EVENT_VISIT;
		ev.nodeId = root->id;
		ev.key = root->key;
		log->add(ev);
	}

	if (root->key == value)
	{
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_COMPARE;
			ev.nodeId = root->id;
			ev.key = value;
			ev.result = 0;
			log->add(ev);
		}
		return root;
	}

	if (value < root->key)
	{
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_COMPARE;
			ev.nodeId = root->id;
			ev.key = value;
			ev.result = -1;
			log->add(ev);
		}
		return searchNode(root->left, value, log);
	}
	else
	{
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_COMPARE;
			ev.nodeId = root->id;
			ev.key = value;
			ev.result = 1;
			log->add(ev);
		}
		return searchNode(root->right, value, log);
	}
}

TreeNode* findMinNode(TreeNode* root, EventLog* log)
{
	if (root == nullptr)
	{
		return nullptr;
	}
	TreeNode* current = root;
	while (current && current->left != nullptr)
	{
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_VISIT;
			ev.nodeId = current->id;
			ev.key = current->key;
			log->add(ev);
		}
		current = current->left;
	}
	if (log != nullptr && current != nullptr)
	{
		AVLTreeEvent ev;
		ev.type = EVENT_VISIT;
		ev.nodeId = current->id;
		ev.key = current->key;
		log->add(ev);
	}
	return current;
}

TreeNode* findMaxNode(TreeNode* root, EventLog* log)
{
	if (root == nullptr)
	{
		return nullptr;
	}
	TreeNode* current = root;
	while (current && current->right != nullptr)
	{
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_VISIT;
			ev.nodeId = current->id;
			ev.key = current->key;
			log->add(ev);
		}
		current = current->right;
	}
	if (log != nullptr && current != nullptr)
	{
		AVLTreeEvent ev;
		ev.type = EVENT_VISIT;
		ev.nodeId = current->id;
		ev.key = current->key;
		log->add(ev);
	}
	return current;
}

TreeNode* deleteNode(TreeNode* root, int value, EventLog* log, int parentId, int side)
{
	if (root == nullptr)
	{
		return root;
	}

	if (log != nullptr)
	{
		AVLTreeEvent ev;
		ev.type = EVENT_VISIT;
		ev.nodeId = root->id;
		ev.key = root->key;
		log->add(ev);
	}

	if (value < root->key)
	{
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_COMPARE;
			ev.nodeId = root->id;
			ev.key = value;
			ev.result = -1;
			log->add(ev);
		}
		root->left = deleteNode(root->left, value, log, root->id, EVENT_SIDE_LEFT);
		if (root->left != nullptr)
		{
			root->left->parent = root;
		}
	}
	else if (value > root->key)
	{
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_COMPARE;
			ev.nodeId = root->id;
			ev.key = value;
			ev.result = 1;
			log->add(ev);
		}
		root->right = deleteNode(root->right, value, log, root->id, EVENT_SIDE_RIGHT);
		if (root->right != nullptr)
		{
			root->right->parent = root;
		}
	}
	else
	{
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_COMPARE;
			ev.nodeId = root->id;
			ev.key = value;
			ev.result = 0;
			log->add(ev);
		}

		// Leaf node
		if (root->left == nullptr && root->right == nullptr)
		{
			if (log != nullptr)
			{
				AVLTreeEvent ev;
				ev.type = EVENT_UNLINK;
				ev.nodeId = root->id;
				ev.otherNodeId = 0;
				ev.parentId = parentId;
				ev.side = side;
				ev.key = root->key;
				log->add(ev);
			}
			delete root;
			return nullptr;
		}
		// Only right child
		else if (root->left == nullptr)
		{
			TreeNode* temp = root->right;
			temp->parent = root->parent;
			if (log != nullptr)
			{
				AVLTreeEvent ev;
				ev.type = EVENT_UNLINK;
				ev.nodeId = root->id;
				ev.otherNodeId = temp->id;
				ev.parentId = parentId;
				ev.side = side;
				ev.key = root->key;
				log->add(ev);
			}
			delete root;
			return temp;
		}
		// Only left child
		else if (root->right == nullptr)
		{
			TreeNode* temp = root->left;
			temp->parent = root->parent;
			if (log != nullptr)
			{
				AVLTreeEvent ev;
				ev.type = EVENT_UNLINK;
				ev.nodeId = root->id;
				ev.otherNodeId = temp->id;
				ev.parentId = parentId;
				ev.side = side;
				ev.key = root->key;
				log->add(ev);
			}
			delete root;
			return temp;
		}
		// Two children: find inorder successor
		else
		{
			TreeNode* temp = findMinNode(root->right, nullptr);
			if (log != nullptr)
			{
				AVLTreeEvent ev;
				ev.type = EVENT_SWAP_VALUE;
				ev.nodeId = root->id;
				ev.otherNodeId = temp->id;
				ev.oldValue = root->key;
				ev.newValue = temp->key;
				log->add(ev);
			}
			root->key = temp->key;
			root->right = deleteNode(root->right, temp->key, log, root->id, EVENT_SIDE_RIGHT);
			if (root->right != nullptr)
			{
				root->right->parent = root;
			}
		}
	}
	return root;
}

TreeNode* successor(TreeNode* root, int targetkey, EventLog* log)
{
	if (root == nullptr)
	{
		return nullptr;
	}
	TreeNode* current = root;
	TreeNode* s = nullptr;

	while (current != nullptr)
	{
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_VISIT;
			ev.nodeId = current->id;
			ev.key = current->key;
			log->add(ev);
		}

		if (current->key > targetkey)
		{
			if (log != nullptr)
			{
				AVLTreeEvent ev;
				ev.type = EVENT_COMPARE;
				ev.nodeId = current->id;
				ev.key = targetkey;
				ev.result = -1;
				log->add(ev);
			}
			s = current;
			current = current->left;
		}
		else
		{
			if (log != nullptr)
			{
				AVLTreeEvent ev;
				ev.type = EVENT_COMPARE;
				ev.nodeId = current->id;
				ev.key = targetkey;
				ev.result = (current->key == targetkey) ? 0 : 1;
				log->add(ev);
			}
			current = current->right;
		}
	}
	return s;
}

TreeNode* predecessor(TreeNode* root, int targetkey, EventLog* log)
{
	if (root == nullptr)
	{
		return nullptr;
	}
	TreeNode* current = root;
	TreeNode* p = nullptr;

	while (current != nullptr)
	{
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_VISIT;
			ev.nodeId = current->id;
			ev.key = current->key;
			log->add(ev);
		}

		if (current->key < targetkey)
		{
			if (log != nullptr)
			{
				AVLTreeEvent ev;
				ev.type = EVENT_COMPARE;
				ev.nodeId = current->id;
				ev.key = targetkey;
				ev.result = 1;
				log->add(ev);
			}
			p = current;
			current = current->right;
		}
		else
		{
			if (log != nullptr)
			{
				AVLTreeEvent ev;
				ev.type = EVENT_COMPARE;
				ev.nodeId = current->id;
				ev.key = targetkey;
				ev.result = (current->key == targetkey) ? 0 : -1;
				log->add(ev);
			}
			current = current->left;
		}
	}
	return p;
}

static void emitSubtreeHighlight(TreeNode* node, int mode, EventLog* log)
{
	if (node == nullptr || log == nullptr) return;
	Stack s;
	s.push(node);
	while (!s.isEmpty())
	{
		TreeNode* cur = s.pop();
		AVLTreeEvent ev;
		ev.type = EVENT_HIGHLIGHT_SUBTREE;
		ev.nodeId = cur->id;
		ev.key = cur->key;
		ev.mode = mode;
		log->add(ev);
		if (cur->right != nullptr) s.push(cur->right);
		if (cur->left != nullptr) s.push(cur->left);
	}
}

void rangeQuery(TreeNode* root, int lo, int hi, Nodearray& result, EventLog* log)
{
	if (root == nullptr || lo > hi)
	{
		return;
	}

	if (log != nullptr)
	{
		AVLTreeEvent ev;
		ev.type = EVENT_VISIT;
		ev.nodeId = root->id;
		ev.key = root->key;
		log->add(ev);
	}

	if (root->key > lo)
	{
		rangeQuery(root->left, lo, hi, result, log);
	}
	else if (root->left != nullptr)
	{
		emitSubtreeHighlight(root->left, HIGHLIGHT_SKIPPED, log);
	}

	if (root->key >= lo && root->key <= hi)
	{
		result.checksize(root->id);
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_HIGHLIGHT_SUBTREE;
			ev.nodeId = root->id;
			ev.key = root->key;
			ev.mode = HIGHLIGHT_RESULT;
			log->add(ev);
		}
	}

	if (root->key < hi)
	{
		rangeQuery(root->right, lo, hi, result, log);
	}
	else if (root->right != nullptr)
	{
		emitSubtreeHighlight(root->right, HIGHLIGHT_SKIPPED, log);
	}
}

TreeNode* kthHelper(TreeNode* root, int k, int& count, EventLog* log)
{
	if (root == nullptr)
	{
		return nullptr;
	}

	TreeNode* leftResult = kthHelper(root->left, k, count, log);
	if (leftResult != nullptr)
	{
		return leftResult;
	}

	if (log != nullptr)
	{
		AVLTreeEvent ev;
		ev.type = EVENT_VISIT;
		ev.nodeId = root->id;
		ev.key = root->key;
		log->add(ev);
	}

	count = count + 1;
	if (count == k)
	{
		return root;
	}

	return kthHelper(root->right, k, count, log);
}

TreeNode* kthSmallest(TreeNode* root, int k, EventLog* log)
{
	if (root == nullptr || k <= 0)
	{
		return nullptr;
	}
	Stack s;
	TreeNode* cur = root;
	int count = 0;
	while (cur != nullptr || !s.isEmpty())
	{
		while (cur != nullptr)
		{
			s.push(cur);
			cur = cur->left;
		}
		cur = s.pop();
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_VISIT;
			ev.nodeId = cur->id;
			ev.key = cur->key;
			log->add(ev);
		}
		count++;
		if (count == k)
		{
			return cur;
		}
		cur = cur->right;
	}
	return nullptr;
}

TreeNode* lcaBST(TreeNode* root, int a, int b, EventLog* log)
{
	if (searchNode(root, a) == nullptr || searchNode(root, b) == nullptr)
	{
		return nullptr;
	}

	TreeNode* current = root;
	while (current != nullptr)
	{
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_VISIT;
			ev.nodeId = current->id;
			ev.key = current->key;
			log->add(ev);
		}

		if (a < current->key && b < current->key)
		{
			if (log != nullptr)
			{
				AVLTreeEvent ev;
				ev.type = EVENT_COMPARE;
				ev.nodeId = current->id;
				ev.key = a;
				ev.result = -1;
				log->add(ev);
			}
			current = current->left;
		}
		else if (a > current->key && b > current->key)
		{
			if (log != nullptr)
			{
				AVLTreeEvent ev;
				ev.type = EVENT_COMPARE;
				ev.nodeId = current->id;
				ev.key = a;
				ev.result = 1;
				log->add(ev);
			}
			current = current->right;
		}
		else
		{
			return current;
		}
	}
	return nullptr;
}

BST::BST()
{
	root = nullptr;
	nextId = 1;
	stepCount = 0;
	comparisonCount = 0;
	insertedFlag = false;
	removedFlag = false;
}

BST::~BST()
{
	destroyTree(root);
}

void BST::destroyTree(TreeNode* node)
{
	deleteTree(node);
}

TreeNode* BST::getRoot() const
{
	return root;
}

void BST::setRoot(TreeNode* newRoot)
{
	if (root != newRoot)
	{
		destroyTree(root);
		root = newRoot;
	}
}

int BST::getNextId()
{
	return nextId++;
}

void BST::clear()
{
	destroyTree(root);
	root = nullptr;
	nextId = 1;
	stepCount = 0;
	comparisonCount = 0;
	insertedFlag = false;
	removedFlag = false;
	eventLog.clear();
}

int BST::countNodesInternal(TreeNode* node) const
{
	return TreeNode::countnodes(node);
}

int BST::countNodes() const
{
	return countNodesInternal(root);
}

int BST::getHeight() const
{
	return TreeNode::height(root);
}

TreeNode* BST::findNodeByIdRecursive(TreeNode* node, int targetId)
{
	if (node == nullptr)
		return nullptr;
	if (node->id == targetId)
		return node;
	TreeNode* leftRes = findNodeByIdRecursive(node->left, targetId);
	if (leftRes != nullptr)
		return leftRes;
	return findNodeByIdRecursive(node->right, targetId);
}

TreeNode* BST::findNodeById(int targetId)
{
	return findNodeByIdRecursive(root, targetId);
}

TreeNode* BST::insertRecursive(TreeNode* node, int key, int parentId, int side)
{
	if (node == nullptr)
	{
		TreeNode* inserted = new TreeNode(getNextId(), key);
		insertedFlag = true;
		logEvent(EVENT_INSERT, inserted->id, 0, parentId, side, key);
		return inserted;
	}

	recordVisit(node->id);

	if (key < node->key)
	{
		recordCompare(node->id, key, -1);
		node->left = insertRecursive(node->left, key, node->id, EVENT_SIDE_LEFT);
		node->left->parent = node;
	}
	else if (key > node->key)
	{
		recordCompare(node->id, key, 1);
		node->right = insertRecursive(node->right, key, node->id, EVENT_SIDE_RIGHT);
		node->right->parent = node;
	}
	else
	{
		recordCompare(node->id, key, 0);
		logEvent(EVENT_DUPLICATE, node->id, 0, parentId, side, key);
		return node;
	}

	return node;
}

bool BST::insert(int key)
{
	eventLog.clear();
	insertedFlag = false;
	if (root == nullptr)
	{
		TreeNode* inserted = new TreeNode(getNextId(), key);
		root = inserted;
		insertedFlag = true;
		logEvent(EVENT_INSERT, inserted->id, 0, 0, EVENT_SIDE_ROOT, key);
		if (eventLog.isRecording())
			logEvent(EVENT_DONE, root->id, 0, 0, EVENT_SIDE_ROOT, key, 1, 0, countNodes());
		return true;
	}

	TreeNode* cur = root;
	TreeNode* parent = nullptr;
	int side = EVENT_SIDE_ROOT;
	while (cur != nullptr)
	{
		recordVisit(cur->id);
		if (key < cur->key)
		{
			recordCompare(cur->id, key, -1);
			parent = cur;
			side = EVENT_SIDE_LEFT;
			cur = cur->left;
		}
		else if (key > cur->key)
		{
			recordCompare(cur->id, key, 1);
			parent = cur;
			side = EVENT_SIDE_RIGHT;
			cur = cur->right;
		}
		else
		{
			recordCompare(cur->id, key, 0);
			logEvent(EVENT_DUPLICATE, cur->id, 0, parent ? parent->id : 0, side, key);
			if (eventLog.isRecording())
				logEvent(EVENT_DONE, root->id, 0, 0, EVENT_SIDE_ROOT, key, 0, 0, countNodes());
			return false;
		}
	}

	TreeNode* inserted = new TreeNode(getNextId(), key);
	inserted->parent = parent;
	if (side == EVENT_SIDE_LEFT)
		parent->left = inserted;
	else
		parent->right = inserted;
	insertedFlag = true;
	logEvent(EVENT_INSERT, inserted->id, 0, parent->id, side, key);
	if (eventLog.isRecording())
		logEvent(EVENT_DONE, root->id, 0, 0, EVENT_SIDE_ROOT, key, 1, 0, countNodes());
	return true;
}

TreeNode* BST::search(int key)
{
	eventLog.clear();
	TreeNode* cur = root;
	while (cur != nullptr)
	{
		recordVisit(cur->id);
		if (key == cur->key)
		{
			recordCompare(cur->id, key, 0);
			if (eventLog.isRecording())
				logEvent(EVENT_DONE, cur->id, 0, 0, EVENT_SIDE_ROOT, key, 1, 0, countNodes());
			return cur;
		}
		if (key < cur->key)
		{
			recordCompare(cur->id, key, -1);
			cur = cur->left;
		}
		else
		{
			recordCompare(cur->id, key, 1);
			cur = cur->right;
		}
	}
	if (eventLog.isRecording())
		logEvent(EVENT_DONE, 0, 0, 0, EVENT_SIDE_ROOT, key, 0, 0, countNodes());
	return nullptr;
}

TreeNode* BST::findMinInternal(TreeNode* node)
{
	if (node == nullptr)
		return nullptr;
	while (node->left != nullptr)
	{
		recordVisit(node->id);
		node = node->left;
	}
	recordVisit(node->id);
	return node;
}

TreeNode* BST::deleteMinUnlink(TreeNode* node, int parentId, int side)
{
	if (node == nullptr)
		return nullptr;

	if (node->left == nullptr)
	{
		TreeNode* rightChild = node->right;
		if (rightChild != nullptr)
			rightChild->parent = node->parent;
		removedFlag = true;
		logEvent(EVENT_UNLINK, node->id, rightChild == nullptr ? 0 : rightChild->id,
			parentId, side, node->key);
		delete node;
		return rightChild;
	}

	node->left = deleteMinUnlink(node->left, node->id, EVENT_SIDE_LEFT);
	if (node->left != nullptr)
		node->left->parent = node;
	return node;
}

TreeNode* BST::deleteRecursive(TreeNode* node, int key, int parentId, int side)
{
	if (node == nullptr)
		return nullptr;

	recordVisit(node->id);

	if (key < node->key)
	{
		recordCompare(node->id, key, -1);
		node->left = deleteRecursive(node->left, key, node->id, EVENT_SIDE_LEFT);
		if (node->left != nullptr)
			node->left->parent = node;
	}
	else if (key > node->key)
	{
		recordCompare(node->id, key, 1);
		node->right = deleteRecursive(node->right, key, node->id, EVENT_SIDE_RIGHT);
		if (node->right != nullptr)
			node->right->parent = node;
	}
	else
	{
		recordCompare(node->id, key, 0);

		if (node->left == nullptr || node->right == nullptr)
		{
			TreeNode* child = (node->left != nullptr) ? node->left : node->right;
			if (child != nullptr)
				child->parent = node->parent;
			removedFlag = true;
			logEvent(EVENT_UNLINK, node->id, child == nullptr ? 0 : child->id,
				parentId, side, node->key);
			delete node;
			return child;
		}

		TreeNode* succ = findMinInternal(node->right);
		logEvent(EVENT_SWAP_VALUE, node->id, succ->id, 0, EVENT_SIDE_ROOT,
			node->key, 0, node->key, succ->key);
		node->key = succ->key;
		node->right = deleteMinUnlink(node->right, node->id, EVENT_SIDE_RIGHT);
		if (node->right != nullptr)
			node->right->parent = node;
	}

	return node;
}

bool BST::remove(int key)
{
	eventLog.clear();
	removedFlag = false;
	root = deleteRecursive(root, key, 0, EVENT_SIDE_ROOT);
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT,
		key, removedFlag ? 1 : 0, 0, countNodes());
	return removedFlag;
}

TreeNode* BST::findMin()
{
	eventLog.clear();
	TreeNode* res = findMinInternal(root);
	logEvent(EVENT_DONE, res == nullptr ? 0 : res->id, 0, 0, EVENT_SIDE_ROOT,
		res == nullptr ? 0 : res->key, res == nullptr ? 0 : 1, 0, countNodes());
	return res;
}

TreeNode* BST::findMax()
{
	eventLog.clear();
	TreeNode* cur = root;
	if (cur != nullptr)
	{
		while (cur->right != nullptr)
		{
			recordVisit(cur->id);
			cur = cur->right;
		}
		recordVisit(cur->id);
	}
	logEvent(EVENT_DONE, cur == nullptr ? 0 : cur->id, 0, 0, EVENT_SIDE_ROOT,
		cur == nullptr ? 0 : cur->key, cur == nullptr ? 0 : 1, 0, countNodes());
	return cur;
}

TreeNode* BST::successor(int key)
{
	eventLog.clear();
	TreeNode* cur = root;
	TreeNode* s = nullptr;
	while (cur != nullptr)
	{
		recordVisit(cur->id);
		if (cur->key > key)
		{
			recordCompare(cur->id, key, -1);
			s = cur;
			cur = cur->left;
		}
		else
		{
			recordCompare(cur->id, key, cur->key == key ? 0 : 1);
			cur = cur->right;
		}
	}
	if (eventLog.isRecording())
		logEvent(EVENT_DONE, s == nullptr ? 0 : s->id, 0, 0, EVENT_SIDE_ROOT,
			key, s == nullptr ? 0 : 1, 0, countNodes());
	return s;
}

TreeNode* BST::predecessor(int key)
{
	eventLog.clear();
	TreeNode* cur = root;
	TreeNode* p = nullptr;
	while (cur != nullptr)
	{
		recordVisit(cur->id);
		if (cur->key < key)
		{
			recordCompare(cur->id, key, 1);
			p = cur;
			cur = cur->right;
		}
		else
		{
			recordCompare(cur->id, key, cur->key == key ? 0 : -1);
			cur = cur->left;
		}
	}
	if (eventLog.isRecording())
		logEvent(EVENT_DONE, p == nullptr ? 0 : p->id, 0, 0, EVENT_SIDE_ROOT,
			key, p == nullptr ? 0 : 1, 0, countNodes());
	return p;
}

void BST::rangeQuery(int lo, int hi, Nodearray& result)
{
	eventLog.clear();
	int before = eventLog.getCount();
	::rangeQuery(root, lo, hi, result, &eventLog);
	for (int i = before; i < eventLog.getCount(); i++)
	{
		const AVLTreeEvent* ev = eventLog.getEvent(i);
		if (ev != nullptr && ev->type == EVENT_VISIT) stepCount++;
	}
	if (eventLog.isRecording())
		logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT,
			hi, result.getsize(), lo, countNodes());
}

TreeNode* BST::kthSmallest(int k)
{
	eventLog.clear();
	if (root == nullptr || k <= 0)
	{
		if (eventLog.isRecording())
			logEvent(EVENT_DONE, 0, 0, 0, EVENT_SIDE_ROOT, 0, 0, 0, countNodes());
		return nullptr;
	}
	Stack s;
	TreeNode* cur = root;
	int count = 0;
	TreeNode* res = nullptr;
	while (cur != nullptr || !s.isEmpty())
	{
		while (cur != nullptr)
		{
			s.push(cur);
			cur = cur->left;
		}
		cur = s.pop();
		recordVisit(cur->id);
		count++;
		if (count == k)
		{
			res = cur;
			break;
		}
		cur = cur->right;
	}
	if (eventLog.isRecording())
		logEvent(EVENT_DONE, res == nullptr ? 0 : res->id, 0, 0, EVENT_SIDE_ROOT,
			res == nullptr ? 0 : res->key, res == nullptr ? 0 : 1, 0, countNodes());
	return res;
}

TreeNode* BST::lca(int a, int b)
{
	eventLog.clear();
	if (searchNode(root, a) == nullptr || searchNode(root, b) == nullptr)
	{
		if (eventLog.isRecording())
			logEvent(EVENT_DONE, 0, 0, 0, EVENT_SIDE_ROOT, 0, 0, 0, countNodes());
		return nullptr;
	}
	TreeNode* cur = root;
	TreeNode* res = nullptr;
	while (cur != nullptr)
	{
		recordVisit(cur->id);
		if (a < cur->key && b < cur->key)
		{
			recordCompare(cur->id, a, -1);
			cur = cur->left;
		}
		else if (a > cur->key && b > cur->key)
		{
			recordCompare(cur->id, a, 1);
			cur = cur->right;
		}
		else
		{
			res = cur;
			break;
		}
	}
	if (eventLog.isRecording())
		logEvent(EVENT_DONE, res == nullptr ? 0 : res->id, 0, 0, EVENT_SIDE_ROOT,
			res == nullptr ? 0 : res->key, res == nullptr ? 0 : 1, 0, countNodes());
	return res;
}

static bool checkBstNode(TreeNode* node, TreeNode* low, TreeNode* high)
{
	if (node == nullptr) return true;
	if (low != nullptr && node->key <= low->key) return false;
	if (high != nullptr && node->key >= high->key) return false;
	if (node->left != nullptr && node->left->parent != node) return false;
	if (node->right != nullptr && node->right->parent != node) return false;
	return checkBstNode(node->left, low, node) && checkBstNode(node->right, node, high);
}

bool BST::isValid()
{
	if (root != nullptr && root->parent != nullptr) return false;
	return checkBstNode(root, nullptr, nullptr);
}

int BST::getStepCount() const
{
	return stepCount;
}

int BST::getComparisonCount() const
{
	return comparisonCount;
}

void BST::resetStepCount()
{
	stepCount = 0;
	comparisonCount = 0;
}

void BST::setEventRecording(bool enabled)
{
	eventLog.setRecording(enabled);
}

EventLog& BST::getEventLog()
{
	return eventLog;
}

void BST::recordVisit(int nodeId)
{
	stepCount++;
	logEvent(EVENT_VISIT, nodeId);
}

void BST::recordCompare(int nodeId, int key, int result)
{
	comparisonCount++;
	logEvent(EVENT_COMPARE, nodeId, 0, 0, EVENT_SIDE_ROOT, key, result);
}

void BST::logEvent(int type, int nodeId, int otherNodeId, int parentId,
	int side, int key, int result, int oldValue, int newValue, int rotation, int mode)
{
	AVLTreeEvent ev;
	ev.type = type;
	ev.nodeId = nodeId;
	ev.otherNodeId = otherNodeId;
	ev.parentId = parentId;
	ev.side = side;
	ev.key = key;
	ev.result = result;
	ev.oldValue = oldValue;
	ev.newValue = newValue;
	ev.rotation = rotation;
	ev.mode = mode;
	eventLog.add(ev);
}

bool BST::appendBufferCharacter(char* buffer, int capacity, int& length, char value) const
{
	if (length + 1 >= capacity)
		return false;
	buffer[length] = value;
	length++;
	buffer[length] = '\0';
	return true;
}

bool BST::appendBufferInteger(char* buffer, int capacity, int& length, int value) const
{
	char digits[16];
	int digitCount = 0;
	bool negative = value < 0;
	unsigned int magnitude;
	if (negative)
		magnitude = 0u - static_cast<unsigned int>(value);
	else
		magnitude = static_cast<unsigned int>(value);

	if (negative && !appendBufferCharacter(buffer, capacity, length, '-'))
		return false;

	do
	{
		digits[digitCount++] = static_cast<char>('0' + (magnitude % 10u));
		magnitude /= 10u;
	} while (magnitude > 0u);

	for (int i = digitCount - 1; i >= 0; i--)
	{
		if (!appendBufferCharacter(buffer, capacity, length, digits[i]))
			return false;
	}
	return true;
}

bool BST::writeBufferNode(TreeNode* node, char* buffer, int capacity, int& length) const
{
	if (node == nullptr)
	{
		return appendBufferCharacter(buffer, capacity, length, '#') &&
			appendBufferCharacter(buffer, capacity, length, ' ');
	}
	if (!appendBufferInteger(buffer, capacity, length, node->key) ||
		!appendBufferCharacter(buffer, capacity, length, ' '))
		return false;
	return writeBufferNode(node->left, buffer, capacity, length) &&
		writeBufferNode(node->right, buffer, capacity, length);
}

bool BST::serializeToBuffer(char* buffer, int capacity, int& length) const
{
	length = 0;
	if (buffer == nullptr || capacity < 1)
		return false;
	buffer[0] = '\0';
	if (!writeBufferNode(root, buffer, capacity, length))
	{
		buffer[0] = '\0';
		length = 0;
		return false;
	}
	return true;
}

TreeNode* BST::readBufferNode(const char* buffer, int& position, bool& success)
{
	while (buffer[position] == ' ' || buffer[position] == '\t' ||
		buffer[position] == '\r' || buffer[position] == '\n')
		position++;

	if (buffer[position] == '\0')
	{
		success = false;
		return nullptr;
	}

	if (buffer[position] == '#')
	{
		position++;
		if (buffer[position] != '\0' && buffer[position] != ' ' &&
			buffer[position] != '\t' && buffer[position] != '\r' && buffer[position] != '\n')
		{
			success = false;
		}
		return nullptr;
	}

	bool negative = false;
	if (buffer[position] == '-')
	{
		negative = true;
		position++;
	}
	else if (buffer[position] == '+')
	{
		position++;
	}

	int maximum = static_cast<int>((~0u) >> 1);
	int minimum = -maximum - 1;
	long long limit = negative ? (static_cast<long long>(maximum) + 1) : static_cast<long long>(maximum);

	long long parsed = 0;
	int digitCount = 0;
	while (buffer[position] >= '0' && buffer[position] <= '9')
	{
		int digit = buffer[position] - '0';
		if (parsed > (limit - digit) / 10)
		{
			success = false;
			return nullptr;
		}
		parsed = parsed * 10 + digit;
		position++;
		digitCount++;
	}

	if (digitCount == 0 || (buffer[position] != '\0' && buffer[position] != ' ' &&
		buffer[position] != '\t' && buffer[position] != '\r' && buffer[position] != '\n'))
	{
		success = false;
		return nullptr;
	}

	int key;
	if (negative && parsed == static_cast<long long>(maximum) + 1)
		key = minimum;
	else if (negative)
		key = -static_cast<int>(parsed);
	else
		key = static_cast<int>(parsed);
	TreeNode* node = new TreeNode(getNextId(), key);
	node->left = readBufferNode(buffer, position, success);
	if (node->left != nullptr)
		node->left->parent = node;
	if (success)
	{
		node->right = readBufferNode(buffer, position, success);
		if (node->right != nullptr)
			node->right->parent = node;
	}
	if (!success)
	{
		destroyTree(node);
		return nullptr;
	}
	return node;
}

bool BST::restoreFromBuffer(const char* buffer)
{
	if (buffer == nullptr)
		return false;

	bool wasRecording = eventLog.isRecording();
	eventLog.setRecording(false);
	TreeNode* oldRoot = root;
	int oldNextId = nextId;
	root = nullptr;
	nextId = 1;
	int position = 0;
	bool success = true;
	TreeNode* newRoot = readBufferNode(buffer, position, success);

	while (buffer[position] == ' ' || buffer[position] == '\t' ||
		buffer[position] == '\r' || buffer[position] == '\n')
		position++;

	if (buffer[position] != '\0')
		success = false;

	root = newRoot;
	if (root != nullptr)
		root->parent = nullptr;
	if (success)
		success = isValid();
	if (!success)
	{
		destroyTree(newRoot);
		root = oldRoot;
		nextId = oldNextId;
		eventLog.setRecording(wasRecording);
		return false;
	}

	destroyTree(oldRoot);
	stepCount = 0;
	comparisonCount = 0;
	eventLog.clear();
	eventLog.setRecording(wasRecording);
	return true;
}
