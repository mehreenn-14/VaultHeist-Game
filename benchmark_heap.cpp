#include <iostream>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include "heap.h"
using namespace std;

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
		clock_t start = clock();
		h.buildMaxHeap(arr, n);
		clock_t end = clock();

		double ms = 1000.0 * static_cast<double>(end - start) / static_cast<double>(CLOCKS_PER_SEC);
		cout << left << setw(8) << n
			<< setw(15) << names[t]
			<< setw(12) << fixed << setprecision(3) << ms
			<< setw(14) << h.getComparisonCount()
			<< setw(12) << h.getSwapCount()
			<< (h.isValid() ? "VALID" : "INVALID") << endl;
	}

	delete[] arr;
}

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
		clock_t start = clock();
		h.heapSort(arr, n);
		clock_t end = clock();

		double ms = 1000.0 * static_cast<double>(end - start) / static_cast<double>(CLOCKS_PER_SEC);
		cout << left << setw(8) << n
			<< setw(15) << names[t]
			<< setw(12) << fixed << setprecision(3) << ms
			<< setw(14) << h.getComparisonCount()
			<< setw(12) << h.getSwapCount()
			<< (h.isSortedAscending() ? "SORTED" : "FAIL") << endl;
	}

	delete[] arr;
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

	return 0;
}
