#include <iostream>
#include <cstdlib>
#include <string>
#include "core/bst.h"
#include "engine/LevelManager.h"

static int gPassed = 0;
static int gFailed = 0;

static void check(bool condition, const char* name)
{
	if (condition)
	{
		gPassed++;
	}
	else
	{
		gFailed++;
		std::cerr << "[FAIL] " << name << std::endl;
	}
}

static void testInsertSearchAndDuplicates()
{
	std::cout << "--- Testing BST Insert, Search, Step/Comparison Counts & Duplicate Rejection ---" << std::endl;

	BST bst;
	int keys[7] = { 50, 30, 70, 20, 40, 60, 80 };
	for (int i = 0; i < 7; i++)
	{
		check(bst.insert(keys[i]), "BST insert unique key succeeds");
	}
	check(bst.isValid() && bst.countNodes() == 7 && bst.getHeight() == 3,
		"7-node balanced BST is valid with height 3");

	// Duplicate rejection
	check(!bst.insert(40), "BST rejects duplicate key 40");
	bool foundDupEv = false;
	for (int i = 0; i < bst.getEventLog().getCount(); i++)
	{
		if (bst.getEventLog().getEvent(i)->type == EVENT_DUPLICATE)
			foundDupEv = true;
	}
	check(foundDupEv && bst.countNodes() == 7 && bst.isValid(),
		"Duplicate insert emits EVENT_DUPLICATE and leaves BST unchanged");

	// Search hit and miss
	bst.resetStepCount();
	TreeNode* hit = bst.search(60);
	check(hit != nullptr && hit->key == 60 && bst.getStepCount() == 3 && bst.getComparisonCount() == 3,
		"BST search(60) finds node in 3 steps and 3 comparisons");

	bst.resetStepCount();
	TreeNode* miss = bst.search(99);
	check(miss == nullptr && bst.getStepCount() == 3,
		"BST search(99) returns nullptr after 3 steps");
}

static void testDeletionsAllCases()
{
	std::cout << "--- Testing BST Deletions (Leaf, 1-Left, 1-Right, 2-Children, Root, Missing) ---" << std::endl;

	BST bst;
	int keys[8] = { 50, 30, 70, 20, 40, 60, 80, 10 };
	for (int i = 0; i < 8; i++) bst.insert(keys[i]);
	check(bst.isValid() && bst.countNodes() == 8, "8-node BST setup valid");

	// 1. Missing key
	check(!bst.remove(999) && bst.countNodes() == 8 && bst.isValid(),
		"Removing missing key returns false and preserves BST");

	// 2. Leaf deletion (40)
	check(bst.remove(40) && bst.search(40) == nullptr && bst.countNodes() == 7 && bst.isValid(),
		"Leaf deletion remove(40) succeeds");

	// 3. 1-left-child deletion (20 has only left child 10)
	check(bst.remove(20) && bst.search(20) == nullptr && bst.search(10) != nullptr &&
		bst.countNodes() == 6 && bst.isValid(),
		"1-left-child deletion remove(20) splices child 10 cleanly");

	// 4. 1-right-child deletion: remove 60 (leaf), then 70 has only right child 80 -> remove 70
	check(bst.remove(60) && bst.remove(70) && bst.search(70) == nullptr &&
		bst.search(80) != nullptr && bst.countNodes() == 4 && bst.isValid(),
		"1-right-child deletion remove(70) splices child 80 cleanly");

	// 5. 2-children root deletion on a fresh 7-node BST
	BST rootBst;
	int rKeys[7] = { 50, 30, 70, 20, 40, 60, 80 };
	for (int i = 0; i < 7; i++) rootBst.insert(rKeys[i]);
	check(rootBst.remove(50) && rootBst.getRoot() != nullptr && rootBst.getRoot()->key == 60 &&
		rootBst.countNodes() == 6 && rootBst.isValid(),
		"2-children root deletion replaces root 50 with inorder successor 60");
}

