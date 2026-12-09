#include <iostream>
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <string>
#include "core/avl.h"
#include "engine/SaveManager.h"
#include "engine/ScoreSystem.h"
#include "engine/LevelManager.h"
#include "engine/AnimationController.h"

int totalChecks = 0;
int passedChecks = 0;
int failedChecks = 0;

void check(bool condition, const std::string& testName)
{
	totalChecks++;
	if (condition)
	{
		passedChecks++;
	}
	else
	{
		failedChecks++;
		std::cout << "[FAIL] " << testName << std::endl;
	}
}

void sortArray(int* arr, int n)
{
	for (int i = 0; i < n - 1; i++)
	{
		for (int j = 0; j < n - 1 - i; j++)
		{
			if (arr[j] > arr[j + 1])
			{
				int temp = arr[j];
				arr[j] = arr[j + 1];
				arr[j + 1] = temp;
			}
		}
	}
}

int insertIntoSortedRef(int* arr, int count, int key)
{
	for (int i = 0; i < count; i++)
	{
		if (arr[i] == key)
			return count;
	}
	arr[count] = key;
	count++;
	sortArray(arr, count);
	return count;
}

int removeFromSortedRef(int* arr, int count, int key)
{
	int foundIndex = -1;
	for (int i = 0; i < count; i++)
	{
		if (arr[i] == key)
		{
			foundIndex = i;
			break;
		}
	}
	if (foundIndex == -1)
		return count;
	for (int i = foundIndex; i < count - 1; i++)
	{
		arr[i] = arr[i + 1];
	}
	return count - 1;
}

int refRank(const int* arr, int count, int key)
{
	int r = 0;
	for (int i = 0; i < count; i++)
	{
		if (arr[i] <= key)
			r++;
	}
	return r;
}

void testRotations()
{
	std::cout << "--- Testing AVL Rotation Cases (LL, RR, LR, RL) ---" << std::endl;

	// LL case: insert 30, 20, 10
	AVLTree* llTree = new AVLTree();
	check(llTree->insert(30), "LL insert 30");
	check(llTree->getLastRotation() == NONE, "LL after 30 rotation is NONE");
	check(llTree->insert(20), "LL insert 20");
	check(llTree->getLastRotation() == NONE, "LL after 20 rotation is NONE");
	check(llTree->insert(10), "LL insert 10");
	check(llTree->getLastRotation() == LL, "LL rotation triggered");
	check(llTree->rotationName(llTree->getLastRotation()) == "LL", "rotationName LL");
	check(llTree->getRoot() != nullptr && llTree->getRoot()->key == 20, "LL new root is 20");
	check(llTree->isValid() && llTree->isBalanced(), "LL tree is valid and balanced");
	delete llTree;

	// RR case: insert 10, 20, 30
	AVLTree* rrTree = new AVLTree();
	check(rrTree->insert(10), "RR insert 10");
	check(rrTree->insert(20), "RR insert 20");
	check(rrTree->insert(30), "RR insert 30");
	check(rrTree->getLastRotation() == RR, "RR rotation triggered");
	check(rrTree->rotationName(rrTree->getLastRotation()) == "RR", "rotationName RR");
	check(rrTree->getRoot() != nullptr && rrTree->getRoot()->key == 20, "RR new root is 20");
	check(rrTree->isValid() && rrTree->isBalanced(), "RR tree is valid and balanced");
	delete rrTree;

	// LR case: insert 30, 10, 20
	AVLTree* lrTree = new AVLTree();
	check(lrTree->insert(30), "LR insert 30");
	check(lrTree->insert(10), "LR insert 10");
	check(lrTree->insert(20), "LR insert 20");
	check(lrTree->getLastRotation() == LR, "LR rotation triggered");
	check(lrTree->rotationName(lrTree->getLastRotation()) == "LR", "rotationName LR");
	check(lrTree->getRotationCount() == 1, "LR counts as 1 rebalance rotation");
	int lrRotateEvents = 0;
	for (int i = 0; i < lrTree->getEventLog().getCount(); i++)
	{
		if (lrTree->getEventLog().getEvent(i)->type == EVENT_ROTATE)
			lrRotateEvents++;
	}
	check(lrRotateEvents == 2, "LR logs 2 EVENT_ROTATE events (child rotation + pivot rotation)");
	check(lrTree->getRoot() != nullptr && lrTree->getRoot()->key == 20, "LR new root is 20");
	check(lrTree->isValid() && lrTree->isBalanced(), "LR tree is valid and balanced");
	delete lrTree;

	// RL case: insert 10, 30, 20
	AVLTree* rlTree = new AVLTree();
	check(rlTree->insert(10), "RL insert 10");
	check(rlTree->insert(30), "RL insert 30");
	check(rlTree->insert(20), "RL insert 20");
	check(rlTree->getLastRotation() == RL, "RL rotation triggered");
	check(rlTree->rotationName(rlTree->getLastRotation()) == "RL", "rotationName RL");
	check(rlTree->getRotationCount() == 1, "RL counts as 1 rebalance rotation");
	int rlRotateEvents = 0;
	for (int i = 0; i < rlTree->getEventLog().getCount(); i++)
	{
		if (rlTree->getEventLog().getEvent(i)->type == EVENT_ROTATE)
			rlRotateEvents++;
	}
	check(rlRotateEvents == 2, "RL logs 2 EVENT_ROTATE events (child rotation + pivot rotation)");
	check(rlTree->getRoot() != nullptr && rlTree->getRoot()->key == 20, "RL new root is 20");
	check(rlTree->isValid() && rlTree->isBalanced(), "RL tree is valid and balanced");
	delete rlTree;
}

