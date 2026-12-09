#include "core/binarytree.h"
#include "core/stack.h"
#include <iostream>

static bool nodeExistsById(TreeNode* root, int idVal)
{
	if (root == nullptr) return false;
	if (root->id == idVal) return true;
	return nodeExistsById(root->left, idVal) || nodeExistsById(root->right, idVal);
}

static bool nodeExistsByKey(TreeNode* root, int keyVal)
{
	if (root == nullptr) return false;
	if (root->key == keyVal) return true;
	return nodeExistsByKey(root->left, keyVal) || nodeExistsByKey(root->right, keyVal);
}

static TreeNode* buildPreInChecked(Nodearray& pre, Nodearray& in, EventLog* log, int parentId, int side, bool& ok)
{
	int n = in.getsize();
	if (pre.getsize() != n)
	{
		ok = false;
		return nullptr;
	}
	if (n <= 0)
	{
		return nullptr;
	}

	int rootid = pre.getid(0);
	int index = 0;
	while (index < n && in.getid(index) != rootid)
	{
		index = index + 1;
	}

	if (index == n)
	{
		ok = false;
		return nullptr;
	}

	TreeNode* root = new TreeNode(rootid, rootid);
	if (log != nullptr)
	{
		AVLTreeEvent ev;
		ev.type = EVENT_INSERT;
		ev.nodeId = root->id;
		ev.parentId = parentId;
		ev.side = side;
		ev.key = root->key;
		log->add(ev);
	}

	Nodearray inleft, preleft;
	for (int i = 0; i < index; i++)
	{
		preleft.checksize(pre.getid(i + 1));
		inleft.checksize(in.getid(i));
	}

	Nodearray inright, preright;
	for (int i = (index + 1); i < n; i++)
	{
		preright.checksize(pre.getid(i));
		inright.checksize(in.getid(i));
	}

	root->left = buildPreInChecked(preleft, inleft, log, root->id, EVENT_SIDE_LEFT, ok);
	if (root->left != nullptr)
	{
		root->left->parent = root;
	}
	if (ok)
	{
		root->right = buildPreInChecked(preright, inright, log, root->id, EVENT_SIDE_RIGHT, ok);
		if (root->right != nullptr)
		{
			root->right->parent = root;
		}
	}

	if (!ok)
	{
		deleteTree(root);
		return nullptr;
	}

	return root;
}

TreeNode* buildPreIn(Nodearray& pre, Nodearray& in, EventLog* log, int parentId, int side)
{
	bool ok = true;
	TreeNode* res = buildPreInChecked(pre, in, log, parentId, side, ok);
	return ok ? res : nullptr;
}

static TreeNode* buildPostInChecked(Nodearray& post, Nodearray& in, EventLog* log, int parentId, int side, bool& ok)
{
	int n = in.getsize();
	if (post.getsize() != n)
	{
		ok = false;
		return nullptr;
	}
	if (n <= 0)
	{
		return nullptr;
	}

	int rootid = post.getid(n - 1);
	int index = 0;
	while (index < n && in.getid(index) != rootid)
	{
		index = index + 1;
	}

	if (index == n)
	{
		ok = false;
		return nullptr;
	}

	TreeNode* root = new TreeNode(rootid, rootid);
	if (log != nullptr)
	{
		AVLTreeEvent ev;
		ev.type = EVENT_INSERT;
		ev.nodeId = root->id;
		ev.parentId = parentId;
		ev.side = side;
		ev.key = root->key;
		log->add(ev);
	}

	Nodearray inleft, postleft;
	for (int i = 0; i < index; i++)
	{
		postleft.checksize(post.getid(i));
		inleft.checksize(in.getid(i));
	}

	Nodearray inright, postright;
	for (int i = index; i <= n - 2; i++)
	{
		postright.checksize(post.getid(i));
		inright.checksize(in.getid(i + 1));
	}

	root->left = buildPostInChecked(postleft, inleft, log, root->id, EVENT_SIDE_LEFT, ok);
	if (root->left != nullptr)
	{
		root->left->parent = root;
	}
	if (ok)
	{
		root->right = buildPostInChecked(postright, inright, log, root->id, EVENT_SIDE_RIGHT, ok);
		if (root->right != nullptr)
		{
			root->right->parent = root;
		}
	}

	if (!ok)
	{
		deleteTree(root);
		return nullptr;
	}

	return root;
}

