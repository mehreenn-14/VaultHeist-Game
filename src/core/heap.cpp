#include "core/heap.h"
#include <iostream>
using namespace std;

//events

HeapEvent::HeapEvent()
{
	type = 0;
	indexA = -1;
	indexB = -1;
	value = 0;
	prevValueA = 0;
	prevValueB = 0;
	heapSize = 0;
	oldSize = 0;
	newSize = 0;
	reason = HEAP_SWAP_NONE;
	result = 0;
}

HeapEventLog::HeapEventLog()
{
	events = new HeapEvent[HEAP_EVENT_LOG_CAPACITY];
	count = 0;
	droppedCount = 0;
	recording = true;
}

HeapEventLog::~HeapEventLog()
{
	delete[] events;
}

HeapEventLog::HeapEventLog(const HeapEventLog& other)
{
	events = new HeapEvent[HEAP_EVENT_LOG_CAPACITY];
	count = other.count;
	droppedCount = other.droppedCount;
	recording = other.recording;
	for (int i = 0; i < count; i++)
	{
		events[i] = other.events[i];
	}
}

HeapEventLog& HeapEventLog::operator=(const HeapEventLog& other)
{
	if (this != &other)
	{
		count = other.count;
		droppedCount = other.droppedCount;
		recording = other.recording;
		for (int i = 0; i < count; i++)
		{
			events[i] = other.events[i];
		}
	}
	return *this;
}

void HeapEventLog::clear()
{
	count = 0;
	droppedCount = 0;
}

bool HeapEventLog::add(const HeapEvent& event)
{
	if (!recording)
	{
		return true;
	}

	if (count >= HEAP_EVENT_LOG_CAPACITY)
	{
		droppedCount++;
		if (droppedCount == 1)
		{
			cerr << "[HeapEventLog] Warning: event log capacity (" << HEAP_EVENT_LOG_CAPACITY
				<< ") exceeded; new events dropped!" << endl;
		}
		return false;
	}

	events[count] = event;
	count++;
	return true;
}

const HeapEvent* HeapEventLog::getEvent(int index) const
{
	if (index < 0 || index >= count)
	{
		return nullptr;
	}
	return &events[index];
}

int HeapEventLog::getCount() const
{
	return count;
}

int HeapEventLog::getDroppedCount() const
{
	return droppedCount;
}

void HeapEventLog::setRecording(bool enabled)
{
	recording = enabled;
}

bool HeapEventLog::isRecording() const
{
	return recording;
}


MaxHeap::MaxHeap(int initialCapacity)
{
	if (initialCapacity > 0)
	{
		capacity = initialCapacity;
	}
	else
	{
		capacity = HEAP_DEFAULT_CAPACITY;
	}
	data = new int[capacity];
	for (int i = 0; i < capacity; i++)
	{
		data[i] = 0;
	}
	totalSize = 0;
	heapSize = 0;
	stepCount = 0;
	comparisonCount = 0;
	swapCount = 0;
}

MaxHeap::~MaxHeap()
{
	delete[] data;
	data = nullptr;
	capacity = 0;
	totalSize = 0;
	heapSize = 0;
}

//resets sizes and counters without freeing the backing array
void MaxHeap::clear()
{
	totalSize = 0;
	heapSize = 0;
	stepCount = 0;
	comparisonCount = 0;
	swapCount = 0;
	eventLog.clear();
}

int MaxHeap::parentIndex(int index) const
{
	if (index <= 0) //root=0 index
	{
		return -1;
	}
	return (index - 1) / 2;
}

int MaxHeap::leftChildIndex(int index) const
{
	if (index < 0)
	{
		return -1;
	}
	return 2 * index + 1;
}

int MaxHeap::rightChildIndex(int index) const
{
	if (index < 0)
	{
		return -1;
	}
	return 2 * index + 2;
}

bool MaxHeap::hasParent(int index) const
{
	if (index > 0 && index < heapSize)
	{
		return true;
	}
	return false;
}

bool MaxHeap::hasLeftChild(int index) const
{
	if (index < 0 || index >= heapSize)
	{
		return false;
	}
	return (2 * index + 1) < heapSize;
}

