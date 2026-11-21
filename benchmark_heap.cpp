#include <iostream>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <iomanip>
#include "heap.h"
using namespace std;

using HighResClock = std::chrono::high_resolution_clock;

static double elapsedMs(HighResClock::time_point start, HighResClock::time_point end)
{
	return std::chrono::duration<double, std::milli>(end - start).count();
}

static void fillRandom(int* arr, int n, unsigned int seed)
{
	srand(seed);
	for (int i = 0; i < n; i++) arr[i] = rand() % 100000;
}

static void fillSorted(int* arr, int n)
{
	for (int i = 0; i < n; i++) arr[i] = i;
}

static void fillReverseSorted(int* arr, int n)
{
	for (int i = 0; i < n; i++) arr[i] = n - i;
}

static void fillDuplicateHeavy(int* arr, int n, unsigned int seed)
{
	srand(seed);
	for (int i = 0; i < n; i++) arr[i] = (rand() % 12) * 10;
}

static bool isArraySortedAscending(const int* arr, int n)
{
	for (int i = 1; i < n; i++)
	{
		if (arr[i - 1] > arr[i]) return false;
	}
	return true;
}

// ============================================================================
// Course Sorting Algorithms (implemented from scratch, no STL containers)
// ============================================================================
struct SortMetrics
{
	long long comparisons;
	long long swapsOrMoves;
	size_t auxBytes;
	const char* auxComplexity;
};

// 1. Insertion Sort: O(n^2) worst/avg, O(n) best, O(1) auxiliary space
static void insertionSort(int* arr, int n, SortMetrics& m)
{
	m.comparisons = 0;
	m.swapsOrMoves = 0;
	m.auxBytes = 0;
	m.auxComplexity = "O(1)";

	for (int i = 1; i < n; i++)
	{
		int key = arr[i];
		int j = i - 1;
		while (j >= 0)
		{
			m.comparisons++;
			if (arr[j] > key)
			{
				arr[j + 1] = arr[j];
				m.swapsOrMoves++;
				j--;
			}
			else
			{
				break;
			}
		}
		arr[j + 1] = key;
		m.swapsOrMoves++;
	}
}

// 2. Merge Sort: O(n log n) always, O(n) auxiliary space
static void mergeSortRange(int* arr, int* tmp, int left, int right, SortMetrics& m)
{
	if (left >= right) return;
	int mid = left + (right - left) / 2;
	mergeSortRange(arr, tmp, left, mid, m);
	mergeSortRange(arr, tmp, mid + 1, right, m);

	int i = left;
	int j = mid + 1;
	int k = left;
	while (i <= mid && j <= right)
	{
		m.comparisons++;
		if (arr[i] <= arr[j])
		{
			tmp[k++] = arr[i++];
		}
		else
		{
			tmp[k++] = arr[j++];
		}
		m.swapsOrMoves++;
	}
	while (i <= mid)
	{
		tmp[k++] = arr[i++];
		m.swapsOrMoves++;
	}
	while (j <= right)
	{
		tmp[k++] = arr[j++];
		m.swapsOrMoves++;
	}
	for (int idx = left; idx <= right; idx++)
	{
		arr[idx] = tmp[idx];
		m.swapsOrMoves++;
	}
}

static void mergeSort(int* arr, int n, SortMetrics& m)
{
	m.comparisons = 0;
	m.swapsOrMoves = 0;
	m.auxBytes = static_cast<size_t>(n) * sizeof(int);
	m.auxComplexity = "O(n)";
	if (n <= 1) return;

	int* tmp = new int[n];
	mergeSortRange(arr, tmp, 0, n - 1, m);
	delete[] tmp;
}

// 3. Quick Sort (median-of-three Hoare partition, tail-call optimised -> O(log n) stack)
static void quickSortRange(int* arr, int low, int high, int depth, int& maxDepth, SortMetrics& m)
{
	while (low < high)
	{
		if (depth > maxDepth) maxDepth = depth;

		int mid = low + (high - low) / 2;
		// Median-of-three pivot value
		int a = arr[low], b = arr[mid], c = arr[high];
		int pivot = b;
		m.comparisons += 2;
		if ((a <= b && b <= c) || (c <= b && b <= a)) pivot = b;
		else if ((b <= a && a <= c) || (c <= a && a <= b)) pivot = a;
		else pivot = c;

		int i = low - 1;
		int j = high + 1;
		while (true)
		{
			do { i++; m.comparisons++; } while (arr[i] < pivot);
			do { j--; m.comparisons++; } while (arr[j] > pivot);
			if (i >= j) break;
			int t = arr[i];
			arr[i] = arr[j];
			arr[j] = t;
			m.swapsOrMoves++;
		}

		// Recurse on smaller half, loop on larger half to bound stack depth to O(log n)
		if (j - low < high - (j + 1))
		{
			quickSortRange(arr, low, j, depth + 1, maxDepth, m);
			low = j + 1;
		}
		else
		{
			quickSortRange(arr, j + 1, high, depth + 1, maxDepth, m);
			high = j;
		}
	}
}

