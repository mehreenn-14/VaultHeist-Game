#pragma once
#include <cstdlib>
#include <fstream>
#include <string>
using namespace std;

// per-operation event log capacity (cleared at the start of each operation)
const int HEAP_EVENT_LOG_CAPACITY = 4096;
const int HEAP_DEFAULT_CAPACITY = 64;

//event types played back by the GUI as animation
// MANUAL-AMBIGUOUS: HEAP_EVENT_COMPARE records (indexA, indexB, prevValueA, prevValueB, result)
// for two array indices rather than tree COMPARE's (nodeId, key, result) in manual §4.3.
const int HEAP_EVENT_COMPARE = 101;
const int HEAP_EVENT_INSERT = 102;
// HEAP_EVENT_BUILD carries startIndex and heapSize; the GUI reads the array snapshot via getRawArray().
const int HEAP_EVENT_BUILD = 103;
const int HEAP_EVENT_SWAP = 104;
const int HEAP_EVENT_HEAPIFY_START = 105;
const int HEAP_EVENT_HEAPIFY_DONE = 106;
const int HEAP_EVENT_EXTRACT_MAX = 107;
const int HEAP_EVENT_MARK_SORTED = 108;
const int HEAP_EVENT_SIZE_CHANGE = 109;
// HEAP_EVENT_SORT_COMPLETE carries totalSize; the final sorted array is read via getRawArray()[0..totalSize-1].
const int HEAP_EVENT_SORT_COMPLETE = 110;
const int HEAP_EVENT_DONE = 111;

//swap reasons describing why two elements swapped
const int HEAP_SWAP_NONE = 0;
const int HEAP_SWAP_BUILD = 1;
const int HEAP_SWAP_SIFT_DOWN = 2;
const int HEAP_SWAP_SIFT_UP = 3;
const int HEAP_SWAP_EXTRACT = 4;
const int HEAP_SWAP_MANUAL = 5;

struct HeapEvent
{
	int type;
	int indexA;
	int indexB;
	int value;
	int prevValueA;
	int prevValueB;
	int heapSize;
	int oldSize;
	int newSize;
	int reason;
	int result;

	HeapEvent();
};

// MANUAL-AMBIGUOUS: Manual §4.2 lists one EventLog module, but heap event payloads
// (index pairs, prevValueA/B, oldSize/newSize, swap reason) differ from tree payloads;
// implemented as a sibling log to EventLog.
class HeapEventLog
{
public:
	HeapEventLog();
	void clear();
	bool add(const HeapEvent& event);
	const HeapEvent* getEvent(int index) const;
	int getCount() const;
	int getDroppedCount() const;
	void setRecording(bool enabled);
	bool isRecording() const;

private:
	HeapEvent events[HEAP_EVENT_LOG_CAPACITY];
	int count;
	int droppedCount;
	bool recording;
};

class MaxHeap
{
	int* data;
	int capacity;
	int totalSize;   //every element in the array (active heap + sorted region)
	int heapSize;    //only the active heap part: data[0 .. heapSize - 1]
	// Alarm-step mapping for Act 4 (manual §2.2): level logic derives alarm steps from
	// stepCount (swaps/insertions/extractions) and tracks comparisonCount separately for metrics;
	// invalid-swap and invalid-extraction penalties (+1 alarm) are applied in LevelManager/ScoreSystem.
	int stepCount;
	int comparisonCount;
	int swapCount;
	HeapEventLog eventLog;

public:
	//setup and memory
	MaxHeap(int initialCapacity = HEAP_DEFAULT_CAPACITY);
	MaxHeap(const MaxHeap&) = delete;
	MaxHeap& operator=(const MaxHeap&) = delete;
	~MaxHeap();
	void clear();

	//index helpers
	int parentIndex(int index) const;
	int leftChildIndex(int index) const;
	int rightChildIndex(int index) const;
	bool hasParent(int index) const;
	bool hasLeftChild(int index) const;
	bool hasRightChild(int index) const;
	// height in nodes/levels (empty = 0, single node/leaf = 1), matching AVL convention
	int getTreeHeight() const;