bool MaxHeap::hasRightChild(int index) const
{
	if (index < 0 || index >= heapSize)
	{
		return false;
	}
	return (2 * index + 2) < heapSize;
}

int MaxHeap::getTreeHeight() const
{
	if (heapSize <= 0)
	{
		return 0;
	}
	int h = 0;
	int nodes = 0;
	int nodesAtCurrentLevel = 1;
	while (nodes < heapSize) //summing up powers of two until we reach the number of nodes in the heap
	{
		nodes += nodesAtCurrentLevel;
		nodesAtCurrentLevel *= 2;
		h++;
	}
	return h; //ceil(log2(heapSize + 1))
}

void MaxHeap::ensureCapacity(int requiredCapacity)
{
	if (requiredCapacity <= capacity)
	{
		return;
	}
	int newCap = HEAP_DEFAULT_CAPACITY;
	if (capacity > 0)
	{
		newCap = capacity;
	}
	while (newCap < requiredCapacity)
	{
		newCap *= 2;
	}
	int* newData = new int[newCap];
	for (int i = 0; i < totalSize; i++)
	{
		newData[i] = data[i];
	}
	for (int i = totalSize; i < newCap; i++)
	{
		newData[i] = 0;
	}
	delete[] data;
	data = newData;
	capacity = newCap;
}

//validates and copies an external array into the heap as the active region
bool MaxHeap::copyArrayIn(const int* arr, int n)
{
	if (n < 0 || (n > 0 && arr == nullptr))
	{
		return false;
	}
	ensureCapacity(n);
	for (int i = 0; i < n; i++)
	{
		data[i] = arr[i];
	}
	totalSize = n;
	heapSize = n;
	return true;
}

void MaxHeap::swapAndLog(int indexA, int indexB, int reason, int activeSize)
{
	int prevA = data[indexA];
	int prevB = data[indexB];
	data[indexA] = prevB;
	data[indexB] = prevA;
	swapCount++;
	stepCount++;
	int loggedSize = (activeSize >= 0) ? activeSize : heapSize;
	logEvent(HEAP_EVENT_SWAP, indexA, indexB, 0, prevA, prevB, loggedSize, 0, 0, reason, 0);
}

void MaxHeap::compareAndLog(int baseIndex, int childIndex, int activeSize)
{
	comparisonCount++;
	int cmp = 0;
	if (data[childIndex] > data[baseIndex])
	{
		cmp = 1;
	}
	else if (data[childIndex] < data[baseIndex])
	{
		cmp = -1;
	}
	int loggedSize = (activeSize >= 0) ? activeSize : heapSize;
	logEvent(HEAP_EVENT_COMPARE, baseIndex, childIndex, 0, data[baseIndex], data[childIndex], loggedSize, 0, 0, HEAP_SWAP_NONE, cmp);
}

void MaxHeap::heapifyWithEvents(int index, int swapReason)
{
	logEvent(HEAP_EVENT_HEAPIFY_START, index, -1, data[index], 0, 0, heapSize);
	siftDown(index, heapSize, swapReason);
	logEvent(HEAP_EVENT_HEAPIFY_DONE, index, -1, data[index], 0, 0, heapSize);
}

//runs the bottom-up O(n) on the active region
void MaxHeap::bottomUpBuild()
{
	int startParent = (heapSize / 2) - 1;
	logEvent(HEAP_EVENT_BUILD, startParent, -1, heapSize, 0, 0, heapSize);
	for (int i = startParent; i >= 0; i--)
	{
		heapifyWithEvents(i, HEAP_SWAP_BUILD);
	}
}

