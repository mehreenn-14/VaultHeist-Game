#include "avl.h"
#include<iostream>
using namespace std;

//helper functions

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

AVLTree::~AVLTree()
{
	destroyTree(root);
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

AVLNode* AVLTree::getRoot() const
{
	return root;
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

int AVLTree::getNodeId(const AVLNode* node) const
{
	if (node == nullptr)
		return 0;
	return node->id;
}

int AVLTree::maxOf(int a, int b) const
{
	if (a > b)
	{
		return a;
	}
	return b;
}

void AVLTree::updateNode(AVLNode* node)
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

AVLNode* AVLTree::walkMin(AVLNode* node)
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

AVLNode* AVLTree::unlinkMin(AVLNode* node, int parentId, int side)
{
	if (node == nullptr)
		return nullptr;

	if (node->left == nullptr)
	{
		AVLNode* rightChild = node->right;
		removedFlag = true;
		logEvent(EVENT_UNLINK, node->id, getNodeId(rightChild),
			parentId, side, node->key);
		delete node;
		return rightChild;
	}

	node->left = unlinkMin(node->left, node->id, EVENT_SIDE_LEFT);
	return rebalance(node);
}

AVLNode* AVLTree::insertHelper(AVLNode* node, int key, int parentId, int side, bool autoBalance)
{
	if (node == nullptr)
	{
		AVLNode* inserted = new AVLNode(getNextId(), key);
		insertedFlag = true;
		logEvent(EVENT_INSERT, inserted->id, 0, parentId, side, key);
		return inserted;
	}

	recordVisit(node->id);

	//go left for smaller keys, right for larger keys, reject duplicates
	if (key < node->key)
	{
		recordCompare(node->id, key, -1);
		node->left = insertHelper(node->left, key, node->id, EVENT_SIDE_LEFT, autoBalance);
	}
	else if (key > node->key)
	{
		recordCompare(node->id, key, 1);
		node->right = insertHelper(node->right, key, node->id, EVENT_SIDE_RIGHT, autoBalance);
	}
	else
	{
		recordCompare(node->id, key, 0);
		logEvent(EVENT_DUPLICATE, node->id, 0, parentId, side, key);
		return node;
	}

	if (autoBalance)
		return rebalance(node);

	updateNode(node);
	int balance = balanceFactor(node);
	if (balance < -1 || balance > 1)
		logEvent(EVENT_BALANCE_ALERT, node->id, 0, 0, EVENT_SIDE_ROOT, node->key, balance);
	return node;
}

bool AVLTree::insertKey(int key, bool autoBalance)
{
	eventLog.clear();
	lastRotation = NONE;
	insertedFlag = false;
	root = insertHelper(root, key, 0, EVENT_SIDE_ROOT, autoBalance);
	logEvent(EVENT_DONE, getNodeId(root), 0, 0, EVENT_SIDE_ROOT,
		key, 0, 0, getSize(root));
	return insertedFlag;
}

AVLNode* AVLTree::insertNode(AVLNode* node, int key)
{
	return insertHelper(node, key, 0, EVENT_SIDE_ROOT, true);
}

AVLNode* AVLTree::deleteHelper(AVLNode* node, int key, int parentId, int side)
{
	if (node == nullptr)
		return nullptr;

	recordVisit(node->id);

	if (key < node->key)
	{
		recordCompare(node->id, key, -1);
		node->left = deleteHelper(node->left, key, node->id, EVENT_SIDE_LEFT);
	}
	else if (key > node->key)
	{
		recordCompare(node->id, key, 1);
		node->right = deleteHelper(node->right, key, node->id, EVENT_SIDE_RIGHT);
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
			logEvent(EVENT_UNLINK, node->id, getNodeId(child),
				parentId, side, node->key);
			delete node;
			return child;
		}

		//two-child case:
		AVLNode* successor = walkMin(node->right);
		logEvent(EVENT_SWAP_VALUE, node->id, successor->id, 0, EVENT_SIDE_ROOT,
			node->key, 0, node->key, successor->key);
		node->key = successor->key;
		node->right = unlinkMin(node->right, node->id, EVENT_SIDE_RIGHT);
	}

	return rebalance(node);
}

AVLNode* AVLTree::deleteNode(AVLNode* node, int key)
{
	return deleteHelper(node, key, 0, EVENT_SIDE_ROOT);
}

int AVLTree::countRank(int key, bool includeEqual)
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
		else if (key > node->key)
		{
			recordCompare(node->id, key, 1);
		
			result += getSize(node->left) + 1;
			node = node->right;
		}
		else
		{
			recordCompare(node->id, key, 0);
			if (includeEqual)
			{
				result += getSize(node->left) + 1;
				return result;
			}
			node = node->left;
		}
	}
	return result;
}

AVLNode* AVLTree::findById(AVLNode* node, int targetId)
{
	if (node == nullptr)
		return nullptr;
	if (node->id == targetId)
		return node;
	AVLNode* foundLeft = findById(node->left, targetId);
	if (foundLeft != nullptr)
		return foundLeft;
	return findById(node->right, targetId);
}

