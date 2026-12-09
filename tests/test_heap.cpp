#include <iostream>
#include <cstdlib>
#include "core/heap.h"
#include "engine/SaveManager.h"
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

// Simple reference insertion sort for independent verification (no STL)
static void referenceSort(int* arr, int n)
{
	for (int i = 1; i < n; i++)
	{
		int key = arr[i];
		int j = i - 1;
		while (j >= 0 && arr[j] > key)
		{
			arr[j + 1] = arr[j];
			j--;
		}
		arr[j + 1] = key;
	}
}

static bool arraysEqual(const int* a, const int* b, int n)
{
	for (int i = 0; i < n; i++)
	{
		if (a[i] != b[i]) return false;
	}
	return true;
}

static void testIndexArithmetic()
{
	MaxHeap h;
	int arr[7] = { 90, 70, 80, 30, 50, 40, 60 };
	h.buildMaxHeap(arr, 7);

	check(h.parentIndex(0) == -1, "parentIndex(0) == -1");
	check(h.parentIndex(1) == 0 && h.parentIndex(2) == 0, "parentIndex(1,2) == 0");
	check(h.parentIndex(3) == 1 && h.parentIndex(4) == 1, "parentIndex(3,4) == 1");
	check(h.parentIndex(5) == 2 && h.parentIndex(6) == 2, "parentIndex(5,6) == 2");
	check(h.leftChildIndex(0) == 1 && h.rightChildIndex(0) == 2, "children of 0");
	check(h.leftChildIndex(2) == 5 && h.rightChildIndex(2) == 6, "children of 2");
	check(!h.hasParent(0) && h.hasParent(6), "hasParent checks");
	check(h.hasLeftChild(0) && h.hasRightChild(2) && !h.hasLeftChild(3), "hasChild checks");
	check(h.getTreeHeight() == 3, "tree height for 7 nodes == 3");
}

static void testBuildMaxHeapCases()
{
	MaxHeap h;

	// 1. Empty
	h.buildMaxHeap(nullptr, 0);
	check(h.getTotalSize() == 0 && h.getHeapSize() == 0 && h.isMaxHeap() && h.isValid(), "Build empty");

	// 2. Single element
	int single[1] = { 42 };
	h.buildMaxHeap(single, 1);
	check(h.getHeapSize() == 1 && h.peekMax() == 42 && h.isMaxHeap() && h.isValid(), "Build single");

	// 3. Duplicates
	int dups[8] = { 5, 10, 5, 20, 20, 5, 10, 20 };
	h.buildMaxHeap(dups, 8);
	check(h.isMaxHeap() && h.isValid() && h.peekMax() == 20, "Build duplicates");

	// 4. Already-heap
	int already[7] = { 100, 80, 90, 50, 60, 70, 40 };
	h.resetMetrics();
	h.buildMaxHeap(already, 7);
	check(h.isMaxHeap() && h.isValid() && h.getSwapCount() == 0, "Build already-heap performs 0 swaps");

	// 5. Reverse-sorted / strictly ascending (worst case for MaxHeap build)
	int asc[10] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
	h.buildMaxHeap(asc, 10);
	check(h.isMaxHeap() && h.isValid() && h.peekMax() == 10, "Build ascending array");

	// 6. Random array (seeded)
	std::srand(4101);
	int rnd[50];
	for (int i = 0; i < 50; i++) rnd[i] = (std::rand() % 200) - 50;
	h.buildMaxHeap(rnd, 50);
	check(h.isMaxHeap() && h.isValid() && h.getHeapSize() == 50, "Build random 50-element array");
}

static void testSiftDownAndSiftUpDirectly()
{
	MaxHeap h;
	// Root violates max-heap property while left and right subtrees are valid max-heaps
	int rootViolation[7] = { 10, 80, 70, 50, 60, 40, 30 };
	h.loadUnsortedArray(rootViolation, 7);
	check(!h.isMaxHeap(), "Root violation initially not max-heap");
	h.heapify(0);
	check(h.isMaxHeap() && h.isValid() && h.peekMax() == 80, "Direct heapify(0) sifts root down to valid max-heap");
	int logCount = h.getEventLog().getCount();
	check(logCount > 0 && h.getEventLog().getEvent(logCount - 1)->type == HEAP_EVENT_DONE,
		"heapify(0) ends with HEAP_EVENT_DONE");

	// Leaf violates max-heap property (95 at index 6) -> test siftUpWithEvents(6)
	int leafViolation[7] = { 80, 60, 70, 50, 40, 30, 95 };
	h.loadUnsortedArray(leafViolation, 7);
	check(!h.isMaxHeap(), "Leaf violation initially not max-heap");
	h.siftUpWithEvents(6);
	check(h.isMaxHeap() && h.isValid() && h.peekMax() == 95,
		"Direct siftUpWithEvents(6) bubbles 95 up to root index 0");
	int upLogCnt = h.getEventLog().getCount();
	check(upLogCnt > 0 && h.getEventLog().getEvent(upLogCnt - 1)->type == HEAP_EVENT_DONE,
		"siftUpWithEvents ends with HEAP_EVENT_DONE");
}