//swaps the root max to the end of the active heap, shrinks heapSize, and marks it sorted
int MaxHeap::moveRootToSortedRegion()
{
	int maxVal = data[0];
	logEvent(HEAP_EVENT_EXTRACT_MAX, 0, -1, maxVal, 0, 0, heapSize);

	if (heapSize > 1)
	{
		swapAndLog(0, heapSize - 1, HEAP_SWAP_EXTRACT);
	}
	else
	{
		stepCount++;
	}

	int oldSize = heapSize;
	heapSize--;
	logEvent(HEAP_EVENT_SIZE_CHANGE, heapSize, -1, maxVal, 0, 0, heapSize, oldSize, heapSize);
	logEvent(HEAP_EVENT_MARK_SORTED, heapSize, -1, maxVal, 0, 0, heapSize);
	return maxVal;
}

void MaxHeap::markLastElementSorted()
{
	int lastVal = data[0]; 
	heapSize = 0;
	logEvent(HEAP_EVENT_SIZE_CHANGE, 0, -1, lastVal, 0, 0, 0, 1, 0);
	logEvent(HEAP_EVENT_MARK_SORTED, 0, -1, lastVal, 0, 0, 0);
}

//checks that parsed totalSize and heapSize are within valid bounds
bool MaxHeap::areSizesValid(int tSize, int hSize) const
{
	if (tSize < 0 || hSize < 0 || hSize > tSize || tSize > 1000000)
	{
		return false;
	}
	return true;
}

//commits a temporary loaded array and sizes into this heap
void MaxHeap::commitLoadedValues(const int* temp, int tSize, int hSize, bool resetCounters)
{
	ensureCapacity(tSize);
	for (int i = 0; i < tSize; i++)
	{
		data[i] = temp[i];
	}
	totalSize = tSize;
	heapSize = hSize;
	if (resetCounters)
	{
		stepCount = 0;
		comparisonCount = 0;
		swapCount = 0;
	}
	eventLog.clear();
}

int MaxHeap::getTotalSize() const
{
	return totalSize;
}

int MaxHeap::getHeapSize() const
{
	return heapSize;
}

int MaxHeap::getSortedCount() const
{
	return totalSize - heapSize;
}

bool MaxHeap::isEmpty() const
{
	return heapSize == 0;
}

int MaxHeap::getValueAt(int index) const
{
	if (index < 0 || index >= totalSize)
	{
		return 0;
	}
	return data[index];
}

const int* MaxHeap::getRawArray() const
{
	return data;
}

int MaxHeap::getStepCount() const
{
	return stepCount;
}

int MaxHeap::getComparisonCount() const
{
	return comparisonCount;
}

int MaxHeap::getSwapCount() const
{
	return swapCount;
}

void MaxHeap::resetMetrics()
{
	stepCount = 0;
	comparisonCount = 0;
	swapCount = 0;
}

void MaxHeap::setEventRecording(bool enabled)
{
	eventLog.setRecording(enabled);
}

HeapEventLog& MaxHeap::getEventLog()
{
	return eventLog;
}

const HeapEventLog& MaxHeap::getEventLog() const
{
	return eventLog;
}

void MaxHeap::logEvent(int type, int indexA, int indexB, int value,
	int prevValueA, int prevValueB, int activeHeapSize,
	int oldSize, int newSize, int reason, int result)
{
	if (!eventLog.isRecording())
	{
		return;
	}
	HeapEvent ev;
	ev.type = type;
	ev.indexA = indexA;
	ev.indexB = indexB;
	ev.value = value;
	ev.prevValueA = prevValueA;
	ev.prevValueB = prevValueB;
	ev.heapSize = activeHeapSize;
	ev.oldSize = oldSize;
	ev.newSize = newSize;
	ev.reason = reason;
	ev.result = result;
	eventLog.add(ev);
}

bool MaxHeap::appendChar(char* buffer, int bufferCapacity, int& length, char value) const
{
	if (length + 1 >= bufferCapacity)
	{
		return false;
	}
	buffer[length] = value;
	length++;
	return true;
}