void testDeletionsAndStepCounting()
{
	std::cout << "--- Testing Deletions (Leaf, 1-Left, 1-Right, 2-Child, Heavy Child BF=0, Cascading, Missing) ---" << std::endl;

	// Heavy child balance factor 0 on delete:
	AVLTree* bfZeroTree = new AVLTree();
	bfZeroTree->insert(20);
	bfZeroTree->insert(10);
	bfZeroTree->insert(30);
	bfZeroTree->insert(5);
	bfZeroTree->insert(15);
	check(bfZeroTree->isValid(), "BF=0 setup valid");
	check(bfZeroTree->remove(30) == true, "remove(30) returns true");
	check(bfZeroTree->getLastRotation() == LL, "Delete with heavy child BF=0 triggers single LL rotation");
	check(bfZeroTree->getRoot() != nullptr && bfZeroTree->getRoot()->key == 10, "Root after BF=0 delete is 10");
	check(bfZeroTree->isValid() && bfZeroTree->isBalanced(), "Tree valid after BF=0 delete");

	// Symmetric heavy right child BF=0 on delete:
	AVLTree* bfZeroRight = new AVLTree();
	bfZeroRight->insert(20);
	bfZeroRight->insert(10);
	bfZeroRight->insert(30);
	bfZeroRight->insert(25);
	bfZeroRight->insert(35);
	check(bfZeroRight->remove(10) == true, "remove(10) returns true");
	check(bfZeroRight->getLastRotation() == RR, "Delete with heavy right child BF=0 triggers single RR rotation");
	check(bfZeroRight->getRoot() != nullptr && bfZeroRight->getRoot()->key == 30, "Root after right BF=0 delete is 30");
	check(bfZeroRight->isValid(), "Tree valid after right BF=0 delete");
	delete bfZeroRight;

	// Removing a missing key
	int sizeBefore = bfZeroTree->getSize(bfZeroTree->getRoot());
	check(bfZeroTree->remove(999) == false, "remove(999) on missing key returns false");
	check(bfZeroTree->getSize(bfZeroTree->getRoot()) == sizeBefore, "Removing missing key keeps size unchanged");
	check(bfZeroTree->isValid(), "Tree valid after removing missing key");
	delete bfZeroTree;

	// Leaf, one-right-child, one-left-child, two-child, root deletion, and step counting
	AVLTree* delTree = new AVLTree();
	delTree->resetStepCount();
	delTree->insert(50);
	check(delTree->getStepCount() == 0, "Insert into empty tree takes 0 node visits");
	delTree->resetStepCount();
	delTree->insert(30);
	check(delTree->getStepCount() == 1, "Insert into 1-node tree visits 1 node (1 step, not 2)");
	delTree->insert(70);
	delTree->insert(20);
	delTree->insert(40);
	delTree->insert(60);
	delTree->insert(80);
	check(delTree->isValid(), "7-node tree valid");

	int rootIdBefore = delTree->getRoot()->id;
	delTree->resetStepCount();
	check(delTree->remove(50) == true, "Two-child remove(50) returns true");
	check(delTree->getRoot() != nullptr && delTree->getRoot()->key == 60, "Two-child delete copies successor key 60 to root");
	check(delTree->getRoot()->id == rootIdBefore, "Two-child delete preserves root node id");
	check(delTree->getStepCount() == 3, "Two-child delete logs successor visits without double-counting steps");
	int visitEventsInDel = 0;
	for (int i = 0; i < delTree->getEventLog().getCount(); i++)
	{
		if (delTree->getEventLog().getEvent(i)->type == EVENT_VISIT)
			visitEventsInDel++;
	}
	check(visitEventsInDel == 3, "Two-child delete logs all 3 EVENT_VISIT events (root + successor search path)");
	check(delTree->isValid(), "Tree valid after two-child root delete");

	// One-right-child delete (70 now has only right child 80)
	check(delTree->remove(70) == true, "One-right-child remove(70) returns true");
	check(delTree->isValid() && delTree->getSize(delTree->getRoot()) == 5, "One-right-child delete valid");

	// Leaf delete (40) so 30 has only left child 20, then test one-left-child delete (30)
	check(delTree->remove(40) == true, "Leaf remove(40) returns true");
	check(delTree->remove(30) == true, "One-left-child remove(30) returns true");
	check(delTree->isValid() && delTree->getSize(delTree->getRoot()) == 3, "One-left-child delete valid");
	delete delTree;

	// Cascading multi-rotation deletion test (Fibonacci AVL tree of 12 nodes where 1 delete triggers 2 rotations)
	AVLTree* cascTree = new AVLTree();
	int fibKeys[12] = { 8, 5, 11, 3, 7, 10, 12, 2, 4, 6, 9, 1 };
	for (int i = 0; i < 12; i++) cascTree->insert(fibKeys[i]);
	check(cascTree->isValid() && cascTree->getSize(cascTree->getRoot()) == 12, "12-node Fibonacci AVL tree valid");
	int rotsBefore = cascTree->getRotationCount();
	check(cascTree->remove(12) == true, "Single remove(12) on Fibonacci AVL tree succeeds");
	check(cascTree->getRotationCount() - rotsBefore == 2 && cascTree->isValid() && cascTree->isBalanced(),
		"Single remove(12) triggers 2 cascading rotations and leaves tree valid and balanced");
	delete cascTree;
}