static void quickSort(int* arr, int n, SortMetrics& m)
{
	m.comparisons = 0;
	m.swapsOrMoves = 0;
	m.auxComplexity = "O(log n)";
	int maxDepth = 0;
	if (n > 1)
	{
		quickSortRange(arr, 0, n - 1, 1, maxDepth, m);
	}
	// Approximate stack frame usage (low, high, depth ints per recursive level)
	m.auxBytes = static_cast<size_t>(maxDepth) * 3 * sizeof(int);
}

// ============================================================================
// Experiment 5: Bottom-Up Max Heap Construction (O(n))
// ============================================================================
static void runBuildBenchmark(int n)
{
	int* arr = new int[n];
	MaxHeap h(n);
	h.setEventRecording(false);

	const char* names[2] = { "Random", "Sorted(Asc)" };
	for (int t = 0; t < 2; t++)
	{
		if (t == 0) fillRandom(arr, n, 4100u + static_cast<unsigned int>(n));
		else fillSorted(arr, n);

		h.resetMetrics();
		HighResClock::time_point start = HighResClock::now();
		h.buildMaxHeap(arr, n);
		HighResClock::time_point end = HighResClock::now();

		double ms = elapsedMs(start, end);
		cout << left << setw(8) << n
			<< setw(15) << names[t]
			<< setw(12) << fixed << setprecision(3) << ms
			<< setw(14) << h.getComparisonCount()
			<< setw(12) << h.getSwapCount()
			<< (h.isValid() ? "VALID" : "INVALID") << endl;
	}

	delete[] arr;
}

// ============================================================================
// Experiment 6: Heap Sort Across Distributions (O(n log n))
// ============================================================================
static void runHeapSortBenchmark(int n)
{
	int* arr = new int[n];
	MaxHeap h(n);
	h.setEventRecording(false);

	const char* names[4] = { "Random", "Sorted", "Reverse", "Duplicates" };
	for (int t = 0; t < 4; t++)
	{
		if (t == 0) fillRandom(arr, n, 4500u + static_cast<unsigned int>(n));
		else if (t == 1) fillSorted(arr, n);
		else if (t == 2) fillReverseSorted(arr, n);
		else fillDuplicateHeavy(arr, n, 4600u + static_cast<unsigned int>(n));

		h.resetMetrics();
		HighResClock::time_point start = HighResClock::now();
		h.heapSort(arr, n);
		HighResClock::time_point end = HighResClock::now();

		double ms = elapsedMs(start, end);
		cout << left << setw(8) << n
			<< setw(15) << names[t]
			<< setw(12) << fixed << setprecision(3) << ms
			<< setw(14) << h.getComparisonCount()
			<< setw(12) << h.getSwapCount()
			<< (h.isSortedAscending() ? "SORTED" : "FAIL") << endl;
	}

	delete[] arr;
}