bool MaxHeap::appendInt(char* buffer, int bufferCapacity, int& length, int value) const
{
	if (value == 0)
	{
		return appendChar(buffer, bufferCapacity, length, '0');
	}
	unsigned int mag = 0;
	if (value < 0)
	{
		if (!appendChar(buffer, bufferCapacity, length, '-'))
		{
			return false;
		}

		mag = static_cast<unsigned int>(-(value + 1)) + 1u;
	}
	else
	{
		mag = static_cast<unsigned int>(value);
	}

	char digits[16];
	int dCount = 0;
	while (mag > 0 && dCount < 16)
	{
		digits[dCount] = static_cast<char>('0' + (mag % 10u));
		mag /= 10u;
		dCount++;
	}
	for (int i = dCount - 1; i >= 0; i--)
	{
		if (!appendChar(buffer, bufferCapacity, length, digits[i]))
		{
			return false;
		}
	}
	return true;
}

bool MaxHeap::parseNextInt(const char* buffer, int& position, int& outValue) const
{
	while (buffer[position] == ' ' || buffer[position] == '\t' ||
		buffer[position] == '\r' || buffer[position] == '\n')
	{
		position++;
	}
	if (buffer[position] == '\0')
	{
		return false;
	}

	bool neg = false;
	if (buffer[position] == '-')
	{
		neg = true;
		position++;
	}
	else if (buffer[position] == '+')
	{
		position++;
	}

	if (buffer[position] < '0' || buffer[position] > '9')
	{
		return false;
	}

	int maximum = static_cast<int>((~0u) >> 1);
	int minimum = -maximum - 1;
	long long limit = neg ? (static_cast<long long>(maximum) + 1) : static_cast<long long>(maximum);

	long long val = 0;
	while (buffer[position] >= '0' && buffer[position] <= '9')
	{
		int digit = buffer[position] - '0';
		if (val > (limit - digit) / 10)
		{
			return false;
		}
		val = val * 10 + digit;
		position++;
	}

	if (buffer[position] != '\0' && buffer[position] != ' ' &&
		buffer[position] != '\t' && buffer[position] != '\r' && buffer[position] != '\n')
	{
		return false;
	}

	if (neg && val == static_cast<long long>(maximum) + 1)
	{
		outValue = minimum;
	}
	else if (neg)
	{
		outValue = -static_cast<int>(val);
	}
	else
	{
		outValue = static_cast<int>(val);
	}
	return true;
}

//4.1

bool MaxHeap::loadUnsortedArray(const int* arr, int n)
{
	if (!copyArrayIn(arr, n))
	{
		return false;
	}
	eventLog.clear();
	return true;
}

//O(n)
bool MaxHeap::buildMaxHeap(const int* arr, int n)
{
	if (!copyArrayIn(arr, n))
	{
		return false;
	}
	buildMaxHeap();
	return true;
}

void MaxHeap::buildMaxHeap()
{
	eventLog.clear();
	if (heapSize <= 0)
	{
		logEvent(HEAP_EVENT_BUILD, -1, -1, 0, 0, 0, 0);
		logEvent(HEAP_EVENT_DONE, -1, -1, 0, 0, 0, 0);
		return;
	}

	bottomUpBuild();
	logEvent(HEAP_EVENT_DONE, -1, -1, heapSize, 0, 0, heapSize);
}

//performs a swap and logs reason
bool MaxHeap::swapIndices(int indexA, int indexB, int reason)
{
	if (indexA < 0 || indexA >= heapSize || indexB < 0 || indexB >= heapSize || indexA == indexB)
	{
		return false;
	}
	eventLog.clear();
	swapAndLog(indexA, indexB, reason);
	logEvent(HEAP_EVENT_DONE, indexA, indexB, heapSize, 0, 0, heapSize);
	return true;
}

bool MaxHeap::isValidParentChildSwap(int indexA, int indexB) const
{
	if (indexA < 0 || indexA >= heapSize || indexB < 0 || indexB >= heapSize || indexA == indexB)
	{
		return false;
	}

	int p = -1;
	int c = -1;
	//check if index A is parent of indexB or vice versa
	if (leftChildIndex(indexA) == indexB || rightChildIndex(indexA) == indexB)
	{
		p = indexA;
		c = indexB;
	}
	else if (leftChildIndex(indexB) == indexA || rightChildIndex(indexB) == indexA)
	{
		p = indexB;
		c = indexA;
	}
	else
	{
		return false;
	}

	if (data[c] <= data[p])
	{
		return false;
	}

	int left = leftChildIndex(p);
	int right = rightChildIndex(p);
	//finding the other child of the parent node
	int sibling = -1;
	if (c == left)
	{
		sibling = right;
	}
	else
	{
		sibling = left;
	}
	if (sibling < heapSize && data[sibling] > data[c])
	{
		return false;
	}

	return true;
}