TreeNode* buildPostIn(Nodearray& post, Nodearray& in, EventLog* log, int parentId, int side)
{
	bool ok = true;
	TreeNode* res = buildPostInChecked(post, in, log, parentId, side, ok);
	return ok ? res : nullptr;
}

static TreeNode* lcaInternalById(TreeNode* root, int idA, int idB, EventLog* log)
{
	if (root == nullptr) return nullptr;
	if (log != nullptr)
	{
		AVLTreeEvent ev;
		ev.type = EVENT_VISIT;
		ev.nodeId = root->id;
		ev.key = root->key;
		log->add(ev);
	}
	if (root->id == idA || root->id == idB) return root;
	TreeNode* leftside = lcaInternalById(root->left, idA, idB, log);
	TreeNode* rightside = lcaInternalById(root->right, idA, idB, log);
	if (leftside != nullptr && rightside != nullptr) return root;
	return (leftside != nullptr) ? leftside : rightside;
}

static TreeNode* lcaInternalByKey(TreeNode* root, int keyA, int keyB, EventLog* log)
{
	if (root == nullptr) return nullptr;
	if (log != nullptr)
	{
		AVLTreeEvent ev;
		ev.type = EVENT_VISIT;
		ev.nodeId = root->id;
		ev.key = root->key;
		log->add(ev);
	}
	if (root->key == keyA || root->key == keyB) return root;
	TreeNode* leftside = lcaInternalByKey(root->left, keyA, keyB, log);
	TreeNode* rightside = lcaInternalByKey(root->right, keyA, keyB, log);
	if (leftside != nullptr && rightside != nullptr) return root;
	return (leftside != nullptr) ? leftside : rightside;
}

TreeNode* lcaById(TreeNode* root, int idA, int idB, EventLog* log)
{
	if (root == nullptr) return nullptr;
	if (!nodeExistsById(root, idA) || !nodeExistsById(root, idB)) return nullptr;
	return lcaInternalById(root, idA, idB, log);
}

TreeNode* lcaByKey(TreeNode* root, int keyA, int keyB, EventLog* log)
{
	if (root == nullptr) return nullptr;
	if (!nodeExistsByKey(root, keyA) || !nodeExistsByKey(root, keyB)) return nullptr;
	return lcaInternalByKey(root, keyA, keyB, log);
}

TreeNode* lca(TreeNode* root, int a, int b, EventLog* log)
{
	if (root == nullptr) return nullptr;
	if (nodeExistsById(root, a) && nodeExistsById(root, b))
	{
		return lcaInternalById(root, a, b, log);
	}
	if (nodeExistsByKey(root, a) && nodeExistsByKey(root, b))
	{
		return lcaInternalByKey(root, a, b, log);
	}
	return nullptr;
}

Nodearray pathTo(TreeNode* node, EventLog* log)
{
	Nodearray path;
	Nodearray reversedpath;

	if (node == nullptr)
	{
		return path;
	}

	TreeNode* current = node;
	while (current != nullptr)
	{
		reversedpath.checksize(current->id);
		if (log != nullptr)
		{
			AVLTreeEvent ev;
			ev.type = EVENT_VISIT;
			ev.nodeId = current->id;
			ev.key = current->key;
			log->add(ev);
		}
		current = current->parent;
	}

	for (int i = (reversedpath.getsize() - 1); i >= 0; i--)
	{
		path.checksize(reversedpath.getid(i));
	}

	return path;
}


BinaryTree::BinaryTree()
{
	root = nullptr;
	nextId = 1;
	stepCount = 0;
}

BinaryTree::~BinaryTree()
{
	destroyTree(root);
}

void BinaryTree::destroyTree(TreeNode* node)
{
	deleteTree(node);
}