void testDuplicates()
{
	std::cout << "--- Testing Duplicate Rejection ---" << std::endl;
	AVLTree* tree = new AVLTree();
	check(tree->insert(40) == true, "First insert 40 returns true");
	check(tree->insert(20) == true, "First insert 20 returns true");
	check(tree->insert(60) == true, "First insert 60 returns true");
	check(tree->insert(40) == false, "Duplicate 40 rejected (returns false)");
	bool hasDupEvent = false;
	for (int i = 0; i < tree->getEventLog().getCount(); i++)
	{
		if (tree->getEventLog().getEvent(i)->type == EVENT_DUPLICATE)
			hasDupEvent = true;
	}
	check(hasDupEvent, "Duplicate insert emits dedicated EVENT_DUPLICATE in EventLog");
	check(tree->insert(20) == false, "Duplicate 20 rejected (returns false)");
	check(tree->insert(60) == false, "Duplicate 60 rejected (returns false)");
	check(tree->getSize(tree->getRoot()) == 3, "Size remains 3 after duplicate attempts");
	check(tree->isValid(), "Tree remains valid after duplicate attempts");
	delete tree;
}

void testOrderStatisticsAndStress()
{
	std::cout << "--- Testing Order Statistics (kth, rank, countInRange) & Validator Stress ---" << std::endl;

	// 1. Ascending input (1..100)
	AVLTree* ascTree = new AVLTree();
	for (int i = 1; i <= 100; i++)
	{
		bool ok = ascTree->insert(i);
		if (!ok || !ascTree->isValid())
		{
			check(false, "Ascending insert validity");
			break;
		}
	}
	check(ascTree->isValid() && ascTree->getSize(ascTree->getRoot()) == 100, "Ascending 100 nodes valid");

	// 2. Descending input (100..1)
	AVLTree* descTree = new AVLTree();
	for (int i = 100; i >= 1; i--)
	{
		bool ok = descTree->insert(i);
		if (!ok || !descTree->isValid())
		{
			check(false, "Descending insert validity");
			break;
		}
	}
	check(descTree->isValid() && descTree->getSize(descTree->getRoot()) == 100, "Descending 100 nodes valid");

	// 3. Random operations + order statistics verified against sorted reference array after EVERY operation
	AVLTree* randTree = new AVLTree();
	int refArr[200];
	int refCount = 0;
	std::srand(42);

	bool allValid = true;
	bool allOrderStatsMatch = true;
	bool noEventsDropped = true;

	for (int step = 0; step < 150; step++)
	{
		int val = (std::rand() % 80) + 1;
		if (step % 3 != 2 || refCount == 0)
		{
			int prevCount = refCount;
			refCount = insertIntoSortedRef(refArr, refCount, val);
			bool expectedInserted = (refCount > prevCount);
			bool actualInserted = randTree->insert(val);
			if (actualInserted != expectedInserted)
				allValid = false;
		}
		else
		{
			int delVal = (std::rand() % 2 == 0) ? refArr[std::rand() % refCount] : ((std::rand() % 80) + 1);
			int prevCount = refCount;
			refCount = removeFromSortedRef(refArr, refCount, delVal);
			bool expectedRemoved = (refCount < prevCount);
			bool actualRemoved = randTree->remove(delVal);
			if (actualRemoved != expectedRemoved)
				allValid = false;
		}

		if (randTree->getEventLog().getDroppedCount() != 0)
			noEventsDropped = false;

		if (!randTree->isValid() || randTree->getSize(randTree->getRoot()) != refCount)
		{
			allValid = false;
			break;
		}

		// Verify kth for every 1..refCount and out of bounds
		if (randTree->kth(0) != nullptr || randTree->kth(-1) != nullptr || randTree->kth(refCount + 1) != nullptr)
			allOrderStatsMatch = false;

		for (int k = 1; k <= refCount; k++)
		{
			AVLNode* kthNode = randTree->kth(k);
			if (kthNode == nullptr || kthNode->key != refArr[k - 1])
			{
				allOrderStatsMatch = false;
				break;
			}
		}

		// Dense rank verification for every integer 0..85 (present keys, missing gaps, < min, > max)
		for (int q = 0; q <= 85; q++)
		{
			if (randTree->rank(q) != refRank(refArr, refCount, q))
			{
				allOrderStatsMatch = false;
				break;
			}
		}
	}

	check(allValid, "Random inserts/deletes maintain isValid() and size after every operation");
	check(allOrderStatsMatch, "kth and dense rank(0..85) match sorted reference array after every operation");
	check(noEventsDropped, "EventLog never drops events across 150+ operations");
	check(ascTree->countInRange(25, 75) == 51, "countInRange(25, 75) on 1..100 equals 51");
	int rangeLogCnt = ascTree->getEventLog().getCount();
	check(rangeLogCnt > 0 && ascTree->getEventLog().getEvent(rangeLogCnt - 1)->type == EVENT_DONE,
		"countInRange ends with EVENT_DONE");
	ascTree->rank(50);
	int rankLogCnt = ascTree->getEventLog().getCount();
	check(rankLogCnt > 0 && ascTree->getEventLog().getEvent(rankLogCnt - 1)->type == EVENT_DONE,
		"rank(50) ends with EVENT_DONE even on exact match");
	check(ascTree->countInRange(75, 25) == 0, "countInRange(75, 25) with low > high equals 0");

	delete ascTree;
	delete descTree;
	delete randTree;
}