//4.2

void MaxHeap::siftDown(int index, int activeHeapSize, int swapReason)
{
	if (index < 0 || activeHeapSize <= 0 || index >= activeHeapSize || activeHeapSize > totalSize)
	{
		return;
	}

	while (true)
	{
		int left = 2 * index + 1;
		int right = 2 * index + 2;
		int largest = index;

		//check if the left child beats the current largest
		if (left < activeHeapSize)
		{
			compareAndLog(largest, left, activeHeapSize);
			if (data[left] > data[largest])
			{
				largest = left;
			}
		}

		//check if the right child beats the current largest
		if (right < activeHeapSize)
		{
			compareAndLog(largest, right, activeHeapSize);
			if (data[right] > data[largest])
			{
				largest = right;
			}
		}

		if (largest != index)
		{
			swapAndLog(index, largest, swapReason, activeHeapSize);
			index = largest;
		}
		else
		{
			break;
		}
	}
}

void MaxHeap::heapify(int index)
{
	eventLog.clear();
	if (index < 0 || index >= heapSize)
	{
		logEvent(HEAP_EVENT_DONE, -1, -1, heapSize, 0, 0, heapSize);
		return;
	}
	heapifyWithEvents(index, HEAP_SWAP_SIFT_DOWN);
	logEvent(HEAP_EVENT_DONE, -1, -1, heapSize, 0, 0, heapSize);
}

int MaxHeap::siftUpInternal(int index)
{
	if (index <= 0 || index >= heapSize)
	{
		return index;
	}

	while (index > 0)
	{
		int parent = (index - 1) / 2;
		compareAndLog(parent, index);

		if (data[index] > data[parent])
		{
			swapAndLog(parent, index, HEAP_SWAP_SIFT_UP);
			index = parent;
		}
		else
		{
			break;
		}
	}
	return index;
}

void MaxHeap::siftUp(int index)
{
	siftUpInternal(index);
}

void MaxHeap::siftUpWithEvents(int index)
{
	eventLog.clear();
	if (index < 0 || index >= heapSize)
	{
		logEvent(HEAP_EVENT_DONE, -1, -1, heapSize, 0, 0, heapSize);
		return;
	}
	logEvent(HEAP_EVENT_HEAPIFY_START, index, -1, data[index], 0, 0, heapSize);
	int finalIdx = siftUpInternal(index);
	logEvent(HEAP_EVENT_HEAPIFY_DONE, finalIdx, -1, data[finalIdx], 0, 0, heapSize);
	logEvent(HEAP_EVENT_DONE, -1, -1, heapSize, 0, 0, heapSize);
}

//O(log n)
bool MaxHeap::insert(int value)
{
	if (heapSize != totalSize)
	{
		return false;
	}

	eventLog.clear();
	ensureCapacity(totalSize + 1);

	int oldSize = heapSize;
	int insertIdx = heapSize;
	data[insertIdx] = value;
	heapSize++;
	totalSize++;
	stepCount++;

	logEvent(HEAP_EVENT_INSERT, insertIdx, -1, value, 0, 0, heapSize);
	logEvent(HEAP_EVENT_SIZE_CHANGE, insertIdx, -1, value, 0, 0, heapSize, oldSize, heapSize);

	logEvent(HEAP_EVENT_HEAPIFY_START, insertIdx, -1, value, 0, 0, heapSize);
	int finalIdx = siftUpInternal(insertIdx);
	logEvent(HEAP_EVENT_HEAPIFY_DONE, finalIdx, -1, data[finalIdx], 0, 0, heapSize);

	logEvent(HEAP_EVENT_DONE, -1, -1, heapSize, 0, 0, heapSize);
	return true;
}