static int findMaxIdInTree(TreeNode* node)
{
	if (node == nullptr) return 0;
	int maxId = 0;
	Stack s;
	s.push(node);
	while (!s.isEmpty())
	{
		TreeNode* cur = s.pop();
		if (cur->id > maxId) maxId = cur->id;
		if (cur->left != nullptr) s.push(cur->left);
		if (cur->right != nullptr) s.push(cur->right);
	}
	return maxId;
}

TreeNode* BinaryTree::getRoot() const
{
	return root;
}

void BinaryTree::setRoot(TreeNode* newRoot)
{
	if (root != newRoot)
	{
		destroyTree(root);
		root = newRoot;
	}
}

int BinaryTree::getNextId()
{
	return nextId++;
}

void BinaryTree::clear()
{
	destroyTree(root);
	root = nullptr;
	nextId = 1;
	stepCount = 0;
	eventLog.clear();
}

bool BinaryTree::buildFromPreIn(Nodearray& pre, Nodearray& in)
{
	eventLog.clear();
	bool ok = true;
	TreeNode* built = buildPreInChecked(pre, in, &eventLog, 0, EVENT_SIDE_ROOT, ok);
	if (!ok)
	{
		eventLog.clear();
		return false;
	}
	destroyTree(root);
	root = built;
	int maxId = findMaxIdInTree(root);
	if (maxId >= nextId) nextId = maxId + 1;
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT, 0, root != nullptr ? 1 : 0, 0, countNodes());
	return root != nullptr;
}

bool BinaryTree::buildFromPostIn(Nodearray& post, Nodearray& in)
{
	eventLog.clear();
	bool ok = true;
	TreeNode* built = buildPostInChecked(post, in, &eventLog, 0, EVENT_SIDE_ROOT, ok);
	if (!ok)
	{
		eventLog.clear();
		return false;
	}
	destroyTree(root);
	root = built;
	int maxId = findMaxIdInTree(root);
	if (maxId >= nextId) nextId = maxId + 1;
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT, 0, root != nullptr ? 1 : 0, 0, countNodes());
	return root != nullptr;
}

TreeNode* BinaryTree::findLCA(int a, int b)
{
	eventLog.clear();
	TreeNode* res = lca(root, a, b, &eventLog);
	logEvent(EVENT_DONE, res == nullptr ? 0 : res->id, 0, 0, EVENT_SIDE_ROOT, 0, res != nullptr ? 1 : 0, 0, countNodes());
	return res;
}

TreeNode* BinaryTree::findLCAById(int idA, int idB)
{
	eventLog.clear();
	TreeNode* res = lcaById(root, idA, idB, &eventLog);
	logEvent(EVENT_DONE, res == nullptr ? 0 : res->id, 0, 0, EVENT_SIDE_ROOT, 0, res != nullptr ? 1 : 0, 0, countNodes());
	return res;
}

TreeNode* BinaryTree::findLCAByKey(int keyA, int keyB)
{
	eventLog.clear();
	TreeNode* res = lcaByKey(root, keyA, keyB, &eventLog);
	logEvent(EVENT_DONE, res == nullptr ? 0 : res->id, 0, 0, EVENT_SIDE_ROOT, 0, res != nullptr ? 1 : 0, 0, countNodes());
	return res;
}

bool BinaryTree::isValid() const
{
	if (root == nullptr) return true;
	if (root->parent != nullptr) return false;
	Stack s;
	s.push(root);
	int visited = 0;
	const int MAX_SAFE_NODES = 100000;
	while (!s.isEmpty())
	{
		TreeNode* cur = s.pop();
		visited++;
		if (visited > MAX_SAFE_NODES) return false;
		if (cur->left != nullptr)
		{
			if (cur->left->parent != cur) return false;
			if (cur->left == cur) return false;
			s.push(cur->left);
		}
		if (cur->right != nullptr)
		{
			if (cur->right->parent != cur) return false;
			if (cur->right == cur) return false;
			if (cur->right == cur->left) return false;
			s.push(cur->right);
		}
	}
	return true;
}

TreeNode* BinaryTree::findNodeByIdRecursive(TreeNode* node, int targetId)
{
	if (node == nullptr)
		return nullptr;
	if (node->id == targetId)
		return node;
	TreeNode* leftResult = findNodeByIdRecursive(node->left, targetId);
	if (leftResult != nullptr)
		return leftResult;
	return findNodeByIdRecursive(node->right, targetId);
}

