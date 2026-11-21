#include <iostream>
#include <fstream>
#include <cstdlib>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <string>
#include "avl.h"
using namespace std;

using HighResClock = std::chrono::high_resolution_clock;

static double elapsedMs(HighResClock::time_point start, HighResClock::time_point end)
{
	return std::chrono::duration<double, std::milli>(end - start).count();
}

// Helper for teammates's plain BST O(n) inorder kth scan hook
int inorderKthScanSimulatedOnNodes(AVLNode* node, int& counter, int targetK)
{
	if (node == nullptr)
	{
		return -1;
	}
	int leftVal = inorderKthScanSimulatedOnNodes(node->left, counter, targetK);
	if (counter == targetK)
	{
		return leftVal;
	}
	counter++;
	if (counter == targetK)
	{
		return node->key;
	}
	return inorderKthScanSimulatedOnNodes(node->right, counter, targetK);
}

void runExperimentForN(int n, AVLTree* sortedTree, AVLTree* randomTree, int* randomKeys)
{
	srand(1337 + n);
	for (int i = 0; i < n; i++)
	{
		randomKeys[i] = (rand() * 32768 + rand()) % (n * 10 + 100) + 1;
	}

	// 1. Sorted Insertion (1 .. n)
	sortedTree->clear();
	sortedTree->setEventRecording(false);
	HighResClock::time_point startSortedIns = HighResClock::now();
	for (int i = 1; i <= n; i++)
	{
		sortedTree->insert(i);
	}
	HighResClock::time_point endSortedIns = HighResClock::now();
	int sortedHeight = sortedTree->getHeight(sortedTree->getRoot());
	int sortedInsertRotations = sortedTree->getRotationCount();
	double sortedInsMs = elapsedMs(startSortedIns, endSortedIns);

	// 2. Random Insertion (n keys)
	randomTree->clear();
	randomTree->setEventRecording(false);
	int uniqueInserted = 0;
	HighResClock::time_point startRandIns = HighResClock::now();
	for (int i = 0; i < n; i++)
	{
		if (randomTree->insert(randomKeys[i]))
		{
			uniqueInserted++;
		}
	}
	// Top up so randomTree has exactly n nodes
	int filler = n * 10 + 500;
	while (uniqueInserted < n)
	{
		if (randomTree->insert(filler))
		{
			uniqueInserted++;
		}
		filler += 3;
	}
	HighResClock::time_point endRandIns = HighResClock::now();
	int randomHeight = randomTree->getHeight(randomTree->getRoot());
	int randomInsertRotations = randomTree->getRotationCount();
	double randInsMs = elapsedMs(startRandIns, endRandIns);

	// 3. 10,000 Random Searches (average comparisons/steps and time)
	const int SEARCH_TRIALS = 10000;
	sortedTree->resetStepCount();
	HighResClock::time_point startSortedSearch = HighResClock::now();
	for (int q = 0; q < SEARCH_TRIALS; q++)
	{
		int target = (q % n) + 1;
		sortedTree->search(target);
	}
	HighResClock::time_point endSortedSearch = HighResClock::now();
	double avgStepsSortedSearch = static_cast<double>(sortedTree->getComparisonCount()) / static_cast<double>(SEARCH_TRIALS);
	double sortedSearchMs = elapsedMs(startSortedSearch, endSortedSearch);

	randomTree->resetStepCount();
	HighResClock::time_point startRandSearch = HighResClock::now();
	for (int q = 0; q < SEARCH_TRIALS; q++)
	{
		int target = randomKeys[q % n];
		randomTree->search(target);
	}
	HighResClock::time_point endRandSearch = HighResClock::now();
	double avgStepsRandSearch = static_cast<double>(randomTree->getComparisonCount()) / static_cast<double>(SEARCH_TRIALS);
	double randSearchMs = elapsedMs(startRandSearch, endRandSearch);

	// 4. Order Statistics: 1,000 kth(k) queries on AVL O(log n) vs O(n) Inorder Scan (BST hook)
	const int KTH_TRIALS = 1000;
	HighResClock::time_point startAvlKth = HighResClock::now();
	int checksumAvl = 0;
	for (int q = 0; q < KTH_TRIALS; q++)
	{
		int k = (q % n) + 1;
		AVLNode* res = sortedTree->kth(k);
		if (res != nullptr) checksumAvl += res->key;
	}
	HighResClock::time_point endAvlKth = HighResClock::now();
	double avlKthMs = elapsedMs(startAvlKth, endAvlKth);

	// TEAMMATE BST HOOK: Replace inorderKthScanSimulatedOnNodes with teammate's BST::kthSmallest(k) when merging Act 2
	HighResClock::time_point startInorderKth = HighResClock::now();
	int checksumInorder = 0;
	for (int q = 0; q < KTH_TRIALS; q++)
	{
		int k = (q % n) + 1;
		int cnt = 0;
		checksumInorder += inorderKthScanSimulatedOnNodes(sortedTree->getRoot(), cnt, k);
	}
	HighResClock::time_point endInorderKth = HighResClock::now();
	double inorderKthMs = elapsedMs(startInorderKth, endInorderKth);

	// 5. Deletions: average rotations per delete and maximum rotations in a single delete
	int totalSortedDelRot = 0;
	int maxSortedDelRot = 0;
	int delCount = n / 2;
	for (int i = 1; i <= delCount; i++)
	{
		int beforeRot = sortedTree->getRotationCount();
		sortedTree->remove(i);
		int deltaRot = sortedTree->getRotationCount() - beforeRot;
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
		int beforeRot = randomTree->getRotationCount();
		randomTree->remove(randomKeys[i]);
		int deltaRot = randomTree->getRotationCount() - beforeRot;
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

	cout << fixed << setprecision(3);
	cout << "------------------------------------------------------------" << endl;
	cout << "N = " << n << " (Event Recording: OFF)" << endl;
	cout << "  [1] Final Height       | Sorted AVL: " << sortedHeight
		<< " | Random AVL: " << randomHeight << " (Plain Sorted BST would be " << n << ")" << endl;
	cout << "  [2] Build Time (ms)    | Sorted AVL: " << sortedInsMs
		<< " ms | Random AVL: " << randInsMs << " ms" << endl;
	cout << "  [3] 10,000 Searches    | Sorted Avg Steps: " << avgStepsSortedSearch
		<< " (" << sortedSearchMs << " ms) | Random Avg Steps: " << avgStepsRandSearch
		<< " (" << randSearchMs << " ms)" << endl;
	cout << "  [4] Insert Rotations   | Sorted Total: " << sortedInsertRotations
		<< " (Avg: " << avgSortedInsRot << "/op) | Random Total: " << randomInsertRotations
		<< " (Avg: " << avgRandInsRot << "/op)" << endl;
	cout << "  [5] Delete Rotations   | Sorted Avg: " << avgSortedDelRot
		<< "/op (Max/del: " << maxSortedDelRot << ") | Random Avg: " << avgRandDelRot
		<< "/op (Max/del: " << maxRandDelRot << ")" << endl;
	cout << "  [6] 1,000 kth Queries  | AVL O(log n) size-augmented: " << avlKthMs
		<< " ms | O(n) Inorder Scan (BST hook): " << inorderKthMs
		<< " ms [Checksums: " << (checksumAvl == checksumInorder ? "MATCH" : "DIFF") << "]" << endl;
}

int main()
{
	cout << "============================================================" << endl;
	cout << "  VAULT HEIST - SECTION 10 AVL BENCHMARK & ANALYSIS SUITE" << endl;
	cout << "============================================================" << endl;

	// Single long-lived heap-allocated trees (never created on the stack in loops)
	AVLTree* sortedTree = new AVLTree();
	AVLTree* randomTree = new AVLTree();
	int* randomKeys = new int[10005];

	int sizes[3] = { 100, 1000, 10000 };
	for (int i = 0; i < 3; i++)
	{
		runExperimentForN(sizes[i], sortedTree, randomTree, randomKeys);
	}

	cout << "============================================================" << endl;

	delete[] randomKeys;
	delete sortedTree;
	delete randomTree;
	return 0;
}
