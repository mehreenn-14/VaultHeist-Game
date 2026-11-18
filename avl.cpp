#include "avl.h"
#include<iostream>
using namespace std;

AVLTree::AVLTree()
{
	root = nullptr;
	nextId = 1;
	lastRotation = NONE;
	rotationCount = 0;
	stepCount = 0;
	comparisonCount = 0;
	insertedFlag = false;
	removedFlag = false;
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

int AVLTree::getHeight(const AVLNode* node) const
{
	if (node == nullptr)
		return 0;
	return node->height;
}

int AVLTree::getSize(const AVLNode* node) const
{
	if (node == nullptr)
		return 0;
	return node->size;
}

int AVLTree::getBalanceFactor(const AVLNode* node) const
{
	if (node == nullptr)
		return 0;
	return getHeight(node->left) - getHeight(node->right);
}

int AVLTree::maxOf(int a, int b) const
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

	int oldHeight = z->height;
	int oldSize = z->size;
	z->height = 1 + maxOf(getHeight(z->left), getHeight(z->right));
	z->size = 1 + getSize(z->left) + getSize(z->right);
	if (oldHeight != z->height)
		logEvent(EVENT_UPDATE_HEIGHT, z->id, 0, 0, EVENT_SIDE_ROOT, 0, 0, oldHeight, z->height);
	if (oldSize != z->size)
		logEvent(EVENT_UPDATE_SIZE, z->id, 0, 0, EVENT_SIDE_ROOT, 0, 0, oldSize, z->size);

	oldHeight = y->height;
	oldSize = y->size;
	y->height = 1 + maxOf(getHeight(y->left), getHeight(y->right));
	y->size = 1 + getSize(y->left) + getSize(y->right);
	if (oldHeight != y->height)
		logEvent(EVENT_UPDATE_HEIGHT, y->id, 0, 0, EVENT_SIDE_ROOT, 0, 0, oldHeight, y->height);
	if (oldSize != y->size)
		logEvent(EVENT_UPDATE_SIZE, y->id, 0, 0, EVENT_SIDE_ROOT, 0, 0, oldSize, y->size);

	return y;
}

AVLNode* AVLTree::rotateRight(AVLNode* z)
{
	AVLNode* y = z->left;
	AVLNode* T2 = y->right;

	y->right = z;
	z->left = T2;

	int oldHeight = z->height;
	int oldSize = z->size;
	z->height = 1 + maxOf(getHeight(z->left), getHeight(z->right));
	z->size = 1 + getSize(z->left) + getSize(z->right);
	if (oldHeight != z->height)
		logEvent(EVENT_UPDATE_HEIGHT, z->id, 0, 0, EVENT_SIDE_ROOT, 0, 0, oldHeight, z->height);
	if (oldSize != z->size)
		logEvent(EVENT_UPDATE_SIZE, z->id, 0, 0, EVENT_SIDE_ROOT, 0, 0, oldSize, z->size);

	oldHeight = y->height;
	oldSize = y->size;
	y->height = 1 + maxOf(getHeight(y->left), getHeight(y->right));
	y->size = 1 + getSize(y->left) + getSize(y->right);
	if (oldHeight != y->height)
		logEvent(EVENT_UPDATE_HEIGHT, y->id, 0, 0, EVENT_SIDE_ROOT, 0, 0, oldHeight, y->height);
	if (oldSize != y->size)
		logEvent(EVENT_UPDATE_SIZE, y->id, 0, 0, EVENT_SIDE_ROOT, 0, 0, oldSize, y->size);

	return y;
}

int AVLTree::getLastRotation() const
{
	return lastRotation;
}

int AVLTree::getRotationCount() const
{
	return rotationCount;
}