void testValidatorDetectsCorruptions()
{
	std::cout << "--- Testing Validator Rejection of Corrupted Trees ---" << std::endl;
	AVLTree* tree = new AVLTree();
	tree->insert(50);
	tree->insert(30);
	tree->insert(70);
	check(tree->isValid(), "Base 3-node tree is valid");

	// Corrupt height
	tree->getRoot()->height = 99;
	check(!tree->isValid(), "Validator rejects wrong stored height");
	tree->getRoot()->height = 2;
	check(tree->isValid(), "Restored height is valid");

	// Corrupt size
	tree->getRoot()->size = 99;
	check(!tree->isValid(), "Validator rejects wrong stored size");
	tree->getRoot()->size = 3;
	check(tree->isValid(), "Restored size is valid");

	// Corrupt BST ordering
	tree->getRoot()->left->key = 80;
	check(!tree->isValid(), "Validator rejects BST ordering violation");
	tree->getRoot()->left->key = 30;
	check(tree->isValid(), "Restored key is valid");

	// Cycle detection (left child's left points back to root)
	tree->getRoot()->left->left = tree->getRoot();
	check(!tree->isValid(), "Validator rejects cycle without infinite recursion");
	tree->getRoot()->left->left = nullptr;

	// Shared node detection (right child's left points to left child)
	tree->getRoot()->right->left = tree->getRoot()->left;
	check(!tree->isValid(), "Validator rejects shared node (DAG)");
	tree->getRoot()->right->left = nullptr;
	check(tree->isValid(), "Tree valid after clearing cycle/shared pointers");

	delete tree;
}