//checks whether either child of index is larger than data[index]
bool MaxHeap::hasViolationAt(int index) const
{
	if (index < 0 || index >= heapSize)
	{
		return false;
	}
	int left = 2 * index + 1;
	int right = 2 * index + 2;

	if (left < heapSize && data[index] < data[left])
	{
		return true;
	}
	if (right < heapSize && data[index] < data[right])
	{
		return true;
	}
	return false;
}

//finds the parent node that violates the Max Heap property
int MaxHeap::findFirstViolation() const //starts from bottom of the tree
{
	for (int i = (heapSize / 2) - 1; i >= 0; i--)
	{
		if (hasViolationAt(i))
		{
			return i;
		}
	}
	return -1;
}

//4.3 

int MaxHeap::extractMax() 
{
	int maxVal = 0;
	if (!extractMax(maxVal))
	{
		return 0;
	}
	return maxVal;
}

//extracts and moves it into the sorted region, and restores the heap
bool MaxHeap::extractMax(int& max)
{
	eventLog.clear();
	if (heapSize <= 0)
	{
		return false;
	}

	max = moveRootToSortedRegion();

	if (heapSize > 1)
	{
		heapifyWithEvents(0, HEAP_SWAP_SIFT_DOWN);
	}

	logEvent(HEAP_EVENT_DONE, -1, -1, heapSize, 0, 0, heapSize);
	return true;
}

bool MaxHeap::extractMaxSwapOnly(int& max)
{
	if (!canExtractMax())
	{
		return false;
	}

	eventLog.clear();
	max = moveRootToSortedRegion();

	if (heapSize == 0 && isSortedAscending())
	{
		logEvent(HEAP_EVENT_SORT_COMPLETE, 0, -1, totalSize, 0, 0, 0);
	}
	logEvent(HEAP_EVENT_DONE, -1, -1, heapSize, 0, 0, heapSize);
	return true;
}

void MaxHeap::finalizeLastSortedAppend()
{
	if (heapSize == 1 && checkSortedRegion())
	{
		markLastElementSorted();
		if (isSortedAscending())
		{
			logEvent(HEAP_EVENT_SORT_COMPLETE, 0, -1, totalSize, 0, 0, 0);
		}
		logEvent(HEAP_EVENT_DONE, -1, -1, heapSize, 0, 0, heapSize);
	}
}

bool MaxHeap::canExtractMax() const
{
	return heapSize > 0 && isMaxHeap();
}

int MaxHeap::peekMax() const
{
	if (heapSize <= 0)
	{
		return 0;
	}
	return data[0];
}

//4.4 & 4.5 - heap sort 

void MaxHeap::heapSort(const int* arr, int n)
{
	if (n < 0 || (n > 0 && arr == nullptr))
	{
		return;
	}
	if (n == 0)
	{
		clear();
		logEvent(HEAP_EVENT_SORT_COMPLETE, 0, -1, 0, 0, 0, 0);
		logEvent(HEAP_EVENT_DONE, -1, -1, 0, 0, 0, 0);
		return;
	}
	if (!copyArrayIn(arr, n))
	{
		return;
	}
	heapSort();
}

//ascending order sort
void MaxHeap::heapSort()
{
	eventLog.clear();
	if (totalSize <= 0)
	{
		logEvent(HEAP_EVENT_SORT_COMPLETE, 0, -1, 0, 0, 0, 0);
		logEvent(HEAP_EVENT_DONE, -1, -1, 0, 0, 0, 0);
		return;
	}

	heapSize = totalSize;

	//o(n)
	bottomUpBuild();

	//O(n log n)
	while (heapSize > 1) //placing the current largest at the end of the active region
	{
		moveRootToSortedRegion();
		if (heapSize > 1)
		{
			heapifyWithEvents(0, HEAP_SWAP_SIFT_DOWN);
		}
	}

	if (heapSize == 1)
	{
		markLastElementSorted();
	}

	logEvent(HEAP_EVENT_SORT_COMPLETE, 0, -1, totalSize, 0, 0, 0);
	logEvent(HEAP_EVENT_DONE, -1, -1, totalSize, 0, 0, 0);
}