string AVLTree::rotationName(int code) const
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
	if (node == nullptr)
		return nullptr;

	int oldHeight = node->height;
	int oldSize = node->size;
	node->height = 1 + maxOf(getHeight(node->left), getHeight(node->right));
	node->size = 1 + getSize(node->left) + getSize(node->right);
	if (oldHeight != node->height)
		logEvent(EVENT_UPDATE_HEIGHT, node->id, 0, 0, EVENT_SIDE_ROOT, 0, 0, oldHeight, node->height);
	if (oldSize != node->size)
		logEvent(EVENT_UPDATE_SIZE, node->id, 0, 0, EVENT_SIDE_ROOT, 0, 0, oldSize, node->size);

	int balance = getBalanceFactor(node);
	if (balance < -1 || balance > 1)
		logEvent(EVENT_BALANCE_ALERT, node->id, 0, 0, EVENT_SIDE_ROOT, node->key, balance);

	if (balance > 1)
	{
		int pivotId = node->id;
		if (getBalanceFactor(node->left) < 0)
		{
			int childPivotId = node->left->id;
			node->left = rotateLeft(node->left);
			logEvent(EVENT_ROTATE, childPivotId, pivotId, 0, EVENT_SIDE_LEFT, 0, 0, 0, 0, RR);
			lastRotation = LR;
		}
		else
		{
			lastRotation = LL;
		}
		node = rotateRight(node);
		logEvent(EVENT_ROTATE, pivotId, 0, 0, EVENT_SIDE_ROOT, 0, 0, 0, 0, lastRotation);
		rotationCount++;
	}
	else if (balance < -1)
	{
		int pivotId = node->id;
		if (getBalanceFactor(node->right) > 0)
		{
			int childPivotId = node->right->id;
			node->right = rotateRight(node->right);
			logEvent(EVENT_ROTATE, childPivotId, pivotId, 0, EVENT_SIDE_RIGHT, 0, 0, 0, 0, LL);
			lastRotation = RL;
		}
		else
		{
			lastRotation = RR;
		}
		node = rotateLeft(node);
		logEvent(EVENT_ROTATE, pivotId, 0, 0, EVENT_SIDE_ROOT, 0, 0, 0, 0, lastRotation);
		rotationCount++;
	}

	return node;
}

AVLNode* AVLTree::findMinNode(AVLNode* node)
{
	if (node == nullptr)
	{
		return nullptr;
	}
	while (node->left != nullptr)
	{
		node = node->left;
	}
	return node;
}

AVLNode* AVLTree::findMinInternal(AVLNode* node)
{
	if (node == nullptr)
	{
		return nullptr;
	}
	while (node != nullptr)
	{
		recordVisit(node->id);
		if (node->left == nullptr)
			break;
		node = node->left;
	}
	return node;
}

AVLNode* AVLTree::findMin(AVLNode* node)
{
	eventLog.clear();
	AVLNode* res = findMinInternal(node);
	logEvent(EVENT_DONE, res == nullptr ? 0 : res->id, 0, 0, EVENT_SIDE_ROOT,
		res == nullptr ? 0 : res->key, res == nullptr ? 0 : 1, 0, getSize(root));
	return res;
}

AVLNode* AVLTree::deleteMinUnlink(AVLNode* node, int parentId, int side)
{
	if (node == nullptr)
		return nullptr;

	if (node->left == nullptr)
	{
		AVLNode* rightChild = node->right;
		removedFlag = true;
		logEvent(EVENT_UNLINK, node->id, rightChild == nullptr ? 0 : rightChild->id,
			parentId, side, node->key);
		delete node;
		return rightChild;
	}

	node->left = deleteMinUnlink(node->left, node->id, EVENT_SIDE_LEFT);
	return rebalance(node);
}

AVLNode* AVLTree::deleteNode(AVLNode* node, int key)
{
	return deleteRecursive(node, key, 0, EVENT_SIDE_ROOT);
}

AVLNode* AVLTree::deleteRecursive(AVLNode* node, int key, int parentId, int side)
{
	if (node == nullptr)
		return nullptr;

	recordVisit(node->id);

	if (key < node->key)
	{
		recordCompare(node->id, key, -1);
		node->left = deleteRecursive(node->left, key, node->id, EVENT_SIDE_LEFT);
	}
	else if (key > node->key)
	{
		recordCompare(node->id, key, 1);
		node->right = deleteRecursive(node->right, key, node->id, EVENT_SIDE_RIGHT);
	}
	else
	{
		recordCompare(node->id, key, 0);
		if (node->left == nullptr || node->right == nullptr)
		{
			AVLNode* child = node->left;
			if (child == nullptr)
				child = node->right;
			removedFlag = true;
			logEvent(EVENT_UNLINK, node->id, child == nullptr ? 0 : child->id,
				parentId, side, node->key);
			delete node;
			return child;
		}

		AVLNode* successor = findMinInternal(node->right);
		logEvent(EVENT_SWAP_VALUE, node->id, successor->id, 0, EVENT_SIDE_ROOT,
			node->key, 0, node->key, successor->key);
		node->key = successor->key;
		node->right = deleteMinUnlink(node->right, node->id, EVENT_SIDE_RIGHT);
	}

	return rebalance(node);
}
AVLNode* AVLTree::getRoot() const
{
	return root;
}