void testSaveLoadAndSnapshotUndo()
{
	std::cout << "--- Testing Save/Load Round-Trip, Failed Load Safety, and Snapshot Undo ---" << std::endl;
	SaveManager saveMgr;
	AVLTree* tree = new AVLTree();
	int keys[7] = { 50, 30, 70, 20, 40, 60, 80 };
	for (int i = 0; i < 7; i++)
		tree->insert(keys[i]);

	// Snapshot undo test
	char snapBuf[2048];
	int snapLen = 0;
	check(saveMgr.captureSnapshot(*tree, snapBuf, 2048, snapLen), "captureSnapshot succeeds");
	tree->remove(50);
	tree->insert(99);
	check(tree->getRoot()->key != 50, "Tree modified after remove(50) and insert(99)");
	check(saveMgr.restoreSnapshot(*tree, snapBuf), "restoreSnapshot (undo) succeeds");
	check(tree->isValid() && tree->getSize(tree->getRoot()) == 7 && tree->getRoot()->key == 50,
		"Snapshot undo restores exact original tree");

	// Failed snapshot leaves live tree untouched
	check(!saveMgr.restoreSnapshot(*tree, "50 90 # # 70 # #"), "Invalid BST snapshot rejected");
	check(!saveMgr.restoreSnapshot(*tree, "50 30 10 # # # #"), "Unbalanced AVL snapshot rejected");
	check(!saveMgr.restoreSnapshot(*tree, "corrupted_text"), "Malformed text snapshot rejected");
	check(tree->isValid() && tree->getSize(tree->getRoot()) == 7 && tree->getRoot()->key == 50,
		"Live tree untouched after failed restoreSnapshot calls");

	// Unchecked snapshot restore for Level 3.3 / Sandbox manual-rotation states
	check(saveMgr.restoreSnapshotUnchecked(*tree, "50 30 10 # # # #"), "restoreSnapshotUnchecked accepts unbalanced structural BST");
	check(tree->getSize(tree->getRoot()) == 3 && !tree->isBalanced(), "Unchecked snapshot restored 3-node unbalanced tree");
	check(!saveMgr.restoreSnapshotUnchecked(*tree, "50 90 # # 70 # #"), "restoreSnapshotUnchecked still rejects non-BST ordering violation");
	check(saveMgr.restoreSnapshot(*tree, snapBuf), "Restored back to 7-node balanced tree");

	// File save/load round trip
	const char* testTreeFile = "test_tree_save.txt";
	check(saveMgr.saveTree(testTreeFile, *tree), "saveTree succeeds");

	AVLTree* loadedTree = new AVLTree();
	check(saveMgr.loadTree(testTreeFile, *loadedTree), "loadTree succeeds");
	check(loadedTree->isValid() && loadedTree->getSize(loadedTree->getRoot()) == 7 &&
		loadedTree->getRoot()->key == 50, "Loaded tree matches saved tree and is valid");

	// Failed file load leaves live tree untouched
	const char* badTreeFile = "test_bad_tree.txt";
	{
		std::fstream badOut;
		badOut.open(badTreeFile, std::ios::out | std::ios::trunc);
		badOut << "50 30 10 # # # #" << std::endl;
		badOut.close();
	}
	check(!saveMgr.loadTree(badTreeFile, *loadedTree), "loadTree rejects unbalanced tree file");
	check(loadedTree->isValid() && loadedTree->getSize(loadedTree->getRoot()) == 7 &&
		loadedTree->getRoot()->key == 50, "Live tree untouched after failed loadTree");

	// Full GameSaveData save/load round trip (including V3 MaxHeap state)
	const char* testGameFile = "test_game_save.txt";
	GameSaveData outData;
	outData.unlockedLevels = 14;
	outData.randomSeed = 77777;
	outData.endlessBestScore = 1850;
	outData.stars[10] = 3;
	outData.bestScores[10] = 980;
	MaxHeap savedHeap;
	int hArr[5] = { 10, 40, 20, 50, 30 };
	savedHeap.buildMaxHeap(hArr, 5);
	check(saveMgr.saveGame(testGameFile, outData, *tree, savedHeap), "saveGame V3 succeeds");

	GameSaveData inData;
	AVLTree* loadedEndless = new AVLTree();
	MaxHeap loadedHeap;
	check(saveMgr.loadGame(testGameFile, inData, *loadedEndless, loadedHeap), "loadGame V3 succeeds");
	check(inData.unlockedLevels == 14 && inData.randomSeed == 77777 &&
		inData.endlessBestScore == 1850 && inData.stars[10] == 3 && inData.bestScores[10] == 980,
		"loadGame restores progress, stars, scores, and seed");
	check(loadedEndless->isValid() && loadedEndless->getSize(loadedEndless->getRoot()) == 7,
		"loadGame restores and validates endless tree");
	check(loadedHeap.isValid() && loadedHeap.getHeapSize() == 5 && loadedHeap.peekMax() == 50,
		"loadGame V3 restores and validates MaxHeap state");

	delete tree;
	delete loadedTree;
	delete loadedEndless;
}

void testManualRotationsAndSearch()
{
	std::cout << "--- Testing Manual Rotations (3.2/3.3), Unbalanced Build (3.1), and Search ---" << std::endl;
	AVLTree* manualTree = new AVLTree();
	manualTree->insertUnbalanced(30);
	manualTree->insertUnbalanced(10);
	manualTree->insertUnbalanced(20);
	check(!manualTree->isBalanced(), "insertUnbalanced (30, 10, 20) creates LR imbalance");
	check(manualTree->balanceFactor(manualTree->getRoot()) == 2, "Root 30 has BF = +2");

	// LR manual repair: first rotateLeft on child (id 2, key 10), then rotateRight on root (id 1, key 30)
	AVLNode* leftChild = manualTree->getRoot()->leftAVL();
	check(manualTree->rotateAtNode(leftChild->id, true), "Step 1 of LR: rotateLeft at node 10");
	check(!manualTree->isBalanced(), "Still unbalanced until second rotation");
	check(manualTree->rotateAtNode(manualTree->getRoot()->id, false), "Step 2 of LR: rotateRight at node 30");
	check(manualTree->isBalanced() && manualTree->isValid() && manualTree->validateSizes(),
		"Tree is balanced, valid, and size-valid after manual LR repair");
	check(manualTree->getRoot()->key == 20, "Root is 20 after manual LR repair");

	// Search test
	manualTree->resetStepCount();
	AVLNode* found = manualTree->search(10);
	check(found != nullptr && found->key == 10, "search(10) finds node 10");
	check(manualTree->getStepCount() == 2, "search(10) from root 20 takes 2 steps");
	check(manualTree->search(999) == nullptr, "search(999) returns nullptr");

	delete manualTree;
}