static void testInsertAndExtractMax()
{
	MaxHeap h;
	int vals[9] = { 14, 99, 23, -5, 99, 42, 0, 77, 14 };
	for (int i = 0; i < 9; i++)
	{
		check(h.insert(vals[i]), "insert succeeds");
		check(h.isMaxHeap() && h.isValid(), "heap valid after every insert");
	}
	check(h.getHeapSize() == 9 && h.peekMax() == 99, "size=9, max=99 after inserts");

	int prev = 1000000;
	for (int i = 0; i < 9; i++)
	{
		int mx = 0;
		check(h.extractMax(mx), "extractMax succeeds");
		check(mx <= prev, "extracted values are non-increasing");
		prev = mx;
		check(h.isMaxHeap() && h.checkSortedRegion() && h.isValid(), "heap & sorted region valid after extract");
	}
	int dummy = 0;
	check(!h.extractMax(dummy) && h.isEmpty(), "extractMax on empty returns false");
	check(h.isSortedAscending(), "repeated extractMax produces sorted ascending array");
}

static void testHeapSortAllCases()
{
	MaxHeap h;

	// Empty
	h.heapSort(nullptr, 0);
	check(h.getTotalSize() == 0 && h.isSortedAscending(), "HeapSort empty");

	// Singleton
	int s1[1] = { -7 };
	h.heapSort(s1, 1);
	check(h.getTotalSize() == 1 && h.getHeapSize() == 0 && h.getValueAt(0) == -7, "HeapSort singleton");

	// Duplicates
	int d[10] = { 5, 1, 5, 3, 5, 1, 9, 9, 3, 5 };
	int dRef[10];
	for (int i = 0; i < 10; i++) dRef[i] = d[i];
	referenceSort(dRef, 10);
	h.heapSort(d, 10);
	check(h.getHeapSize() == 0 && h.isSortedAscending() && arraysEqual(h.getRawArray(), dRef, 10), "HeapSort duplicates");

	// Negatives
	int neg[8] = { -10, -50, 0, 25, -1, -50, 100, -3 };
	int negRef[8];
	for (int i = 0; i < 8; i++) negRef[i] = neg[i];
	referenceSort(negRef, 8);
	h.heapSort(neg, 8);
	check(h.isSortedAscending() && arraysEqual(h.getRawArray(), negRef, 8), "HeapSort negatives");

	// Already sorted
	int sorted[12] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };
	int sRef[12];
	for (int i = 0; i < 12; i++) sRef[i] = sorted[i];
	h.heapSort(sorted, 12);
	check(h.isSortedAscending() && arraysEqual(h.getRawArray(), sRef, 12), "HeapSort already sorted");

	// Reverse sorted
	int rev[12] = { 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 };
	h.heapSort(rev, 12);
	check(h.isSortedAscending() && arraysEqual(h.getRawArray(), sRef, 12), "HeapSort reverse sorted");

	// Large random (250 items)
	std::srand(4505);
	int big[250], bigRef[250];
	for (int i = 0; i < 250; i++) { big[i] = (std::rand() % 1000) - 500; bigRef[i] = big[i]; }
	referenceSort(bigRef, 250);
	h.setEventRecording(false);
	h.heapSort(big, 250);
	h.setEventRecording(true);
	check(h.getTotalSize() == 250 && h.getHeapSize() == 0 && h.isSortedAscending() &&
		arraysEqual(h.getRawArray(), bigRef, 250), "HeapSort 250 random matches reference");
}

static void testInteractiveSwapValidationAndEvents()
{
	MaxHeap h;
	int raw[7] = { 20, 50, 40, 10, 15, 30, 35 };
	h.loadUnsortedArray(raw, 7);
	check(!h.isMaxHeap() && h.hasViolationAt(0) && h.findFirstViolation() == 0, "Violation detected at root");

	check(!h.isValidParentChildSwap(0, 2), "Reject swap with smaller child");
	check(!h.isValidParentChildSwap(1, 2), "Reject non-parent-child swap");
	check(h.isValidParentChildSwap(0, 1), "Accept swap with larger child");
	check(h.swapIndices(0, 1, HEAP_SWAP_MANUAL), "Manual swap succeeds");
	check(h.isMaxHeap() && h.isValid(), "Heap valid after repair swap");

	const HeapEvent* swapEv = h.getEventLog().getEvent(0);
	check(swapEv != nullptr && swapEv->type == HEAP_EVENT_SWAP, "HEAP_SWAP event logged");
	check(h.applyInverseEvent(*swapEv), "applyInverseEvent reverses swap");
	check(h.getValueAt(0) == 20 && h.getValueAt(1) == 50, "Values restored after inverse event");

	h.setEventRecording(false);
	h.buildMaxHeap();
	check(h.getEventLog().getCount() == 0, "Event recording disabled produces 0 events");
	h.setEventRecording(true);
}