bool AVLTree::remove(int key)
{
	eventLog.clear();
	lastRotation = NONE;
	removedFlag = false;
	root = deleteRecursive(root, key, 0, EVENT_SIDE_ROOT);
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT,
		key, removedFlag ? 1 : 0, 0, getSize(root));
	return removedFlag;
}

AVLTree::~AVLTree()
{
	destroyTree(root);
}

AVLNode* AVLTree::insertNode(AVLNode* node, int key)
{
	return insertRecursive(node, key, 0, EVENT_SIDE_ROOT);
}

AVLNode* AVLTree::insertRecursive(AVLNode* node, int key, int parentId, int side)
{
	if (node == nullptr)
	{
		AVLNode* inserted = new AVLNode(getNextId(), key);
		insertedFlag = true;
		logEvent(EVENT_INSERT, inserted->id, 0, parentId, side, key);
		return inserted;
	}

	recordVisit(node->id);

	if (key < node->key)
	{
		recordCompare(node->id, key, -1);
		node->left = insertRecursive(node->left, key, node->id, EVENT_SIDE_LEFT);
	}
	else if (key > node->key)
	{
		recordCompare(node->id, key, 1);
		node->right = insertRecursive(node->right, key, node->id, EVENT_SIDE_RIGHT);
	}
	else
	{
		recordCompare(node->id, key, 0);
		logEvent(EVENT_DUPLICATE, node->id, 0, parentId, side, key);
		return node;
	}

	return rebalance(node);
}

bool AVLTree::insert(int key)
{
	eventLog.clear();
	lastRotation = NONE;
	insertedFlag = false;
	root = insertRecursive(root, key, 0, EVENT_SIDE_ROOT);
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT,
		key, 0, 0, getSize(root));
	return insertedFlag;
}

bool AVLTree::isBalanced()
{
	return isBalancedNode(root);
}

bool AVLTree::isValid()
{
	return checkNode(root, nullptr, nullptr);
}

bool AVLTree::isBalancedNode(AVLNode* node)
{
	if (node == nullptr)
		return true;
	int balance = getBalanceFactor(node);
	if (balance < -1 || balance > 1)
		return false;
	return isBalancedNode(node->left) && isBalancedNode(node->right);
}

bool AVLTree::checkNode(AVLNode* node, AVLNode* low, AVLNode* high)
{
	if (node == nullptr)
		return true;
	if (low != nullptr && node->key <= low->key)
		return false;
	if (high != nullptr && node->key >= high->key)
		return false;
	if (!checkNode(node->left, low, node))
		return false;
	if (!checkNode(node->right, node, high))
		return false;
	int expectedHeight = 1 + maxOf(getHeight(node->left), getHeight(node->right));
	if (node->height != expectedHeight)
		return false;
	int expectedSize = 1 + getSize(node->left) + getSize(node->right);
	if (node->size != expectedSize)
		return false;
	int balance = getBalanceFactor(node);
	if (balance < -1 || balance > 1)
		return false;
	return true;
}

void AVLTree::recordVisit(int nodeId)
{
	stepCount++;
	logEvent(EVENT_VISIT, nodeId);
}

void AVLTree::recordCompare(int nodeId, int key, int result)
{
	comparisonCount++;
	logEvent(EVENT_COMPARE, nodeId, 0, 0, EVENT_SIDE_ROOT, key, result);
}

void AVLTree::logEvent(int type, int nodeId, int otherNodeId, int parentId,
	int side, int key, int result, int oldValue, int newValue, int rotation, int mode)
{
	AVLTreeEvent event;
	event.type = type;
	event.nodeId = nodeId;
	event.otherNodeId = otherNodeId;
	event.parentId = parentId;
	event.side = side;
	event.key = key;
	event.result = result;
	event.oldValue = oldValue;
	event.newValue = newValue;
	event.rotation = rotation;
	event.mode = mode;
	eventLog.add(event);
}