TreeNode* BinaryTree::findNodeById(int targetId)
{
	return findNodeByIdRecursive(root, targetId);
}

Nodearray BinaryTree::getPathTo(int targetId)
{
	eventLog.clear();
	TreeNode* target = findNodeById(targetId);
	Nodearray res = pathTo(target, &eventLog);
	logEvent(EVENT_DONE, target == nullptr ? 0 : target->id, 0, 0, EVENT_SIDE_ROOT, 0, res.getsize(), 0, countNodes());
	return res;
}

void BinaryTree::mirrorTree()
{
	eventLog.clear();
	TreeNode::mirror(root, &eventLog);
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT, 0, 1, 0, countNodes());
}

void BinaryTree::getPreorder(Nodearray& result, bool recursive)
{
	result = Nodearray();
	eventLog.clear();
	if (recursive)
		TreeNode::preorder_recursive(root, result, &eventLog);
	else
		TreeNode::preorder_iterative(root, result, &eventLog);
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT, 0, result.getsize(), 0, countNodes());
}

void BinaryTree::getInorder(Nodearray& result, bool recursive)
{
	result = Nodearray();
	eventLog.clear();
	if (recursive)
		TreeNode::inorder_recursive(root, result, &eventLog);
	else
		TreeNode::inorder_iterative(root, result, &eventLog);
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT, 0, result.getsize(), 0, countNodes());
}

void BinaryTree::getPostorder(Nodearray& result, bool recursive)
{
	result = Nodearray();
	eventLog.clear();
	if (recursive)
		TreeNode::postorder_recursive(root, result, &eventLog);
	else
		TreeNode::postorder_iterative(root, result, &eventLog);
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT, 0, result.getsize(), 0, countNodes());
}

void BinaryTree::getLevelorder(Nodearray& result, bool recursive)
{
	result = Nodearray();
	eventLog.clear();
	if (recursive)
		TreeNode::levelorder_recursive(root, result, &eventLog);
	else
		TreeNode::levelorder(root, result, &eventLog);
	logEvent(EVENT_DONE, root == nullptr ? 0 : root->id, 0, 0, EVENT_SIDE_ROOT, 0, result.getsize(), 0, countNodes());
}

int BinaryTree::getHeight() const
{
	return TreeNode::height(root);
}

int BinaryTree::getDiameter() const
{
	return TreeNode::diameter(root);
}

bool BinaryTree::isSymmetric() const
{
	return TreeNode::isSymmetric(root);
}

int BinaryTree::countNodes() const
{
	return TreeNode::countnodes(root);
}

int BinaryTree::getStepCount() const
{
	return stepCount;
}

void BinaryTree::resetStepCount()
{
	stepCount = 0;
}

void BinaryTree::setEventRecording(bool enabled)
{
	eventLog.setRecording(enabled);
}

EventLog& BinaryTree::getEventLog()
{
	return eventLog;
}

void BinaryTree::recordVisit(int nodeId)
{
	stepCount++;
	logEvent(EVENT_VISIT, nodeId);
}

void BinaryTree::logEvent(int type, int nodeId, int otherNodeId, int parentId,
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

bool BinaryTree::appendBufferCharacter(char* buffer, int capacity, int& length, char value) const
{
	if (length + 1 >= capacity)
		return false;
	buffer[length] = value;
	length++;
	buffer[length] = '\0';
	return true;
}

bool BinaryTree::appendBufferInteger(char* buffer, int capacity, int& length, int value) const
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

bool BinaryTree::writeBufferNode(TreeNode* node, char* buffer, int capacity, int& length) const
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

bool BinaryTree::serializeToBuffer(char* buffer, int capacity, int& length) const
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

TreeNode* BinaryTree::readBufferNode(const char* buffer, int& position, bool& success)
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

bool BinaryTree::restoreFromBuffer(const char* buffer)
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
	eventLog.clear();
	eventLog.setRecording(wasRecording);
	return true;
}