bool MaxHeap::heapSortStep()
{
	if (heapSize <= 0)
	{
		return false;
	}

	eventLog.clear();

	if (!isMaxHeap()) //if the heap is not maxHeap, we need to build it first
	{
		bottomUpBuild();
		logEvent(HEAP_EVENT_DONE, -1, -1, heapSize, 0, 0, heapSize);
		return true;
	}

	//extract max
	moveRootToSortedRegion();

	if (heapSize > 1)
	{
		heapifyWithEvents(0, HEAP_SWAP_SIFT_DOWN);
	}

	if (heapSize == 1 && checkSortedRegion())
	{
		markLastElementSorted();
	}

	if (heapSize == 0 && isSortedAscending())
	{
		logEvent(HEAP_EVENT_SORT_COMPLETE, 0, -1, totalSize, 0, 0, 0);
	}

	logEvent(HEAP_EVENT_DONE, -1, -1, heapSize, 0, 0, heapSize);
	return true;
}


bool MaxHeap::isMaxHeap() const
{
	if (heapSize < 0 || heapSize > totalSize || totalSize > capacity)
	{
		return false;
	}
	for (int i = 0; i < heapSize / 2; i++)
	{
		if (hasViolationAt(i))
		{
			return false;
		}
	}
	return true;
}

bool MaxHeap::checkSortedRegion() const
{
	if (heapSize < 0 || heapSize > totalSize || totalSize > capacity)
	{
		return false;
	}

	for (int i = heapSize; i + 1 < totalSize; i++)
	{
		if (data[i] > data[i + 1])
		{
			return false;
		}
	}

	//every active heap element must be <= the smallest element in the sorted arr
	if (heapSize > 0 && heapSize < totalSize)
	{
		int minSorted = data[heapSize];
		for (int i = 0; i < heapSize; i++)
		{
			if (data[i] > minSorted)
			{
				return false;
			}
		}
	}
	return true;
}

bool MaxHeap::isSortedAscending() const
{
	for (int i = 0; i + 1 < totalSize; i++)
	{
		if (data[i] > data[i + 1])
		{
			return false;
		}
	}
	return true;
}

bool MaxHeap::isValid() const
{
	if (capacity <= 0 || data == nullptr)
	{
		return false;
	}
	if (totalSize < 0 || heapSize < 0 || heapSize > totalSize || totalSize > capacity)
	{
		return false;
	}
	return isMaxHeap() && checkSortedRegion();
}

//reading and writing functions

void MaxHeap::writeHeap(fstream& file) const
{
	file << totalSize << " " << heapSize;
	for (int i = 0; i < totalSize; i++)
	{
		file << " " << data[i];
	}
}

bool MaxHeap::readHeapInternal(fstream& file, bool requireEof)
{
	int parsedTotal = 0;
	int parsedHeap = 0;
	if (!(file >> parsedTotal >> parsedHeap))
	{
		return false;
	}
	if (!areSizesValid(parsedTotal, parsedHeap))
	{
		return false;
	}

	int* temp = nullptr;
	if (parsedTotal > 0)
	{
		temp = new int[parsedTotal];
	}
	for (int i = 0; i < parsedTotal; i++)
	{
		if (!(file >> temp[i]))
		{
			delete[] temp;
			return false;
		}
	}

	if (requireEof)
	{
		char extra;
		if (file >> extra)
		{
			delete[] temp;
			return false;
		}
	}

	
	int oldTotal = totalSize;
	int oldHeap = heapSize;
	int* oldData = nullptr;
	if (oldTotal > 0)
	{
		oldData = new int[oldTotal];
		for (int i = 0; i < oldTotal; i++)
		{
			oldData[i] = data[i];
		}
	}

	commitLoadedValues(temp, parsedTotal, parsedHeap, true);
	delete[] temp;

	if (!isValid())
	{
		commitLoadedValues(oldData, oldTotal, oldHeap, false);
		delete[] oldData;
		return false;
	}

	delete[] oldData;
	return true;
}