AVLNode* AVLTree::kth(int k)
{
	eventLog.clear();
	if (k < 1 || k > getSize(root))
	{
		logEvent(EVENT_DONE, 0, 0, 0, EVENT_SIDE_ROOT, k, 0, 0, getSize(root));
		return nullptr;
	}

	AVLNode* node = root;
	while (node != nullptr)
	{
		recordVisit(node->id);
		int leftSize = getSize(node->left);
		if (k == leftSize + 1)
		{
			logEvent(EVENT_DONE, node->id, 0, 0, EVENT_SIDE_ROOT, node->key, 1, 0, k);
			return node;
		}
		if (k <= leftSize)
			node = node->left;
		else
		{
			k = k - leftSize - 1;
			node = node->right;
		}
	}
	logEvent(EVENT_DONE, 0, 0, 0, EVENT_SIDE_ROOT, k, 0, 0, getSize(root));
	return nullptr;
}

int AVLTree::rankInternal(int key)
{
	int result = 0;
	AVLNode* node = root;
	while (node != nullptr)
	{
		recordVisit(node->id);
		if (key < node->key)
		{
			recordCompare(node->id, key, -1);
			node = node->left;
		}
		else
		{
			int compareResult = key == node->key ? 0 : 1;
			recordCompare(node->id, key, compareResult);
			result += getSize(node->left) + 1;
			if (key == node->key)
				return result;
			node = node->right;
		}
	}
	return result;
}

int AVLTree::rank(int key)
{
	eventLog.clear();
	int result = rankInternal(key);
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT, key, result, 0, getSize(root));
	return result;
}

int AVLTree::rankLessThanInternal(int key)
{
	int result = 0;
	AVLNode* node = root;
	while (node != nullptr)
	{
		recordVisit(node->id);
		if (key <= node->key)
		{
			recordCompare(node->id, key, key == node->key ? 0 : -1);
			node = node->left;
		}
		else
		{
			recordCompare(node->id, key, 1);
			result += getSize(node->left) + 1;
			node = node->right;
		}
	}
	return result;
}

int AVLTree::rankLessThan(int key)
{
	eventLog.clear();
	int result = rankLessThanInternal(key);
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT, key, result, 0, getSize(root));
	return result;
}

int AVLTree::countInRange(int low, int high)
{
	eventLog.clear();
	if (low > high)
	{
		logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT, high, 0, low, getSize(root));
		return 0;
	}
	int result = rankInternal(high) - rankLessThanInternal(low);
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT, high, result, low, getSize(root));
	return result;
}

AVLNode* AVLTree::search(int key)
{
	eventLog.clear();
	AVLNode* node = root;
	while (node != nullptr)
	{
		recordVisit(node->id);
		if (key < node->key)
		{
			recordCompare(node->id, key, -1);
			node = node->left;
		}
		else if (key > node->key)
		{
			recordCompare(node->id, key, 1);
			node = node->right;
		}
		else
		{
			recordCompare(node->id, key, 0);
			logEvent(EVENT_DONE, node->id, 0, 0, EVENT_SIDE_ROOT, key, 1, 0, getSize(root));
			return node;
		}
	}
	logEvent(EVENT_DONE, 0, 0, 0, EVENT_SIDE_ROOT, key, 0, 0, getSize(root));
	return nullptr;
}

AVLNode* AVLTree::findNodeByIdRecursive(AVLNode* node, int targetId)
{
	if (node == nullptr)
		return nullptr;
	if (node->id == targetId)
		return node;
	AVLNode* foundLeft = findNodeByIdRecursive(node->left, targetId);
	if (foundLeft != nullptr)
		return foundLeft;
	return findNodeByIdRecursive(node->right, targetId);
}

AVLNode* AVLTree::findNodeById(int targetId)
{
	return findNodeByIdRecursive(root, targetId);
}

AVLNode* AVLTree::insertUnbalancedRecursive(AVLNode* node, int key, int parentId, int side)
{
	if (node == nullptr)
	{
		AVLNode* inserted = new AVLNode(getNextId(), key);
		insertedFlag = true;
		logEvent(EVENT_INSERT, inserted->id, 0, parentId, side, key);
		return inserted;
	}

	recordVisit(node->id);
	if (key < node->key)
	{
		recordCompare(node->id, key, -1);
		node->left = insertUnbalancedRecursive(node->left, key, node->id, EVENT_SIDE_LEFT);
	}
	else if (key > node->key)
	{
		recordCompare(node->id, key, 1);
		node->right = insertUnbalancedRecursive(node->right, key, node->id, EVENT_SIDE_RIGHT);
	}
	else
	{
		recordCompare(node->id, key, 0);
		logEvent(EVENT_DUPLICATE, node->id, 0, parentId, side, key);
		return node;
	}

	int oldHeight = node->height;
	int oldSize = node->size;
	node->height = 1 + maxOf(getHeight(node->left), getHeight(node->right));
	node->size = 1 + getSize(node->left) + getSize(node->right);
	if (oldHeight != node->height)
		logEvent(EVENT_UPDATE_HEIGHT, node->id, 0, 0, EVENT_SIDE_ROOT, 0, 0, oldHeight, node->height);
	if (oldSize != node->size)
		logEvent(EVENT_UPDATE_SIZE, node->id, 0, 0, EVENT_SIDE_ROOT, 0, 0, oldSize, node->size);

	int balance = getBalanceFactor(node);
	if (balance < -1 || balance > 1)
		logEvent(EVENT_BALANCE_ALERT, node->id, 0, 0, EVENT_SIDE_ROOT, node->key, balance);

	return node;
}