	//4.1 - activate the vault & build max heap (5.5)
	bool loadUnsortedArray(const int* arr, int n);
	bool buildMaxHeap(const int* arr, int n);
	void buildMaxHeap();
	// Model only validates and logs swaps (with reason); invalid-swap penalty accounting (+1 alarm) lives in the GUI/level layer.
	bool swapIndices(int indexA, int indexB, int reason = HEAP_SWAP_MANUAL);
	// MANUAL-AMBIGUOUS: Manual §3.4 (4.1) only states "valid swaps"; this enforces larger-child-only swaps to match Max-Heap siftDown.
	bool isValidParentChildSwap(int indexA, int indexB) const;

	//4.2 - repair security locks, sift & insert (5.5)
	void siftDown(int index, int activeHeapSize, int swapReason = HEAP_SWAP_SIFT_DOWN);
	void heapify(int index);
	void siftUp(int index);
	bool insert(int value);
	bool hasViolationAt(int index) const;
	int findFirstViolation() const;

	//4.3 - extract the greatest treasure (5.5)
	int extractMax();
	bool extractMax(int& outMax);
	bool extractMaxSwapOnly(int& outMax);
	bool canExtractMax() const;
	int peekMax() const;

	//4.4 & 4.5 - heap sort (5.5)
	void heapSort(const int* arr, int n);
	// Contract: resets heapSize = totalSize and re-sorts the entire array ascending, discarding any existing partial sorted region.
	void heapSort();
	bool heapSortStep();

	//5.6 - validator
	bool isMaxHeap() const;
	bool checkSortedRegion() const;
	bool isSortedAscending() const;
	bool isValid() const;

	//getters, counters and event switches
	int getTotalSize() const;
	int getHeapSize() const;
	int getSortedCount() const;
	bool isEmpty() const;
	int getValueAt(int index) const;
	const int* getRawArray() const;
	int getStepCount() const;
	int getComparisonCount() const;
	int getSwapCount() const;
	void resetMetrics();
	void setEventRecording(bool enabled);
	HeapEventLog& getEventLog();
	const HeapEventLog& getEventLog() const;

	//save / load (section 8) and undo (section 4.4)
	// Snapshot-based undo (serializeToBuffer / restoreFromBuffer) is the primary undo path per manual §4.4;
	// applyInverseEvent is secondary and MUST be applied strictly in reverse event order.
	void writeHeap(fstream& file) const;
	bool readHeap(fstream& file);
	bool serializeToBuffer(char* buffer, int bufferCapacity, int& length) const;
	bool restoreFromBuffer(const char* buffer);
	bool applyInverseEvent(const HeapEvent& event);

private:
	//helper functions: memory and loading
	void ensureCapacity(int requiredCapacity);
	bool copyArrayIn(const int* arr, int n);

	//helper functions: swap, compare and event logging
	void swapAndLog(int indexA, int indexB, int reason);
	void compareAndLog(int baseIndex, int childIndex);
	void logEvent(int type, int indexA = -1, int indexB = -1, int value = 0,
		int prevValueA = 0, int prevValueB = 0, int activeHeapSize = 0,
		int oldSize = 0, int newSize = 0, int reason = HEAP_SWAP_NONE, int result = 0);

	//helper functions: build, extract and sort steps
	void heapifyWithEvents(int index, int swapReason);
	void bottomUpBuild();
	int moveRootToSortedRegion();
	void markLastElementSorted();

	//helper functions: save / load and snapshot text conversion
	bool areSizesValid(int tSize, int hSize) const;
	void commitLoadedValues(const int* temp, int tSize, int hSize);
	bool appendChar(char* buffer, int bufferCapacity, int& length, char value) const;
	bool appendInt(char* buffer, int bufferCapacity, int& length, int value) const;
	bool parseNextInt(const char* buffer, int& position, int& outValue) const;
};