AVLNode* AVLTree::rotateNode(AVLNode* node, int pivotId, bool leftRotation, bool& rotated)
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

	node->left = rotateNode(node->left, pivotId, leftRotation, rotated);
	if (!rotated)
		node->right = rotateNode(node->right, pivotId, leftRotation, rotated);

	if (rotated)
		updateNode(node);
	return node;
}

bool AVLTree::isBalancedNode(AVLNode* node)
{
	if (node == nullptr)
		return true;
	int balance = balanceFactor(node);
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
	int balance = balanceFactor(node);
	if (balance < -1 || balance > 1)
		return false;
	return true;
}

bool AVLTree::checkSizes(AVLNode* node)
{
	if (node == nullptr)
		return true;
	int expectedSize = 1 + getSize(node->left) + getSize(node->right);
	if (node->size != expectedSize)
		return false;
	return checkSizes(node->left) && checkSizes(node->right);
}

static void writeNode(fstream& file, AVLNode* node)
{
	if (node == nullptr)
	{
		file << "# ";
		return;
	}

	file << node->key << " ";
	writeNode(file, node->left);
	writeNode(file, node->right);
}

void AVLTree::skipSpaces(const char* buffer, int& position) const
{
	while (buffer[position] == ' ' || buffer[position] == '\t' ||
		buffer[position] == '\r' || buffer[position] == '\n')
		position++;
}

bool AVLTree::putChar(char* buffer, int capacity, int& length, char value) const
{
	if (length + 1 >= capacity)
		return false;
	buffer[length] = value;
	length++;
	buffer[length] = '\0';
	return true;
}

bool AVLTree::putInt(char* buffer, int capacity, int& length, int value) const
{
	char digits[16];
	int digitCount = 0;
	bool negative = value < 0;
	unsigned int magnitude;

	if (negative)
		magnitude = 0u - static_cast<unsigned int>(value);
	else
		magnitude = static_cast<unsigned int>(value);

	if (negative && !putChar(buffer, capacity, length, '-'))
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
		if (!putChar(buffer, capacity, length, digits[digitCount]))
			return false;
	}
	return true;
}

bool AVLTree::writeNodeBuf(AVLNode* node, char* buffer, int capacity, int& length) const
{
	if (node == nullptr)
	{
		return putChar(buffer, capacity, length, '#') &&
			putChar(buffer, capacity, length, ' ');
	}
	if (!putInt(buffer, capacity, length, node->key) ||
		!putChar(buffer, capacity, length, ' '))
		return false;
	return writeNodeBuf(node->left, buffer, capacity, length) &&
		writeNodeBuf(node->right, buffer, capacity, length);
}

AVLNode* AVLTree::readNode(fstream& file, bool& success)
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
	node->left = readNode(file, success);
	if (success)
		node->right = readNode(file, success);
	if (!success)
	{
		destroyTree(node);
		return nullptr;
	}

	updateNode(node);
	return node;
}

AVLNode* AVLTree::parseNode(const char* buffer, int& position, bool& success)
{
	skipSpaces(buffer, position);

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
	long long limit = maximum;
	if (negative)
		limit = static_cast<long long>(maximum) + 1;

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

	AVLNode* node = new AVLNode(getNextId(), key);
	node->left = parseNode(buffer, position, success);
	if (success)
		node->right = parseNode(buffer, position, success);
	if (!success)
	{
		destroyTree(node);
		return nullptr;
	}

	updateNode(node);
	return node;
}