void testPhase3LevelLogicAndScoring()
{
	std::cout << "--- Testing Phase 3: ScoreSystem, LevelManager, and Levels 3.1 to 3.5 ---" << std::endl;

	ScoreSystem score;
	score.resetForLevel(5);
	// ceil(1.5 * 5) + 2 = 8 + 2 = 10
	check(score.getAlarmCapacity() == 10, "Alarm capacity for optimal=5 is ceil(7.5)+2 = 10");
	score.addSteps(5);
	check(score.calculateStars() == 3, "Steps <= optimal with 0 penalties gives 3 stars");
	check(score.calculateScore() == 950, "Score = 1000 - 10*5 = 950");
	score.markHintUsed();
	check(score.calculateStars() == 2, "Using hint caps 3 stars down to 2 stars");

	score.resetForLevel(8);
	// 1.25 * 8 = 10
	score.addSteps(8);
	score.applyWrongRotationPenalty(); // +2 alarm (total 10), +1 penalty, +50 penaltyPoints
	check(score.getAlarmSteps() == 10, "Wrong rotation adds +2 alarm steps");
	check(score.calculateStars() == 2, "Steps <= 1.25*optimal with 1 penalty gives 2 stars");
	check(score.calculateScore() == 1000 - 100 - 50, "Wrong rotation deducts 50 points plus alarm step cost");

	LevelManager* mgr = new LevelManager();
	check(CAMPAIGN_COUNT == 22, "CAMPAIGN table has 22 nodes (5 Act 1, 5 Act 2, 7 Act 3, 5 Act 4)");
	check(CAMPAIGN[0].act == ACT_1 && CAMPAIGN[0].implemented, "Act 1 is implemented");
	check(CAMPAIGN[5].act == ACT_2 && CAMPAIGN[5].implemented, "Act 2 is implemented");
	check(CAMPAIGN[10].levelId == 10 && CAMPAIGN[10].implemented, "Act 3 starts with 3.1 (id 10)");
	check(CAMPAIGN[16].levelId == 99 && CAMPAIGN[16].implemented, "Act 3 ends with Endless (id 99)");
	check(CAMPAIGN[17].act == ACT_4 && CAMPAIGN[17].implemented, "Act 4 is implemented");
	check(mgr->getLevelCount() == 22, "All 4 acts loaded all 22 levels (5 Act 1 + 5 Act 2 + 7 Act 3 + 5 Act 4)");

	// Test campaign progression via getNextLevelId(): 3.1 -> 3.2 -> 3.3 -> 3.4 -> 3.4B -> 3.5 -> 4.1 -> ... -> 4.5 -> -1
	mgr->startLevelById(10); check(mgr->getNextLevelId() == 11, "getNextLevelId(3.1) == 3.2 (11)");
	mgr->startLevelById(11); check(mgr->getNextLevelId() == 12, "getNextLevelId(3.2) == 3.3 (12)");
	mgr->startLevelById(12); check(mgr->getNextLevelId() == 13, "getNextLevelId(3.3) == 3.4 (13)");
	mgr->startLevelById(13); check(mgr->getNextLevelId() == 14, "getNextLevelId(3.4) == 3.4B (14)");
	mgr->startLevelById(14); check(mgr->getNextLevelId() == 15, "getNextLevelId(3.4B) == 3.5 (15)");
	mgr->startLevelById(15); check(mgr->getNextLevelId() == 20, "getNextLevelId(3.5) == 4.1 (20)");
	mgr->startLevelById(24); check(mgr->getNextLevelId() == -1, "getNextLevelId(4.5) == -1 (campaign complete)");
	mgr->startLevelById(99); check(mgr->getNextLevelId() == -1, "getNextLevelId(ENDLESS) == -1");
	check(!mgr->startLevelById(9999), "startLevelById(9999) returns false on unknown level ID");

	// Test Level 3.1 (Read the Badges, id 10)
	check(mgr->startLevelById(10), "Start Level 3.1 (id 10)");
	check(mgr->getUnbalancedTotal() == 3, "Level 3.1 has 3 unbalanced rooms");
	check(mgr->getScoreSystem().getOptimalSteps() == 3, "Level 3.1 optimal steps computed as 3");

	// Test Level 3.2 (Single Rotations, id 11) + expected pivot
	check(mgr->startLevelById(11), "Start Level 3.2 (id 11)");
	check(mgr->getExpectedPivotId() > 0, "Level 3.2 exposes lowest unbalanced pivot id");

	// Test Level 3.3 (Double Rotations, id 12) + expected pivot progression + undo during unbalanced step
	check(mgr->startLevelById(12), "Start Level 3.3 (id 12)");
	check(mgr->getExpectedPivotId() == 0, "Level 3.3 step 0 has no pivot before case identification");
	int dblCase = mgr->getExpectedDoubleCase();
	check(mgr->handleCaseIdentification(dblCase), "Level 3.3 accepts correct LR/RL case identification");
	int firstPivot = mgr->getExpectedPivotId();
	check(firstPivot > 0, "Level 3.3 step 1 exposes first rotation pivot id");
	check(mgr->handleManualRotation(firstPivot, dblCase == LR), "Level 3.3 step 1 rotation succeeds");
	check(mgr->undoLastAction(), "Level 3.3 undoLastAction restores unbalanced mid-stage snapshot via restoreSnapshotUnchecked");
	firstPivot = mgr->getExpectedPivotId();
	check(mgr->handleManualRotation(firstPivot, dblCase == LR), "Level 3.3 step 1 rotation re-executed after undo");
	int secondPivot = mgr->getExpectedPivotId();
	check(secondPivot > 0, "Level 3.3 step 2 exposes second rotation pivot id");
	check(mgr->handleManualRotation(secondPivot, dblCase == RL), "Level 3.3 step 2 rotation completes stage");

	// Test Level 3.4 (Prediction does not modify live tree, id 13)
	check(mgr->startLevelById(13), "Start Level 3.4 (id 13)");
	int sizeBeforePredict = mgr->getTree()->getSize(mgr->getTree()->getRoot());
	int expectedRot = mgr->getExpectedPredictionRot();
	check(mgr->getTree()->getSize(mgr->getTree()->getRoot()) == sizeBeforePredict,
		"Computing rotation prediction does not change live tree size");
	check(mgr->handleRotationPrediction(expectedRot), "Correct rotation prediction accepted");

	// Test Level 3.4B (Architect's Gauntlet, id 14)
	check(mgr->startLevelById(14), "Start Level 3.4B (id 14)");
	check(mgr->getExpectedPredictionRot() != 0, "Level 3.4B computes expected prediction rotation");

	// Test Level 3.5 Boss (k-th most valuable mapping = size - k + 1, id 15)
	check(mgr->startLevelById(15), "Start Level 3.5 Boss (id 15)");
	int bossTreeSize = mgr->getBossTotalSize();
	int kVal = mgr->getCurrentKMostValuable();
	check(mgr->getCurrentTargetSmallestIndex() == bossTreeSize - kVal + 1,
		"Boss maps k-th most valuable to (size - k + 1)-th smallest");
	check(mgr->getBossNextExpectedNodeKey() > 0, "Boss exposes next expected node key");
	check(mgr->isBossSizeCheckPassed(), "Boss subtree size check passes");
	while (!mgr->isLevelWon() && !mgr->isLevelFailed())
	{
		check(mgr->handleBossKthAutoStep(), "Boss O(log n) step succeeds");
	}
	check(mgr->isLevelWon(), "Boss Level 3.5 won in O(log n) steps");

	// Test Endless Survival (id 99)
	check(mgr->startLevelById(99), "Start Endless Survival (id 99)");
	check(mgr->getCurrentLevelDef() != nullptr && mgr->getCurrentLevelDef()->mode == LEVEL_MODE_ENDLESS, "Endless mode active");

	// Audit 6.1: Double rotation logs 2 EVENT_ROTATE events (child + pivot)
	AVLTree* auditTree = new AVLTree();
	auditTree->insert(30);
	auditTree->insert(10);
	auditTree->insert(20); // LR
	int rotEvents = 0;
	for (int i = 0; i < auditTree->getEventLog().getCount(); i++)
	{
		const AVLTreeEvent* ev = auditTree->getEventLog().getEvent(i);
		if (ev != nullptr && ev->type == EVENT_ROTATE)
		{
			rotEvents++;
		}
	}
	check(rotEvents == 2, "Audit 6.1: LR double rotation logs both child and pivot EVENT_ROTATE");

	// Audit 6.2 & 6.4: Two-child delete logs successor walk & missing remove returns false
	auditTree->insert(25);
	auditTree->insert(35);
	check(!auditTree->remove(9999), "Audit 6.4: remove(missing) returns false");
	check(auditTree->remove(20), "Audit 6.4: remove(present) returns true");
	int visitEvents = 0;
	for (int i = 0; i < auditTree->getEventLog().getCount(); i++)
	{
		const AVLTreeEvent* ev = auditTree->getEventLog().getEvent(i);
		if (ev != nullptr && ev->type == EVENT_VISIT)
		{
			visitEvents++;
		}
	}
	check(visitEvents >= 2, "Audit 6.2: two-child delete logs successor EVENT_VISIT walk");

	// Audit 6.3: countInRange clears prior log and emits single EVENT_DONE
	int rangeCount = auditTree->countInRange(10, 35);
	check(rangeCount == 4, "Audit 6.3: countInRange returns exact count");
	int doneEvents = 0;
	for (int i = 0; i < auditTree->getEventLog().getCount(); i++)
	{
		const AVLTreeEvent* ev = auditTree->getEventLog().getEvent(i);
		if (ev != nullptr && ev->type == EVENT_DONE)
		{
			doneEvents++;
		}
	}
	check(doneEvents == 1, "Audit 6.3: countInRange emits exactly 1 EVENT_DONE");

	// Audit 6.5: AnimationController scrubber progress parity
	LayoutEngine layout;
	layout.computeLayout(*auditTree, 400.0f, 100.0f, 48.0f, 70.0f);
	AnimationController anim;
	anim.startOperationAnimation(layout, auditTree->getEventLog());
	int totalEv = auditTree->getEventLog().getCount();
	if (totalEv > 1)
	{
		anim.stepForward(auditTree->getEventLog());
		float expectedP = static_cast<float>(anim.getCurrentEventIndex()) / static_cast<float>(totalEv - 1);
		check(std::fabs(anim.getScrubberProgress() - expectedP) < 0.001f,
			"Audit 6.5: scrubber progress matches currentEventIndex / (totalEvents - 1)");
	}

	delete auditTree;
	delete mgr;
}