bool AVLTree::insertUnbalanced(int key)
{
	eventLog.clear();
	lastRotation = NONE;
	insertedFlag = false;
	root = insertUnbalancedRecursive(root, key, 0, EVENT_SIDE_ROOT);
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT,
		key, 0, 0, getSize(root));
	return insertedFlag;
}

AVLNode* AVLTree::rotateAtNodeRecursive(AVLNode* node, int pivotId, bool leftRotation, bool& rotated)
{
	if (node == nullptr)
		return nullptr;

	if (node->id == pivotId)
	{
		recordVisit(node->id);
		if (leftRotation)
		{
			if (node->right == nullptr)
				return node;
			node = rotateLeft(node);
			lastRotation = RR;
		}
		else
		{
			if (node->left == nullptr)
				return node;
			node = rotateRight(node);
			lastRotation = LL;
		}
		logEvent(EVENT_ROTATE, pivotId, 0, 0, EVENT_SIDE_ROOT, 0, 0, 0, 0, lastRotation);
		rotationCount++;
		rotated = true;
		return node;
	}

	node->left = rotateAtNodeRecursive(node->left, pivotId, leftRotation, rotated);
	if (!rotated)
		node->right = rotateAtNodeRecursive(node->right, pivotId, leftRotation, rotated);

	if (rotated)
	{
		int oldHeight = node->height;
		int oldSize = node->size;
		node->height = 1 + maxOf(getHeight(node->left), getHeight(node->right));
		node->size = 1 + getSize(node->left) + getSize(node->right);
		if (oldHeight != node->height)
			logEvent(EVENT_UPDATE_HEIGHT, node->id, 0, 0, EVENT_SIDE_ROOT, 0, 0, oldHeight, node->height);
		if (oldSize != node->size)
			logEvent(EVENT_UPDATE_SIZE, node->id, 0, 0, EVENT_SIDE_ROOT, 0, 0, oldSize, node->size);
	}
	return node;
}

bool AVLTree::rotateAtNode(int pivotId, bool leftRotation)
{
	eventLog.clear();
	lastRotation = NONE;
	bool rotated = false;
	root = rotateAtNodeRecursive(root, pivotId, leftRotation, rotated);
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT,
		pivotId, rotated ? 1 : 0, 0, getSize(root));
	return rotated;
}

bool AVLTree::validateSizesNode(AVLNode* node)
{
	if (node == nullptr)
		return true;
	int expectedSize = 1 + getSize(node->left) + getSize(node->right);
	if (node->size != expectedSize)
		return false;
	return validateSizesNode(node->left) && validateSizesNode(node->right);
}

bool AVLTree::validateSizes()
{
	return validateSizesNode(root);
}

void AVLTree::clear()
{
	destroyTree(root);
	root = nullptr;
	nextId = 1;
	lastRotation = NONE;
	rotationCount = 0;
	stepCount = 0;
	comparisonCount = 0;
	insertedFlag = false;
	removedFlag = false;
	eventLog.clear();
}

int AVLTree::getStepCount() const
{
	return stepCount;
}

int AVLTree::getComparisonCount() const
{
	return comparisonCount;
}

void AVLTree::resetStepCount()
{
	stepCount = 0;
	comparisonCount = 0;
}

void AVLTree::setEventRecording(bool enabled)
{
	eventLog.setRecording(enabled);
}

EventLog& AVLTree::getEventLog()
{
	return eventLog;
}

static void writePreorderNode(fstream& file, AVLNode* node)
{
	if (node == nullptr)
	{
		file << "# ";
		return;
	}

	file << node->key << " ";
	writePreorderNode(file, node->left);
	writePreorderNode(file, node->right);
}

