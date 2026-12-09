#include <iostream>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <string>
#include "core/heap.h"

static double elapsedMs(std::clock_t start, std::clock_t end)
{
	return (static_cast<double>(end - start) * 1000.0) / static_cast<double>(CLOCKS_PER_SEC);
}

static unsigned int gLcgState = 4100u;
static void lcgSeed(unsigned int seed) { gLcgState = (seed != 0u) ? seed : 1u; }
static unsigned int lcgNext()
{
	gLcgState = gLcgState * 1664525u + 1013904223u;
	return gLcgState;
}

static void copyIntArray(int* dst, const int* src, int n)
{
	for (int i = 0; i < n; i++)
	{
		dst[i] = src[i];
	}
}

static void fillRandom(int* arr, int n, unsigned int seed)
{
	lcgSeed(seed);
	for (int i = 0; i < n; i++) arr[i] = static_cast<int>(lcgNext() % 1000000u);
}

static void fillSorted(int* arr, int n)
{
	for (int i = 0; i < n; i++) arr[i] = i + 1;
}

static void fillReverseSorted(int* arr, int n)
{
	for (int i = 0; i < n; i++) arr[i] = n - i;
}

static void fillDuplicateHeavy(int* arr, int n, unsigned int seed)
{
	lcgSeed(seed);
	for (int i = 0; i < n; i++) arr[i] = static_cast<int>(lcgNext() % 12u) * 10;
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
	std::size_t auxBytes;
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
	m.auxBytes = static_cast<std::size_t>(n) * sizeof(int);
	m.auxComplexity = "O(n)";
	if (n <= 1) return;

	int* tmp = new int[n];
	mergeSortRange(arr, tmp, 0, n - 1, m);
	delete[] tmp;
}

// 3. Quick Sort (median-of-three Hoare partition, tail-call optimised -> O(log n) stack)
static int medianOfThreePivot(int a, int b, int c, SortMetrics& m)
{
	m.comparisons++;
	if (a <= b)
	{
		m.comparisons++;
		if (b <= c) return b;
		m.comparisons++;
		return (a <= c) ? c : a;
	}
	else
	{
		m.comparisons++;
		if (a <= c) return a;
		m.comparisons++;
		return (b <= c) ? c : b;
	}
}