void testInheritanceAndParentPointers()
{
	std::cout << "--- Testing AVLTree : BST Polymorphism & Parent-Pointer Consistency ---" << std::endl;

	BST* poly = new AVLTree();
	for (int k = 1; k <= 15; k++)
	{
		check(poly->insert(k), "BST* -> AVLTree::insert succeeds");
	}
	check(poly->getHeight() <= 5, "BST* -> AVLTree stays O(log n) height on sorted input");

	TreeNode* rootNode = poly->getRoot();
	check(rootNode != nullptr && rootNode->parent == nullptr, "AVL root via TreeNode* has null parent");
	check(TreeNode::countnodes(rootNode) == 15, "Base TreeNode::countnodes works directly on AVLNode links");

	Nodearray inIds;
	TreeNode::inorder_recursive(rootNode, inIds);
	check(inIds.getsize() == 15, "Base TreeNode::inorder_recursive traverses all 15 AVL nodes");

	TreeNode* found = poly->search(11);
	check(found != nullptr && found->key == 11, "BST* -> AVLTree::search finds key 11");
	TreeNode* minNode = poly->findMin();
	check(minNode != nullptr && minNode->key == 1, "BST* -> AVLTree::findMin returns 1");

	check(poly->remove(8), "BST* -> AVLTree::remove(8) succeeds");
	char buf[2048];
	int len = 0;
	check(poly->serializeToBuffer(buf, 2048, len), "BST* -> AVLTree::serializeToBuffer succeeds");
	check(poly->remove(4), "BST* -> AVLTree::remove(4) succeeds");
	check(poly->restoreFromBuffer(buf), "BST* -> AVLTree::restoreFromBuffer restores snapshot");
	check(poly->search(4) != nullptr && poly->search(8) == nullptr, "Snapshot restored exact keys via BST*");

	AVLTree* asAvl = static_cast<AVLTree*>(poly);
	check(asAvl->isValid() && asAvl->isBalanced() && asAvl->validateSizes(),
		"AVLTree valid (including parent pointers) after polymorphic ops");

	AVLNode* lc = asAvl->getRoot()->leftAVL();
	TreeNode* origParent = lc->parent;
	lc->parent = nullptr;
	check(!asAvl->isValid(), "Validator rejects corrupted child->parent pointer");
	lc->parent = origParent;
	check(asAvl->isValid(), "Validator passes once parent pointer restored");

	delete poly;
}

int main()
{
	std::cout << "====================================================" << std::endl;
	std::cout << "  VAULT HEIST - ACT 3 AVL MODEL UNIT TEST SUITE" << std::endl;
	std::cout << "====================================================" << std::endl;

	testRotations();
	testDeletionsAndStepCounting();
	testDuplicates();
	testOrderStatisticsAndStress();
	testValidatorDetectsCorruptions();
	testSaveLoadAndSnapshotUndo();
	testManualRotationsAndSearch();
	testPhase3LevelLogicAndScoring();
	testInheritanceAndParentPointers();

	std::cout << "====================================================" << std::endl;
	std::cout << "  Checks run: " << totalChecks
		<< " | Passed: " << passedChecks
		<< " | Failed: " << failedChecks << std::endl;
	std::cout << "====================================================" << std::endl;

	return failedChecks == 0 ? 0 : 1;
}