static void testSuccessorPredecessorMinMax()
{
	std::cout << "--- Testing BST Min, Max, Successor & Predecessor ---" << std::endl;

	BST bst;
	int sorted[7] = { 20, 30, 40, 50, 60, 70, 80 };
	int insertOrder[7] = { 50, 30, 70, 20, 40, 60, 80 };
	for (int i = 0; i < 7; i++) bst.insert(insertOrder[i]);

	check(bst.findMin() != nullptr && bst.findMin()->key == 20, "findMin returns 20");
	check(bst.findMax() != nullptr && bst.findMax()->key == 80, "findMax returns 80");

	check(bst.predecessor(20) == nullptr, "Minimum key 20 has no predecessor");
	check(bst.successor(80) == nullptr, "Maximum key 80 has no successor");

	bool allSuccPredOk = true;
	for (int i = 0; i < 7; i++)
	{
		if (i > 0)
		{
			TreeNode* p = bst.predecessor(sorted[i]);
			if (p == nullptr || p->key != sorted[i - 1]) allSuccPredOk = false;
		}
		if (i + 1 < 7)
		{
			TreeNode* s = bst.successor(sorted[i]);
			if (s == nullptr || s->key != sorted[i + 1]) allSuccPredOk = false;
		}
	}
	check(allSuccPredOk, "Every key's successor and predecessor match sorted array order");

	// Non-existent key successor/predecessor (e.g. 45 -> pred 40, succ 50)
	TreeNode* p45 = bst.predecessor(45);
	TreeNode* s45 = bst.successor(45);
	check(p45 != nullptr && p45->key == 40 && s45 != nullptr && s45->key == 50,
		"Successor and predecessor work for query key 45 not present in tree");
}

static void testRangeQueryOrderStatsLCAAndSkewedSafety()
{
	std::cout << "--- Testing BST Range Query, kthSmallest, LCA & Iterative Skewed Safety ---" << std::endl;

	BST bst;
	int insertOrder[7] = { 50, 30, 70, 20, 40, 60, 80 };
	int sorted[7] = { 20, 30, 40, 50, 60, 70, 80 };
	for (int i = 0; i < 7; i++) bst.insert(insertOrder[i]);

	// Range query [30, 65] -> 30, 40, 50, 60
	Nodearray rangeRes;
	bst.rangeQuery(30, 65, rangeRes);
	int expRange[4] = { 30, 40, 50, 60 };
	bool rangeMatch = (rangeRes.getsize() == 4);
	for (int i = 0; i < 4 && rangeMatch; i++)
	{
		TreeNode* n = bst.findNodeById(rangeRes.getid(i));
		if (n == nullptr || n->key != expRange[i]) rangeMatch = false;
	}
	check(rangeMatch, "rangeQuery(30, 65) returns exact sorted keys [30, 40, 50, 60]");

	// Verify pruned subtree highlight and result highlight events were emitted
	bool hasSkippedHighlight = false;
	bool hasResultHighlight = false;
	for (int i = 0; i < bst.getEventLog().getCount(); i++)
	{
		const AVLTreeEvent* ev = bst.getEventLog().getEvent(i);
		if (ev->type == EVENT_HIGHLIGHT_SUBTREE && ev->mode == HIGHLIGHT_SKIPPED)
			hasSkippedHighlight = true;
		if (ev->type == EVENT_HIGHLIGHT_SUBTREE && ev->mode == HIGHLIGHT_RESULT)
			hasResultHighlight = true;
	}
	check(hasSkippedHighlight && hasResultHighlight,
		"rangeQuery logs both HIGHLIGHT_SKIPPED (pruned subtrees) and HIGHLIGHT_RESULT");

	// Empty range (lo > hi)
	Nodearray emptyRange;
	bst.rangeQuery(70, 30, emptyRange);
	check(emptyRange.getsize() == 0, "rangeQuery(70, 30) with lo > hi returns 0 elements");

	// kthSmallest for k = 1..7 and out-of-bounds
	check(bst.kthSmallest(0) == nullptr && bst.kthSmallest(-2) == nullptr && bst.kthSmallest(8) == nullptr,
		"kthSmallest rejects out-of-bounds k <= 0 and k > n");
	bool allKthOk = true;
	for (int k = 1; k <= 7; k++)
	{
		TreeNode* kn = bst.kthSmallest(k);
		if (kn == nullptr || kn->key != sorted[k - 1]) allKthOk = false;
	}
	check(allKthOk, "kthSmallest(1..7) returns exact k-th key");

	// BST LCA
	TreeNode* lca1 = bst.lca(20, 40);
	TreeNode* lca2 = bst.lca(20, 80);
	check(lca1 != nullptr && lca1->key == 30 && lca2 != nullptr && lca2->key == 50,
		"BST::lca finds O(h) split ancestor");

	// Iterative safety on a 1,500-node degenerate skewed BST (sorted insertion 1..1500)
	BST skewed;
	skewed.setEventRecording(false);
	for (int i = 1; i <= 1500; i++)
	{
		skewed.insert(i);
	}
	check(skewed.countNodes() == 1500 && skewed.getHeight() == 1500 && skewed.isValid(),
		"1,500-node degenerate skewed BST inserts and validates iteratively without stack overflow");
	TreeNode* k1200 = skewed.kthSmallest(1200);
	check(k1200 != nullptr && k1200->key == 1200,
		"Iterative kthSmallest(1200) succeeds on 1,500-node degenerate skewed BST");
	skewed.clear();
	check(skewed.countNodes() == 0, "Iterative destroyTree clears 1,500-node skewed BST cleanly");
}