static void quickSortRange(int* arr, int low, int high, int depth, int& maxDepth, SortMetrics& m)
{
	while (low < high)
	{
		if (depth > maxDepth) maxDepth = depth;

		int mid = low + (high - low) / 2;
		int pivot = medianOfThreePivot(arr[low], arr[mid], arr[high], m);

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
	m.auxBytes = static_cast<std::size_t>(maxDepth) * 3 * sizeof(int);
}

// ============================================================================
// Experiment 5: Bottom-Up buildMaxHeap O(n) vs Repeated Insert O(n log n)
// ============================================================================
static void runBuildBenchmark(int n)
{
	int* arr = new int[n];
	MaxHeap h(n);
	h.setEventRecording(false);
	int reps = (n <= 100) ? 500 : ((n <= 1000) ? 80 : 10);

	const char* names[3] = { "Random", "Sorted(Asc)", "Reverse(Desc)" };
	for (int t = 0; t < 3; t++)
	{
		if (t == 0) fillRandom(arr, n, 4100u + static_cast<unsigned int>(n));
		else if (t == 1) fillSorted(arr, n);
		else fillReverseSorted(arr, n);

		// A) Bottom-up O(n) buildMaxHeap
		std::clock_t startBuild = std::clock();
		for (int r = 0; r < reps; r++)
		{
			h.resetMetrics();
			h.buildMaxHeap(arr, n);
		}
		std::clock_t endBuild = std::clock();
		double buildMs = elapsedMs(startBuild, endBuild) / static_cast<double>(reps);
		int buildCmps = h.getComparisonCount();
		int buildSwaps = h.getSwapCount();
		bool buildValid = h.isValid();

		// B) Top-down O(n log n) repeated insert
		std::clock_t startIns = std::clock();
		for (int r = 0; r < reps; r++)
		{
			h.clear();
			h.resetMetrics();
			for (int i = 0; i < n; i++)
			{
				h.insert(arr[i]);
			}
		}
		std::clock_t endIns = std::clock();
		double insMs = elapsedMs(startIns, endIns) / static_cast<double>(reps);
		int insCmps = h.getComparisonCount();
		int insSwaps = h.getSwapCount();
		bool insValid = h.isValid();

		std::cout << std::left << std::setw(8) << n
			<< std::setw(15) << names[t]
			<< std::setw(16) << "buildMaxHeap"
			<< std::setw(12) << std::fixed << std::setprecision(4) << buildMs
			<< std::setw(14) << buildCmps
			<< std::setw(12) << buildSwaps
			<< (buildValid ? "VALID" : "INVALID") << std::endl;

		std::cout << std::left << std::setw(8) << n
			<< std::setw(15) << names[t]
			<< std::setw(16) << "RepeatedInsert"
			<< std::setw(12) << std::fixed << std::setprecision(4) << insMs
			<< std::setw(14) << insCmps
			<< std::setw(12) << insSwaps
			<< (insValid ? "VALID" : "INVALID") << std::endl;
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
	int reps = (n <= 100) ? 200 : ((n <= 1000) ? 30 : 3);

	const char* names[4] = { "Random", "Sorted", "Reverse", "Duplicates" };
	for (int t = 0; t < 4; t++)
	{
		if (t == 0) fillRandom(arr, n, 4500u + static_cast<unsigned int>(n));
		else if (t == 1) fillSorted(arr, n);
		else if (t == 2) fillReverseSorted(arr, n);
		else fillDuplicateHeavy(arr, n, 4600u + static_cast<unsigned int>(n));

		std::clock_t start = std::clock();
		for (int r = 0; r < reps; r++)
		{
			h.loadUnsortedArray(arr, n);
			h.resetMetrics();
			h.heapSort();
		}
		std::clock_t end = std::clock();

		double ms = elapsedMs(start, end) / static_cast<double>(reps);
		std::cout << std::left << std::setw(8) << n
			<< std::setw(15) << names[t]
			<< std::setw(12) << std::fixed << std::setprecision(4) << ms
			<< std::setw(14) << h.getComparisonCount()
			<< std::setw(12) << h.getSwapCount()
			<< (h.isSortedAscending() ? "SORTED" : "FAIL") << std::endl;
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
	int fastReps = (n <= 100) ? 200 : ((n <= 1000) ? 25 : 3);
	int insReps  = (n <= 100) ? 200 : ((n <= 1000) ? 15 : 1);

	const char* distNames[4] = { "Random", "Sorted", "Reverse", "Duplicates" };
	for (int d = 0; d < 4; d++)
	{
		if (d == 0) fillRandom(base, n, 5100u + static_cast<unsigned int>(n));
		else if (d == 1) fillSorted(base, n);
		else if (d == 2) fillReverseSorted(base, n);
		else fillDuplicateHeavy(base, n, 5200u + static_cast<unsigned int>(n));

		// 1) Heap Sort (in-place on MaxHeap's internal array, including buildMaxHeap)
		{
			std::clock_t t0 = std::clock();
			for (int r = 0; r < fastReps; r++)
			{
				h.loadUnsortedArray(base, n);
				h.resetMetrics();
				h.heapSort();
			}
			std::clock_t t1 = std::clock();
			std::cout << std::left << std::setw(8) << n
				<< std::setw(12) << distNames[d]
				<< std::setw(16) << "Heap Sort"
				<< std::setw(12) << std::fixed << std::setprecision(4) << (elapsedMs(t0, t1) / static_cast<double>(fastReps))
				<< std::setw(15) << h.getComparisonCount()
				<< std::setw(15) << h.getSwapCount()
				<< std::setw(18) << "O(1) (0 B)"
				<< (h.isSortedAscending() ? "OK" : "FAIL") << std::endl;
		}

		// 2) Merge Sort
		{
			SortMetrics m;
			std::clock_t t0 = std::clock();
			for (int r = 0; r < fastReps; r++)
			{
				copyIntArray(work, base, n);
				mergeSort(work, n, m);
			}
			std::clock_t t1 = std::clock();
			std::cout << std::left << std::setw(8) << n
				<< std::setw(12) << distNames[d]
				<< std::setw(16) << "Merge Sort"
				<< std::setw(12) << std::fixed << std::setprecision(4) << (elapsedMs(t0, t1) / static_cast<double>(fastReps))
				<< std::setw(15) << m.comparisons
				<< std::setw(15) << m.swapsOrMoves
				<< std::setw(18) << (std::string(m.auxComplexity) + " (" + std::to_string(m.auxBytes) + " B)")
				<< (isArraySortedAscending(work, n) ? "OK" : "FAIL") << std::endl;
		}

		// 3) Quick Sort
		{
			SortMetrics m;
			std::clock_t t0 = std::clock();
			for (int r = 0; r < fastReps; r++)
			{
				copyIntArray(work, base, n);
				quickSort(work, n, m);
			}
			std::clock_t t1 = std::clock();
			std::cout << std::left << std::setw(8) << n
				<< std::setw(12) << distNames[d]
				<< std::setw(16) << "Quick Sort"
				<< std::setw(12) << std::fixed << std::setprecision(4) << (elapsedMs(t0, t1) / static_cast<double>(fastReps))
				<< std::setw(15) << m.comparisons
				<< std::setw(15) << m.swapsOrMoves
				<< std::setw(18) << (std::string(m.auxComplexity) + " (" + std::to_string(m.auxBytes) + " B)")
				<< (isArraySortedAscending(work, n) ? "OK" : "FAIL") << std::endl;
		}

		// 4) Insertion Sort
		{
			SortMetrics m;
			std::clock_t t0 = std::clock();
			for (int r = 0; r < insReps; r++)
			{
				copyIntArray(work, base, n);
				insertionSort(work, n, m);
			}
			std::clock_t t1 = std::clock();
			std::cout << std::left << std::setw(8) << n
				<< std::setw(12) << distNames[d]
				<< std::setw(16) << "Insertion Sort"
				<< std::setw(12) << std::fixed << std::setprecision(4) << (elapsedMs(t0, t1) / static_cast<double>(insReps))
				<< std::setw(15) << m.comparisons
				<< std::setw(15) << m.swapsOrMoves
				<< std::setw(18) << "O(1) (0 B)"
				<< (isArraySortedAscending(work, n) ? "OK" : "FAIL") << std::endl;
		}
	}

	delete[] base;
	delete[] work;
}

int main()
{
	int sizes[3] = { 100, 1000, 10000 };

	std::cout << "=== Section 10: Bottom-Up buildMaxHeap O(n) vs Repeated Insert O(n log n) (Event Recording OFF) ===" << std::endl;
	std::cout << std::left << std::setw(8) << "n" << std::setw(15) << "Input" << std::setw(16) << "Method"
		<< std::setw(12) << "Time(ms)" << std::setw(14) << "Comparisons" << std::setw(12) << "Swaps" << "Check" << std::endl;
	for (int i = 0; i < 3; i++) runBuildBenchmark(sizes[i]);

	std::cout << std::endl;
	std::cout << "=== Section 10: Heap Sort Benchmark (Event Recording OFF) ===" << std::endl;
	std::cout << std::left << std::setw(8) << "n" << std::setw(15) << "Input" << std::setw(12) << "Time(ms)"
		<< std::setw(14) << "Comparisons" << std::setw(12) << "Swaps" << "Check" << std::endl;
	for (int i = 0; i < 3; i++) runHeapSortBenchmark(sizes[i]);

	std::cout << std::endl;
	std::cout << "=== Section 10: Sorting Algorithm Comparison (Heap vs Merge vs Quick vs Insertion) ===" << std::endl;
	std::cout << std::left << std::setw(8) << "n" << std::setw(12) << "Input" << std::setw(16) << "Algorithm"
		<< std::setw(12) << "Time(ms)" << std::setw(15) << "Comparisons"
		<< std::setw(15) << "Swaps/Moves" << std::setw(18) << "Aux Space" << "Check" << std::endl;
	for (int i = 0; i < 3; i++) runSortingComparison(sizes[i]);

	return 0;
}
