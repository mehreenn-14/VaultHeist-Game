#include <iostream>
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <iomanip>
#include <string>
#include "core/avl.h"
#include "core/bst.h"

static double elapsedMs(std::clock_t start, std::clock_t end)
{
	return (static_cast<double>(end - start) * 1000.0) / static_cast<double>(CLOCKS_PER_SEC);
}

static unsigned int gLcgState = 1337u;
static void lcgSeed(unsigned int seed) { gLcgState = (seed != 0u) ? seed : 1u; }
static unsigned int lcgNext()
{
	gLcgState = gLcgState * 1664525u + 1013904223u;
	return gLcgState;
}

static void generateUniqueRandomKeys(int* keys, int n, unsigned int seed)
{
	lcgSeed(seed);
	for (int i = 0; i < n; i++)
	{
		keys[i] = i + 1;
	}
	for (int i = n - 1; i > 0; i--)
	{
		int j = static_cast<int>(lcgNext() % static_cast<unsigned int>(i + 1));
		int tmp = keys[i];
		keys[i] = keys[j];
		keys[j] = tmp;
	}
}

void runExperimentForN(int n, AVLTree* sortedAvl, AVLTree* randomAvl, BST* sortedBst, BST* randomBst, int* randomKeys)
{
	generateUniqueRandomKeys(randomKeys, n, 1337u + static_cast<unsigned int>(n));
	int buildReps = (n <= 100) ? 100 : ((n <= 1000) ? 15 : 1);

	// 1. Sorted Insertion (1 .. n) on AVLTree and plain BST
	int sortedAvlHeight = 0;
	int sortedInsertRotations = 0;
	std::clock_t startSortedAvlIns = std::clock();
	for (int r = 0; r < buildReps; r++)
	{
		sortedAvl->clear();
		sortedAvl->setEventRecording(false);
		for (int i = 1; i <= n; i++)
		{
			sortedAvl->insert(i);
		}
	}
	std::clock_t endSortedAvlIns = std::clock();
	sortedAvlHeight = sortedAvl->getHeight(sortedAvl->getRoot());
	sortedInsertRotations = sortedAvl->getRotationCount();
	double sortedAvlInsMs = elapsedMs(startSortedAvlIns, endSortedAvlIns) / static_cast<double>(buildReps);

	sortedBst->clear();
	sortedBst->setEventRecording(false);
	std::clock_t startSortedBstIns = std::clock();
	for (int i = 1; i <= n; i++)
	{
		sortedBst->insert(i);
	}
	std::clock_t endSortedBstIns = std::clock();
	int sortedBstHeight = sortedBst->getHeight();
	double sortedBstInsMs = elapsedMs(startSortedBstIns, endSortedBstIns);

	// 2. Random Insertion (n unique keys) on AVLTree and plain BST
	std::clock_t startRandAvlIns = std::clock();
	for (int r = 0; r < buildReps; r++)
	{
		randomAvl->clear();
		randomAvl->setEventRecording(false);
		for (int i = 0; i < n; i++)
		{
			randomAvl->insert(randomKeys[i]);
		}
	}
	std::clock_t endRandAvlIns = std::clock();
	int randomAvlHeight = randomAvl->getHeight(randomAvl->getRoot());
	int randomInsertRotations = randomAvl->getRotationCount();
	double randAvlInsMs = elapsedMs(startRandAvlIns, endRandAvlIns) / static_cast<double>(buildReps);

	std::clock_t startRandBstIns = std::clock();
	for (int r = 0; r < buildReps; r++)
	{
		randomBst->clear();
		randomBst->setEventRecording(false);
		for (int i = 0; i < n; i++)
		{
			randomBst->insert(randomKeys[i]);
		}
	}
	std::clock_t endRandBstIns = std::clock();
	int randomBstHeight = randomBst->getHeight();
	double randBstInsMs = elapsedMs(startRandBstIns, endRandBstIns) / static_cast<double>(buildReps);

	// 3. 10,000 Uniform Random Searches (average comparisons/steps and time)
	const int SEARCH_TRIALS = 10000;
	lcgSeed(9001u + static_cast<unsigned int>(n));
	sortedAvl->resetStepCount();
	std::clock_t startSortedAvlSearch = std::clock();
	for (int q = 0; q < SEARCH_TRIALS; q++)
	{
		int target = static_cast<int>(lcgNext() % static_cast<unsigned int>(n)) + 1;
		sortedAvl->search(target);
	}
	std::clock_t endSortedAvlSearch = std::clock();
	double avgStepsSortedAvl = static_cast<double>(sortedAvl->getComparisonCount()) / static_cast<double>(SEARCH_TRIALS);
	double sortedAvlSearchMs = elapsedMs(startSortedAvlSearch, endSortedAvlSearch);

	lcgSeed(9001u + static_cast<unsigned int>(n));
	randomAvl->resetStepCount();
	std::clock_t startRandAvlSearch = std::clock();
	for (int q = 0; q < SEARCH_TRIALS; q++)
	{
		int target = static_cast<int>(lcgNext() % static_cast<unsigned int>(n)) + 1;
		randomAvl->search(target);
	}
	std::clock_t endRandAvlSearch = std::clock();
	double avgStepsRandAvl = static_cast<double>(randomAvl->getComparisonCount()) / static_cast<double>(SEARCH_TRIALS);
	double randAvlSearchMs = elapsedMs(startRandAvlSearch, endRandAvlSearch);

	lcgSeed(9001u + static_cast<unsigned int>(n));
	sortedBst->resetStepCount();
	std::clock_t startSortedBstSearch = std::clock();
	for (int q = 0; q < SEARCH_TRIALS; q++)
	{
		int target = static_cast<int>(lcgNext() % static_cast<unsigned int>(n)) + 1;
		sortedBst->search(target);
	}
	std::clock_t endSortedBstSearch = std::clock();
	double avgStepsSortedBst = static_cast<double>(sortedBst->getComparisonCount()) / static_cast<double>(SEARCH_TRIALS);
	double sortedBstSearchMs = elapsedMs(startSortedBstSearch, endSortedBstSearch);

	lcgSeed(9001u + static_cast<unsigned int>(n));
	randomBst->resetStepCount();
	std::clock_t startRandBstSearch = std::clock();
	for (int q = 0; q < SEARCH_TRIALS; q++)
	{
		int target = static_cast<int>(lcgNext() % static_cast<unsigned int>(n)) + 1;
		randomBst->search(target);
	}
	std::clock_t endRandBstSearch = std::clock();
	double avgStepsRandBst = static_cast<double>(randomBst->getComparisonCount()) / static_cast<double>(SEARCH_TRIALS);
	double randBstSearchMs = elapsedMs(startRandBstSearch, endRandBstSearch);

	// 4. Order Statistics: 1,000 kth(k) queries on AVLTree::kth O(log n) vs BST::kthSmallest O(n)
	const int KTH_TRIALS = 1000;
	int kthAvlReps = (n <= 1000) ? 20 : 5;
	std::clock_t startAvlKth = std::clock();
	long long checksumAvl = 0;
	for (int r = 0; r < kthAvlReps; r++)
	{
		checksumAvl = 0;
		lcgSeed(7777u + static_cast<unsigned int>(n));
		for (int q = 0; q < KTH_TRIALS; q++)
		{
			int k = static_cast<int>(lcgNext() % static_cast<unsigned int>(n)) + 1;
			AVLNode* res = sortedAvl->kth(k);
			if (res != nullptr) checksumAvl += res->key;
		}
	}
	std::clock_t endAvlKth = std::clock();
	double avlKthMs = elapsedMs(startAvlKth, endAvlKth) / static_cast<double>(kthAvlReps);

	std::clock_t startBstKth = std::clock();
	long long checksumBst = 0;
	lcgSeed(7777u + static_cast<unsigned int>(n));
	for (int q = 0; q < KTH_TRIALS; q++)
	{
		int k = static_cast<int>(lcgNext() % static_cast<unsigned int>(n)) + 1;
		TreeNode* res = randomBst->kthSmallest(k);
		if (res != nullptr) checksumBst += res->key;
	}
	std::clock_t endBstKth = std::clock();
	double bstKthMs = elapsedMs(startBstKth, endBstKth);

	// 5. Deletions: average rotations per delete and maximum rotations in a single delete
	int totalSortedDelRot = 0;
	int maxSortedDelRot = 0;
	int delCount = n / 2;
	for (int i = 1; i <= delCount; i++)
	{
		int beforeRot = sortedAvl->getRotationCount();
		sortedAvl->remove(i);
		int deltaRot = sortedAvl->getRotationCount() - beforeRot;
		totalSortedDelRot += deltaRot;
		if (deltaRot > maxSortedDelRot)
		{
			maxSortedDelRot = deltaRot;
		}
	}

	int totalRandDelRot = 0;
	int maxRandDelRot = 0;
	for (int i = 0; i < delCount; i++)
	{
		int beforeRot = randomAvl->getRotationCount();
		randomAvl->remove(randomKeys[i]);
		int deltaRot = randomAvl->getRotationCount() - beforeRot;
		totalRandDelRot += deltaRot;
		if (deltaRot > maxRandDelRot)
		{
			maxRandDelRot = deltaRot;
		}
	}

	double avgSortedInsRot = static_cast<double>(sortedInsertRotations) / static_cast<double>(n);
	double avgRandInsRot = static_cast<double>(randomInsertRotations) / static_cast<double>(n);
	double avgSortedDelRot = static_cast<double>(totalSortedDelRot) / static_cast<double>(delCount);
	double avgRandDelRot = static_cast<double>(totalRandDelRot) / static_cast<double>(delCount);

	std::cout << std::fixed << std::setprecision(3);
	std::cout << "------------------------------------------------------------------------" << std::endl;
	std::cout << "N = " << n << " (Event Recording: OFF)" << std::endl;
	std::cout << "  [1] Final Height       | Sorted AVL: " << sortedAvlHeight
		<< " vs Sorted BST: " << sortedBstHeight
		<< " | Random AVL: " << randomAvlHeight
		<< " vs Random BST: " << randomBstHeight << std::endl;
	std::cout << "  [2] Build Time (ms)    | Sorted AVL: " << sortedAvlInsMs
		<< " ms vs Sorted BST: " << sortedBstInsMs
		<< " ms | Random AVL: " << randAvlInsMs
		<< " ms vs Random BST: " << randBstInsMs << " ms" << std::endl;
	std::cout << "  [3] 10,000 Searches    | Sorted AVL: " << avgStepsSortedAvl
		<< " cmp (" << sortedAvlSearchMs << " ms) vs Sorted BST: " << avgStepsSortedBst
		<< " cmp (" << sortedBstSearchMs << " ms)" << std::endl;
	std::cout << "                         | Random AVL: " << avgStepsRandAvl
		<< " cmp (" << randAvlSearchMs << " ms) vs Random BST: " << avgStepsRandBst
		<< " cmp (" << randBstSearchMs << " ms)" << std::endl;
	std::cout << "  [4] Insert Rotations   | Sorted Total: " << sortedInsertRotations
		<< " (Avg: " << avgSortedInsRot << "/op) | Random Total: " << randomInsertRotations
		<< " (Avg: " << avgRandInsRot << "/op)" << std::endl;
	std::cout << "  [5] Delete Rotations   | Sorted Avg: " << avgSortedDelRot
		<< "/op (Max/del: " << maxSortedDelRot << ") | Random Avg: " << avgRandDelRot
		<< "/op (Max/del: " << maxRandDelRot << ")" << std::endl;
	std::cout << "  [6] 1,000 kth Queries  | AVL::kth O(log n): " << avlKthMs
		<< " ms | BST::kthSmallest O(n): " << bstKthMs
		<< " ms [Checksums: " << (checksumAvl == checksumBst ? "MATCH" : "DIFF") << "]" << std::endl;
}

int main()
{
	std::cout << "========================================================================" << std::endl;
	std::cout << "  VAULT HEIST - SECTION 10 AVL vs PLAIN BST BENCHMARK & ANALYSIS SUITE" << std::endl;
	std::cout << "========================================================================" << std::endl;

	AVLTree* sortedAvl = new AVLTree();
	AVLTree* randomAvl = new AVLTree();
	BST* sortedBst = new BST();
	BST* randomBst = new BST();
	int* randomKeys = new int[10005];

	int sizes[3] = { 100, 1000, 10000 };
	for (int i = 0; i < 3; i++)
	{
		runExperimentForN(sizes[i], sortedAvl, randomAvl, sortedBst, randomBst, randomKeys);
	}

	std::cout << "========================================================================" << std::endl;

	delete[] randomKeys;
	delete sortedAvl;
	delete randomAvl;
	delete sortedBst;
	delete randomBst;
	return 0;
}