// ============================================================================
// Experiment 7: Sorting Algorithm Comparison (Heap vs Merge vs Quick vs Insertion)
// ============================================================================
static void runSortingComparison(int n)
{
	int* base = new int[n];
	int* work = new int[n];
	MaxHeap h(n);
	h.setEventRecording(false);

	const char* distNames[4] = { "Random", "Sorted", "Reverse", "Duplicates" };
	for (int d = 0; d < 4; d++)
	{
		if (d == 0) fillRandom(base, n, 5100u + static_cast<unsigned int>(n));
		else if (d == 1) fillSorted(base, n);
		else if (d == 2) fillReverseSorted(base, n);
		else fillDuplicateHeavy(base, n, 5200u + static_cast<unsigned int>(n));

		// 1) Heap Sort (in-place on MaxHeap's internal array)
		{
			h.resetMetrics();
			HighResClock::time_point t0 = HighResClock::now();
			h.heapSort(base, n);
			HighResClock::time_point t1 = HighResClock::now();
			cout << left << setw(8) << n
				<< setw(12) << distNames[d]
				<< setw(16) << "Heap Sort"
				<< setw(12) << fixed << setprecision(3) << elapsedMs(t0, t1)
				<< setw(15) << h.getComparisonCount()
				<< setw(15) << h.getSwapCount()
				<< setw(18) << "O(1) (0 B)"
				<< (h.isSortedAscending() ? "OK" : "FAIL") << endl;
		}

		// 2) Merge Sort
		{
			memcpy(work, base, static_cast<size_t>(n) * sizeof(int));
			SortMetrics m;
			HighResClock::time_point t0 = HighResClock::now();
			mergeSort(work, n, m);
			HighResClock::time_point t1 = HighResClock::now();
			cout << left << setw(8) << n
				<< setw(12) << distNames[d]
				<< setw(16) << "Merge Sort"
				<< setw(12) << fixed << setprecision(3) << elapsedMs(t0, t1)
				<< setw(15) << m.comparisons
				<< setw(15) << m.swapsOrMoves
				<< setw(18) << (string(m.auxComplexity) + " (" + to_string(m.auxBytes) + " B)")
				<< (isArraySortedAscending(work, n) ? "OK" : "FAIL") << endl;
		}

		// 3) Quick Sort
		{
			memcpy(work, base, static_cast<size_t>(n) * sizeof(int));
			SortMetrics m;
			HighResClock::time_point t0 = HighResClock::now();
			quickSort(work, n, m);
			HighResClock::time_point t1 = HighResClock::now();
			cout << left << setw(8) << n
				<< setw(12) << distNames[d]
				<< setw(16) << "Quick Sort"
				<< setw(12) << fixed << setprecision(3) << elapsedMs(t0, t1)
				<< setw(15) << m.comparisons
				<< setw(15) << m.swapsOrMoves
				<< setw(18) << (string(m.auxComplexity) + " (" + to_string(m.auxBytes) + " B)")
				<< (isArraySortedAscending(work, n) ? "OK" : "FAIL") << endl;
		}

		// 4) Insertion Sort
		{
			memcpy(work, base, static_cast<size_t>(n) * sizeof(int));
			SortMetrics m;
			HighResClock::time_point t0 = HighResClock::now();
			insertionSort(work, n, m);
			HighResClock::time_point t1 = HighResClock::now();
			cout << left << setw(8) << n
				<< setw(12) << distNames[d]
				<< setw(16) << "Insertion Sort"
				<< setw(12) << fixed << setprecision(3) << elapsedMs(t0, t1)
				<< setw(15) << m.comparisons
				<< setw(15) << m.swapsOrMoves
				<< setw(18) << "O(1) (0 B)"
				<< (isArraySortedAscending(work, n) ? "OK" : "FAIL") << endl;
		}
	}

	delete[] base;
	delete[] work;
}

int main()
{
	int sizes[3] = { 100, 1000, 10000 };

	cout << "=== Section 10: Bottom-Up Max Heap Construction (Event Recording OFF) ===" << endl;
	cout << left << setw(8) << "n" << setw(15) << "Input" << setw(12) << "Time(ms)"
		<< setw(14) << "Comparisons" << setw(12) << "Swaps" << "Check" << endl;
	for (int i = 0; i < 3; i++) runBuildBenchmark(sizes[i]);

	cout << endl;
	cout << "=== Section 10: Heap Sort Benchmark (Event Recording OFF) ===" << endl;
	cout << left << setw(8) << "n" << setw(15) << "Input" << setw(12) << "Time(ms)"
		<< setw(14) << "Comparisons" << setw(12) << "Swaps" << "Check" << endl;
	for (int i = 0; i < 3; i++) runHeapSortBenchmark(sizes[i]);

	cout << endl;
	cout << "=== Section 10: Sorting Algorithm Comparison (Heap vs Merge vs Quick vs Insertion) ===" << endl;
	cout << left << setw(8) << "n" << setw(12) << "Input" << setw(16) << "Algorithm"
		<< setw(12) << "Time(ms)" << setw(15) << "Comparisons"
		<< setw(15) << "Swaps/Moves" << setw(18) << "Aux Space" << "Check" << endl;
	for (int i = 0; i < 3; i++) runSortingComparison(sizes[i]);

	return 0;
}