bool AVLTree::finishLoad(AVLNode* newRoot, AVLNode* oldRoot, int oldNextId, bool success, bool wasRecording)
{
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

//3.1 - balance factor (5.4)

int AVLTree::balanceFactor(const AVLNode* node) const
{
	if (node == nullptr)
		return 0;
	return getHeight(node->left) - getHeight(node->right);
}

//3.2 & 3.3 - rotations and manual repair (5.4)

AVLNode* AVLTree::rotateLeft(AVLNode* z)
{
	AVLNode* y = z->right;
	AVLNode* T2 = y->left;

	y->left = z;
	z->right = T2;

	updateNode(z);
	updateNode(y);

	return y;
}

AVLNode* AVLTree::rotateRight(AVLNode* z)
{
	AVLNode* y = z->left;
	AVLNode* T2 = y->right;

	y->right = z;
	z->left = T2;

	updateNode(z);
	updateNode(y);

	return y;
}

bool AVLTree::rotateAtNode(int pivotId, bool leftRotation)
{
	eventLog.clear();
	lastRotation = NONE;
	bool rotated = false;
	root = rotateNode(root, pivotId, leftRotation, rotated);
	int resFlag = 0;
	if (rotated)
		resFlag = 1;
	logEvent(EVENT_DONE, getNodeId(root), 0, 0, EVENT_SIDE_ROOT,
		pivotId, resFlag, 0, getSize(root));
	return rotated;
}

//3.4 - insert, delete and auto rebalancing (5.4)
AVLNode* AVLTree::rebalance(AVLNode* node)
{
	if (node == nullptr)
		return nullptr;

	updateNode(node);

	int balance = balanceFactor(node);
	if (balance < -1 || balance > 1)
		logEvent(EVENT_BALANCE_ALERT, node->id, 0, 0, EVENT_SIDE_ROOT, node->key, balance);

	//left-heavy: handle LR double rotation or LL single right rotation
	if (balance > 1)
	{
		int pivotId = node->id;
		if (balanceFactor(node->left) < 0)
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
	//right-heavy: handle RL double rotation or RR single left rotation
	else if (balance < -1)
	{
		int pivotId = node->id;
		if (balanceFactor(node->right) > 0)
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

bool AVLTree::insert(int key)
{
	return insertKey(key, true);
}

bool AVLTree::insertUnbalanced(int key)
{
	return insertKey(key, false);
}

bool AVLTree::remove(int key)
{
	eventLog.clear();
	lastRotation = NONE;
	removedFlag = false;
	root = deleteHelper(root, key, 0, EVENT_SIDE_ROOT);
	int resFlag = 0;
	if (removedFlag)
		resFlag = 1;
	logEvent(EVENT_DONE, getNodeId(root), 0, 0, EVENT_SIDE_ROOT,
		key, resFlag, 0, getSize(root));
	return removedFlag;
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

AVLNode* AVLTree::findMin(AVLNode* node)
{
	eventLog.clear();
	AVLNode* res = walkMin(node);
	int resKey = 0;
	int resFound = 0;
	if (res != nullptr)
	{
		resKey = res->key;
		resFound = 1;
	}
	logEvent(EVENT_DONE, getNodeId(res), 0, 0, EVENT_SIDE_ROOT,
		resKey, resFound, 0, getSize(root));
	return res;
}

AVLNode* AVLTree::findNodeById(int targetId)
{
	return findById(root, targetId);
}

//3.5 - order statistics (5.4)

//O(log n)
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
		//if k matches leftSize + 1, this node is the exact k-th smallest
		if (k == leftSize + 1)
		{
			logEvent(EVENT_DONE, node->id, 0, 0, EVENT_SIDE_ROOT, node->key, 1, 0, k);
			return node;
		}
		if (k <= leftSize)
			node = node->left;
		else
		{
			//skip the left subtree and current node, then keep searching right
			k = k - leftSize - 1;
			node = node->right;
		}
	}
	logEvent(EVENT_DONE, 0, 0, 0, EVENT_SIDE_ROOT, k, 0, 0, getSize(root));
	return nullptr;
}

int AVLTree::rank(int key)
{
	eventLog.clear();
	int result = countRank(key, true);
	logEvent(EVENT_DONE, getNodeId(root), 0, 0, EVENT_SIDE_ROOT, key, result, 0, getSize(root));
	return result;
}

int AVLTree::countInRange(int low, int high)
{
	eventLog.clear();
	if (low > high)
	{
		logEvent(EVENT_DONE, getNodeId(root), 0, 0, EVENT_SIDE_ROOT, high, 0, low, getSize(root));
		return 0;
	}
	int result = countRank(high, true) - countRank(low, false);
	logEvent(EVENT_DONE, getNodeId(root), 0, 0, EVENT_SIDE_ROOT, high, result, low, getSize(root));
	return result;
}

//5.6 - validator

bool AVLTree::isBalanced()
{
	return isBalancedNode(root);
}

bool AVLTree::isValid()
{
	return checkNode(root, nullptr, nullptr);
}

bool AVLTree::validateSizes()
{
	return checkSizes(root);
}

//reading and writing functions (section 8)

//saves the tree to a file stream in preorder with '#' null markers
void AVLTree::writePreorder(fstream& file) const
{
	writeNode(file, root);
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
	AVLNode* newRoot = readNode(file, success);

	//reject the file if any stray trailing tokens remain
	char extra;
	if (success && (file >> extra))
		success = false;
	return finishLoad(newRoot, oldRoot, oldNextId, success, wasRecording);
}

//serializes the tree into a text buffer for undo snapshots
bool AVLTree::serializeToBuffer(char* buffer, int capacity, int& length) const
{
	length = 0;
	if (buffer == nullptr || capacity < 1)
		return false;
	buffer[0] = '\0';
	if (!writeNodeBuf(root, buffer, capacity, length))
	{
		buffer[0] = '\0';
		length = 0;
		return false;
	}
	return true;
}

//restores the tree from a text snapshot buffer and validates before replacing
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
	AVLNode* newRoot = parseNode(buffer, position, success);
	//reject the snapshot if any trailing non-whitespace characters are left
	skipSpaces(buffer, position);
	if (buffer[position] != '\0')
		success = false;
	return finishLoad(newRoot, oldRoot, oldNextId, success, wasRecording);
}