void AVLTree::writePreorder(fstream& file) const
{
	writePreorderNode(file, root);
}

AVLNode* AVLTree::readPreorderNode(fstream& file, bool& success)
{
	char marker;
	if (!(file >> marker))
	{
		success = false;
		return nullptr;
	}
	if (marker == '#')
		return nullptr;

	file.putback(marker);
	int key;
	if (!(file >> key))
	{
		success = false;
		return nullptr;
	}

	AVLNode* node = new AVLNode(getNextId(), key);
	node->left = readPreorderNode(file, success);
	if (success)
		node->right = readPreorderNode(file, success);
	if (!success)
	{
		destroyTree(node);
		return nullptr;
	}

	node->height = 1 + maxOf(getHeight(node->left), getHeight(node->right));
	node->size = 1 + getSize(node->left) + getSize(node->right);
	return node;
}

bool AVLTree::readPreorder(fstream& file)
{
	bool wasRecording = eventLog.isRecording();
	eventLog.setRecording(false);
	AVLNode* oldRoot = root;
	int oldNextId = nextId;
	root = nullptr;
	nextId = 1;
	bool success = true;
	AVLNode* newRoot = readPreorderNode(file, success);

	char extra;
	if (success && (file >> extra))
		success = false;
	root = newRoot;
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
	lastRotation = NONE;
	rotationCount = 0;
	stepCount = 0;
	eventLog.clear();
	eventLog.setRecording(wasRecording);
	return true;
}

bool AVLTree::serializeToBuffer(char* buffer, int capacity, int& length) const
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

bool AVLTree::writeBufferNode(AVLNode* node, char* buffer, int capacity, int& length) const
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

bool AVLTree::appendBufferCharacter(char* buffer, int capacity, int& length, char value) const
{
	if (length + 1 >= capacity)
		return false;
	buffer[length] = value;
	length++;
	buffer[length] = '\0';
	return true;
}

// Converts an integer key into its decimal characters and appends them to the text buffer.
// Negative numbers get a '-' sign first, and unsigned arithmetic safely handles INT_MIN.
// Digits are extracted last-to-first with % 10, then written in reverse so they appear left-to-right.
bool AVLTree::appendBufferInteger(char* buffer, int capacity, int& length, int value) const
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
		digits[digitCount] = static_cast<char>('0' + magnitude % 10u);
		digitCount++;
		magnitude /= 10u;
	} while (magnitude > 0u);

	while (digitCount > 0)
	{
		digitCount--;
		if (!appendBufferCharacter(buffer, capacity, length, digits[digitCount]))
			return false;
	}
	return true;
}

// Reads one node from a preorder text snapshot buffer at the current character position.
// Skips whitespace, returns nullptr for '#', or parses a signed integer key with overflow checks,
// then recursively builds the left and right subtrees and recomputes height and subtree size.
AVLNode* AVLTree::readBufferNode(const char* buffer, int& position, bool& success)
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
	long long limit = negative ? static_cast<long long>(maximum) + 1 : maximum;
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
	else
		key = negative ? -static_cast<int>(parsed) : static_cast<int>(parsed);

	AVLNode* node = new AVLNode(getNextId(), key);
	node->left = readBufferNode(buffer, position, success);
	if (success)
		node->right = readBufferNode(buffer, position, success);
	if (!success)
	{
		destroyTree(node);
		return nullptr;
	}

	node->height = 1 + maxOf(getHeight(node->left), getHeight(node->right));
	node->size = 1 + getSize(node->left) + getSize(node->right);
	return node;
}

bool AVLTree::restoreFromBuffer(const char* buffer)
{
	if (buffer == nullptr)
		return false;

	bool wasRecording = eventLog.isRecording();
	eventLog.setRecording(false);
	AVLNode* oldRoot = root;
	int oldNextId = nextId;
	root = nullptr;
	nextId = 1;
	int position = 0;
	bool success = true;
	AVLNode* newRoot = readBufferNode(buffer, position, success);
	while (buffer[position] == ' ' || buffer[position] == '\t' ||
		buffer[position] == '\r' || buffer[position] == '\n')
		position++;
	if (buffer[position] != '\0')
		success = false;
	root = newRoot;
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
	lastRotation = NONE;
	rotationCount = 0;
	stepCount = 0;
	eventLog.clear();
	eventLog.setRecording(wasRecording);
	return true;
}