static void testSerializationAndUndoSnapshots()
{
	MaxHeap h1;
	int arr[6] = { 10, 50, 30, 20, 80, 40 };
	h1.buildMaxHeap(arr, 6);
	int mx = 0;
	h1.extractMax(mx);
	h1.extractMax(mx);

	// Buffer round-trip
	char buf[1024];
	int len = 0;
	check(h1.serializeToBuffer(buf, 1024, len), "serializeToBuffer succeeds");
	MaxHeap h2;
	check(h2.restoreFromBuffer(buf), "restoreFromBuffer succeeds");
	check(h2.getTotalSize() == h1.getTotalSize() && h2.getHeapSize() == h1.getHeapSize() &&
		arraysEqual(h2.getRawArray(), h1.getRawArray(), h1.getTotalSize()) && h2.isValid(),
		"Buffer snapshot round-trip exact");

	// Corrupted buffer rejection leaves h2 intact
	int sizeBefore = h2.getHeapSize();
	bool badSnapOk = h2.restoreFromBuffer("4 4\n50 40 30 20 trailing_garbage");
	check(!badSnapOk && h2.isValid() && h2.getHeapSize() == sizeBefore,
		"restoreFromBuffer rejects trailing garbage and preserves live heap");
	bool badOrderOk = h2.restoreFromBuffer("4 2\n40 30 90 10");
	check(!badOrderOk && h2.isValid() && h2.getHeapSize() == sizeBefore,
		"restoreFromBuffer rejects invalid sorted suffix and preserves live heap");

	// File round-trip via SaveManager
	SaveManager sm;
	check(sm.saveHeap("test_heap_save.txt", h1), "SaveManager::saveHeap succeeds");
	MaxHeap h3;
	check(sm.loadHeap("test_heap_save.txt", h3), "SaveManager::loadHeap succeeds");
	check(h3.getTotalSize() == h1.getTotalSize() && h3.getHeapSize() == h1.getHeapSize() &&
		arraysEqual(h3.getRawArray(), h1.getRawArray(), h1.getTotalSize()) && h3.isValid(),
		"File save/load round-trip exact");
}

static void testAct4LevelManagerModes()
{
	LevelManager lm;
	for (int id = 20; id <= 24; id++)
	{
		check(lm.getLevelDefById(id) != nullptr, "Act 4 level loaded in LevelManager");
	}

	// Test Level 4.1 invalid swap penalty (+1 alarm) & build win
	check(lm.startLevelById(20), "Start Level 4.1");
	check(lm.isCurrentLevelHeap(), "4.1 recognized as heap level");
	int beforeAlarm = lm.getScoreSystem().getAlarmSteps();
	check(lm.handleHeapIndexClick(0), "Select index 0");
	check(!lm.handleHeapIndexClick(5), "Non-parent-child swap rejected");
	check(lm.getScoreSystem().getAlarmSteps() == beforeAlarm + 1, "Invalid swap adds +1 alarm");

	// Test Level 4.5 Boss full Heap Sort workflow & Final Vault badge
	check(lm.startLevelById(24), "Start Level 4.5 Boss");
	check(lm.handleHeapSortAction(), "Boss Heap Sort completes");
	check(lm.isLevelWon() && lm.hasFinalVaultBadge(), "Boss win unlocks Final Vault badge");
	check(lm.getHeap()->isSortedAscending() && lm.getHeap()->getHeapSize() == 0, "Boss array sorted ascending");
}

int main()
{
	testIndexArithmetic();
	testBuildMaxHeapCases();
	testSiftDownAndSiftUpDirectly();
	testInsertAndExtractMax();
	testHeapSortAllCases();
	testInteractiveSwapValidationAndEvents();
	testSerializationAndUndoSnapshots();
	testAct4LevelManagerModes();

	std::cout << "=== Act 4 MaxHeap & LevelManager Unit Test Summary ===" << std::endl;
	std::cout << "Passed: " << gPassed << " | Failed: " << gFailed << std::endl;
	return (gFailed == 0) ? 0 : 1;
}