static void testValidatorAndSerialization()
{
	std::cout << "--- Testing BST Validator & Serialization Round-Trip ---" << std::endl;

	BST bst;
	int keys[7] = { 50, 30, 70, 20, 40, 60, 80 };
	for (int i = 0; i < 7; i++) bst.insert(keys[i]);

	// Corrupt deep BST ordering (left->right child 40 changed to 55, which is > root 50!)
	bst.getRoot()->left->right->key = 55;
	check(!bst.isValid(), "BST::isValid rejects global BST range violation (55 in left subtree of 50)");
	bst.getRoot()->left->right->key = 40;
	check(bst.isValid(), "BST::isValid passes after restoring key 40");

	// Serialize and restore
	char buf[1024];
	int len = 0;
	check(bst.serializeToBuffer(buf, 1024, len), "BST::serializeToBuffer succeeds");
	BST restored;
	check(restored.restoreFromBuffer(buf), "BST::restoreFromBuffer succeeds");
	check(restored.isValid() && restored.countNodes() == 7 && restored.getRoot()->key == 50,
		"Restored BST matches original 7-node BST");

	// Reject non-BST snapshot in restoreFromBuffer
	check(!restored.restoreFromBuffer("50 90 # # 70 # #"),
		"BST::restoreFromBuffer rejects snapshot that violates BST ordering");
	check(restored.isValid() && restored.countNodes() == 7 && restored.getRoot()->key == 50,
		"Failed restoreFromBuffer leaves live BST untouched");
}

static void testAct2LevelsInLevelManager()
{
	std::cout << "--- Testing Act 2 Levels (2.1 to 2.5 Boss) in LevelManager ---" << std::endl;
	LevelManager lm;
	int act2Ids[5] = { 6, 7, 8, 9, 17 };
	for (int i = 0; i < 5; i++)
	{
		check(lm.getLevelDefById(act2Ids[i]) != nullptr, "Act 2 level definition loaded");
	}
	check(lm.startLevelById(6), "Start Level 2.1 (Search Heist)");
	check(lm.startLevelById(7), "Start Level 2.2 (Stash Loot)");
	check(lm.startLevelById(8), "Start Level 2.3 (Steal and Collapse)");
	check(lm.startLevelById(9), "Start Level 2.4 (Range Raid)");
	check(lm.startLevelById(17), "Start Level 2.5 Boss (The Lazy Architect)");
}

int main()
{
	std::cout << "====================================================" << std::endl;
	std::cout << "  VAULT HEIST - ACT 2 BST MODEL UNIT TEST SUITE" << std::endl;
	std::cout << "====================================================" << std::endl;

	testInsertSearchAndDuplicates();
	testDeletionsAllCases();
	testSuccessorPredecessorMinMax();
	testRangeQueryOrderStatsLCAAndSkewedSafety();
	testValidatorAndSerialization();
	testAct2LevelsInLevelManager();

	std::cout << "====================================================" << std::endl;
	std::cout << "  Passed: " << gPassed << " | Failed: " << gFailed << std::endl;
	std::cout << "====================================================" << std::endl;
	return (gFailed == 0) ? 0 : 1;
}