bool MaxHeap::readHeap(fstream& file)
{
	return readHeapInternal(file, true);
}

bool MaxHeap::readHeapStream(fstream& file)
{
	return readHeapInternal(file, false);
}

//writes totalSize, heapSize, and array values into a text buffer for undo snapshots
bool MaxHeap::serializeToBuffer(char* buffer, int bufferCapacity, int& length) const
{
	length = 0;
	if (buffer == nullptr || bufferCapacity <= 0)
	{
		return false;
	}
	buffer[0] = '\0';
	if (!appendInt(buffer, bufferCapacity, length, totalSize) ||
		!appendChar(buffer, bufferCapacity, length, ' ') ||
		!appendInt(buffer, bufferCapacity, length, heapSize))
	{
		buffer[0] = '\0';
		length = 0;
		return false;
	}

	for (int i = 0; i < totalSize; i++)
	{
		if (!appendChar(buffer, bufferCapacity, length, ' ') ||
			!appendInt(buffer, bufferCapacity, length, data[i]))
		{
			buffer[0] = '\0';
			length = 0;
			return false;
		}
	}

	if (length >= bufferCapacity)
	{
		buffer[0] = '\0';
		length = 0;
		return false;
	}
	buffer[length] = '\0';
	return true;
}

//restores the heap array and active size from a text snapshot buffer
bool MaxHeap::restoreFromBuffer(const char* buffer)
{
	if (buffer == nullptr)
	{
		return false;
	}

	int pos = 0;
	int parsedTotal = 0;
	int parsedHeap = 0;
	if (!parseNextInt(buffer, pos, parsedTotal)) return false;
	if (!parseNextInt(buffer, pos, parsedHeap)) return false;
	if (!areSizesValid(parsedTotal, parsedHeap))
	{
		return false;
	}

	int* temp = nullptr;
	if (parsedTotal > 0)
	{
		temp = new int[parsedTotal];
	}
	for (int i = 0; i < parsedTotal; i++)
	{
		if (!parseNextInt(buffer, pos, temp[i]))
		{
			delete[] temp;
			return false;
		}
	}

	while (buffer[pos] == ' ' || buffer[pos] == '\t' ||
		buffer[pos] == '\r' || buffer[pos] == '\n')
	{
		pos++;
	}
	if (buffer[pos] != '\0')
	{
		delete[] temp;
		return false;
	}

	int oldTotal = totalSize;
	int oldHeap = heapSize;
	int* oldData = nullptr;
	if (oldTotal > 0)
	{
		oldData = new int[oldTotal];
		for (int i = 0; i < oldTotal; i++)
		{
			oldData[i] = data[i];
		}
	}

	commitLoadedValues(temp, parsedTotal, parsedHeap, true);
	delete[] temp;

	if (!checkSortedRegion())
	{
		commitLoadedValues(oldData, oldTotal, oldHeap, false);
		delete[] oldData;
		return false;
	}

	delete[] oldData;
	return true;
}

bool MaxHeap::applyInverseEvent(const HeapEvent& event)
{
	if (event.type == HEAP_EVENT_SWAP)
	{
		if (event.indexA < 0 || event.indexA >= totalSize ||
			event.indexB < 0 || event.indexB >= totalSize)
		{
			return false;
		}
		data[event.indexA] = event.prevValueA;
		data[event.indexB] = event.prevValueB;
		return true;
	}
	else if (event.type == HEAP_EVENT_SIZE_CHANGE)
	{
		if (event.oldSize < 0 || event.oldSize > totalSize)
		{
			return false;
		}
		heapSize = event.oldSize;
		return true;
	}
	else if (event.type == HEAP_EVENT_INSERT)
	{
		if (event.indexA < 0 || event.indexA >= totalSize || totalSize <= 0)
		{
			return false;
		}
		//shift elements left to close the inserted slot
		for (int i = event.indexA; i + 1 < totalSize; i++)
		{
			data[i] = data[i + 1];
		}
		totalSize--;
		if (heapSize > totalSize)
		{
			heapSize = totalSize;
		}
		return true;
	}
	return true;
}
