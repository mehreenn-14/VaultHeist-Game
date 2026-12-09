# Vault Heist — Comprehensive Test & Benchmark Report

## 1. Unit Test Suite Summary (424 / 424 Passing, 0 Warnings)

All four unit test suites were compiled with `g++ -std=c++17 -Wall -Wextra` using **only allowed standard headers** (`<iostream>`, `<string>`, `<fstream>`, `<ctime>`, `<cstdlib>`, `<iomanip>`, `<cmath>`) and zero STL containers.

| Test Suite Executable | Source File | Focus Area | Checks Run | Passed | Failed | Compiler Warnings |
| :--- | :--- | :--- | :---: | :---: | :---: | :---: |
| `test_binarytree` | `tests/test_binarytree.cpp` | Act 1 `BinaryTree` & `TreeNode` | 51 | **51** | 0 | 0 |
| `test_bst` | `tests/test_bst.cpp` | Act 2 `BST` & 1,500-node Skewed Safety | 50 | **50** | 0 | 0 |
| `test_avl` | `tests/test_avl.cpp` | Act 3 `AVLTree`, Order Stats, `SaveManager`, `ScoreSystem`, `LevelManager` | 215 | **215** | 0 | 0 |
| `test_heap` | `tests/test_heap.cpp` | Act 4 `MaxHeap`, `HeapSort`, Snapshots & `LevelManager` | 108 | **108** | 0 | 0 |
| **Total** | | **All 4 Acts + Core Systems** | **424** | **424** | **0** | **0** |

### Key Verified Invariants Across Unit Tests
1. **Act 1 (`test_binarytree.cpp`):**
   - Exact equivalence between recursive and iterative `Preorder`, `Inorder`, `Postorder`, plus `Level-Order` across empty, single-node, complete, and skewed trees.
   - `buildFromPreIn` and `buildFromPostIn` round-trip reconstruction and safe rejection of mismatched/corrupt traversals without memory leaks or clobbering the live tree.
   - `mirrorTree` double-reflection identity, `isSymmetric()`, and verification that `EVENT_SWAP_VALUE` fires only on internal nodes with children.
   - `findLCAByKey` and `findLCAById`, $O(n)$ bottom-up `getDiameter()` (including longest paths contained entirely inside one subtree), parent-link validation (`BinaryTree::isValid()`), and buffer snapshot round-trips.
2. **Act 2 (`test_bst.cpp`):**
   - `insert`, duplicate rejection (`EVENT_DUPLICATE`), `search` step/comparison counts, `findMin`/`findMax`, and `successor`/`predecessor` for present and non-present query keys.
   - All 4 deletion cases: missing key, leaf, 1-left-child, 1-right-child, and 2-children root replacement via inorder successor.
   - `rangeQuery(lo, hi)` pruning (`HIGHLIGHT_SKIPPED` and `HIGHLIGHT_RESULT`), `lo > hi` empty range handling, `kthSmallest(1..n)` and out-of-bounds rejection, and $O(h)$ `BST::lca`.
   - Stack-safe iterative insertion, validation, `kthSmallest(1200)`, and destruction on a **1,500-node degenerate skewed BST** (`height == 1500`).
3. **Act 3 (`test_avl.cpp`):**
   - Single (`LL`, `RR`) and double (`LR`, `RL`) rotations, verifying that `LR`/`RL` emit 2 `EVENT_ROTATE` events (child rotation + pivot rotation) while incrementing `rotationCount` by 1.
   - Deletions with heavy-child `BF == 0`, 1-left-child, 1-right-child, 2-child root deletion (preserving root node ID and logging 3 `EVENT_VISIT` steps), and **cascading multi-rotation deletion** on a 12-node Fibonacci AVL tree where a single `remove(12)` triggers 2 rotations.
   - 150-step randomized insert/delete stress test verifying `isValid()`, `kth(1..n)`, and dense `rank(0..85)` against a sorted reference array after every single operation with 0 dropped events.
   - Validator detection of corrupted height, corrupted size, BST ordering violation, corrupted `parent` pointer, cycles, and shared DAG nodes.
   - `SaveManager` V3 round-trip persistence (saving/loading both `AVLTree` and `MaxHeap`), `restoreSnapshotUnchecked` for mid-repair Level 3.3 undo, and campaign progression across all 22 nodes.
4. **Act 4 (`test_heap.cpp`):**
   - 0-indexed parent/child index arithmetic, `buildMaxHeap` across empty, singleton, duplicates, already-heap (0 swaps), ascending, and random arrays.
   - Direct unit tests for `heapify(0)` (`siftDown`) and `siftUpWithEvents(idx)` ending with `HEAP_EVENT_DONE`.
   - `insert`, `extractMax`, and `heapSort` across empty, singleton, duplicates, negative values, sorted, reverse-sorted, and 250-element random arrays verified against reference insertion sort.
   - `isValidParentChildSwap` rejection of non-parent-child pairs and smaller-child swaps, `applyInverseEvent` swap reversal, and `restoreFromBuffer` rejection of trailing garbage and invalid sorted suffixes.

---

## 2. Section 10 Experimental Benchmark Results

All benchmarks were compiled with `g++ -std=c++17 -O2 -Wall -Wextra` and executed with `setEventRecording(false)` so measurements reflect pure algorithmic performance.

### 2.1 Experiment A: `AVLTree` vs Plain `BST` (`benchmark_avl.cpp`)

| $N$ | Metric | Sorted `AVLTree` | Sorted `BST` | Random `AVLTree` | Random `BST` |
| :---: | :--- | :---: | :---: | :---: | :---: |
| **100** | Final Height | **7** | 100 | **8** | 16 |
| | Build Time (ms) | 0.080 ms | 0.000 ms | 0.080 ms | 0.060 ms |
| | 10,000 Searches (Avg Cmp / Time) | **5.789 cmp** (3.0 ms) | 50.596 cmp (10.0 ms) | **5.879 cmp** (2.0 ms) | 8.637 cmp (2.0 ms) |
| | Insert Rotations (Total / Avg) | 93 (0.930/op) | 0 | 54 (0.540/op) | 0 |
| | Delete Rotations (Avg / Max per op) | 0.460/op (Max: 1) | 0 | 0.280/op (Max: 2) | 0 |
| | 1,000 `kth` Queries (`AVL::kth` vs `BST::kthSmallest`) | **0.150 ms** ($O(\log n)$) | — | — | 2.000 ms ($O(n)$) |
| **1,000** | Final Height | **10** | 1,000 | **12** | 24 |
| | Build Time (ms) | **1.000 ms** | 9.000 ms | 0.600 ms | 0.267 ms |
| | 10,000 Searches (Avg Cmp / Time) | **8.990 cmp** (3.0 ms) | 497.774 cmp (89.0 ms) | **9.194 cmp** (3.0 ms) | 12.295 cmp (2.0 ms) |
| | Insert Rotations (Total / Avg) | 990 (0.990/op) | 0 | 453 (0.453/op) | 0 |
| | Delete Rotations (Avg / Max per op) | 0.496/op (Max: 1) | 0 | 0.270/op (Max: 3) | 0 |
| | 1,000 `kth` Queries (`AVL::kth` vs `BST::kthSmallest`) | **0.150 ms** ($O(\log n)$) | — | — | 8.000 ms ($O(n)$) |
| **10,000** | Final Height | **14** | 10,000 | **16** | 32 |
| | Build Time (ms) | **7.000 ms** | 853.000 ms | 14.000 ms | 4.000 ms |
| | 10,000 Searches (Avg Cmp / Time) | **12.365 cmp** (5.0 ms) | 4,940.614 cmp (1,163.0 ms) | **12.604 cmp** (5.0 ms) | 16.544 cmp (5.0 ms) |
| | Insert Rotations (Total / Avg) | 9,986 (0.999/op) | 0 | 4,577 (0.458/op) | 0 |
| | Delete Rotations (Avg / Max per op) | 0.499/op (Max: 1) | 0 | 0.307/op (Max: 6) | 0 |
| | 1,000 `kth` Queries (`AVL::kth` vs `BST::kthSmallest`) | **0.400 ms** ($O(\log n)$) | — | — | 225.000 ms ($O(n)$) |

**Analysis:**
- On sorted input of $N = 10,000$, a plain `BST` degenerates into a chain of height $10,000$, requiring $\Theta(n^2)$ build time ($853\text{ ms}$) and averaging $4,940.6$ comparisons per search ($1,163\text{ ms}$ for 10,000 searches). By contrast, `AVLTree` maintains a worst-case height of $14 \le 1.44 \log_2(N+2)$, building in $7.0\text{ ms}$ ($121\times$ faster) and averaging just $12.365$ comparisons per search ($232\times$ faster).
- Augmenting each `AVLNode` with subtree `size` accelerates 1,000 `kth(k)` order-statistic queries at $N = 10,000$ from $225.0\text{ ms}$ ($O(n)$ inorder traversal in `BST::kthSmallest`) down to $0.400\text{ ms}$ ($O(\log n)$ binary search on subtree sizes — a **$562\times$ speedup** with identical checksums).

---

### 2.2 Experiment B: Bottom-Up `buildMaxHeap` $O(n)$ vs Repeated `insert` $O(n \log n)$ (`benchmark_heap.cpp`)

| $N$ | Input Distribution | Method | Time (ms) | Comparisons | Swaps | Validity Check |
| :---: | :--- | :--- | :---: | :---: | :---: | :---: |
| **100** | Random | `buildMaxHeap` $O(n)$ | 0.0020 | **173** | **67** | `VALID` |
| | Random | `RepeatedInsert` $O(n \log n)$ | 0.0020 | 207 | 111 | `VALID` |
| | Sorted (Ascending) | `buildMaxHeap` $O(n)$ | **0.0020** | **190** | **96** | `VALID` |
| | Sorted (Ascending) | `RepeatedInsert` $O(n \log n)$ | 0.0060 | 480 | 480 | `VALID` |
| | Reverse (Descending) | `buildMaxHeap` $O(n)$ | 0.0020 | 99 | 0 | `VALID` |
| | Reverse (Descending) | `RepeatedInsert` $O(n \log n)$ | 0.0020 | 99 | 0 | `VALID` |
| **1,000** | Random | `buildMaxHeap` $O(n)$ | 0.0625 | **1,843** | **731** | `VALID` |
| | Random | `RepeatedInsert` $O(n \log n)$ | 0.0375 | 2,207 | 1,218 | `VALID` |
| | Sorted (Ascending) | `buildMaxHeap` $O(n)$ | **0.0250** | **1,982** | **992** | `VALID` |
| | Sorted (Ascending) | `RepeatedInsert` $O(n \log n)$ | 0.0500 | 7,987 | 7,987 | `VALID` |
| | Reverse (Descending) | `buildMaxHeap` $O(n)$ | 0.0375 | 999 | 0 | `VALID` |
| | Reverse (Descending) | `RepeatedInsert` $O(n \log n)$ | 0.0500 | 999 | 0 | `VALID` |
| **10,000** | Random | `buildMaxHeap` $O(n)$ | 0.6000 | **18,676** | **7,341** | `VALID` |
| | Random | `RepeatedInsert` $O(n \log n)$ | 0.5000 | 22,404 | 12,411 | `VALID` |
| | Sorted (Ascending) | `buildMaxHeap` $O(n)$ | **0.5000** | **19,982** | **9,992** | `VALID` |
| | Sorted (Ascending) | `RepeatedInsert` $O(n \log n)$ | 1.3000 | 113,631 | 113,631 | `VALID` |
| | Reverse (Descending) | `buildMaxHeap` $O(n)$ | **0.1000** | 9,999 | 0 | `VALID` |
| | Reverse (Descending) | `RepeatedInsert` $O(n \log n)$ | 0.5000 | 9,999 | 0 | `VALID` |

**Analysis:**
- On worst-case ascending input (`1..10,000`), top-down repeated insertion sifts every new maximum all the way from a leaf to the root, performing $113,631$ comparisons and $113,631$ swaps ($\Theta(n \log n)$). Bottom-up `buildMaxHeap` performs only $19,982 < 2N$ comparisons and $9,992 < N$ swaps ($\Theta(n)$), cutting swaps by **$11.4\times$**.

---

### 2.3 Experiment C: Sorting Algorithm Comparison at $N = 10,000$ (`benchmark_heap.cpp`)

| Input Distribution ($N = 10,000$) | Algorithm | Time (ms) | Comparisons | Swaps / Moves | Auxiliary Space | Status |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| **Random** | **Heap Sort** | 2.6667 | 235,553 | 124,373 | **$O(1)$ (0 B)** | `OK` |
| | **Merge Sort** | 1.6667 | 120,456 | 267,232 | $O(n)$ (40,000 B) | `OK` |
| | **Quick Sort** | 1.0000 | 196,099 | 32,026 | $O(\log n)$ (120 B) | `OK` |
| | **Insertion Sort** | 38.0000 | 24,947,182 | 24,947,194 | $O(1)$ (0 B) | `OK` |
| **Sorted (Ascending)** | **Heap Sort** | 4.6667 | 244,460 | 131,956 | **$O(1)$ (0 B)** | `OK` |
| | **Merge Sort** | 0.6667 | 69,008 | 267,232 | $O(n)$ (40,000 B) | `OK` |
| | **Quick Sort** | 0.3333 | 163,613 | 0 | $O(\log n)$ (156 B) | `OK` |
| | **Insertion Sort** | 0.0000 | 9,999 | 9,999 | $O(1)$ (0 B) | `OK` |
| **Reverse (Descending)** | **Heap Sort** | 3.6667 | 226,682 | 116,696 | **$O(1)$ (0 B)** | `OK` |
| | **Merge Sort** | 0.6667 | 64,608 | 267,232 | $O(n)$ (40,000 B) | `OK` |
| | **Quick Sort** | 0.3333 | 163,615 | 5,000 | $O(\log n)$ (156 B) | `OK` |
| | **Insertion Sort** | 67.0000 | 49,995,000 | 50,004,999 | $O(1)$ (0 B) | `OK` |
| **Duplicate-Heavy** | **Heap Sort** | 3.6667 | 220,700 | 114,547 | **$O(1)$ (0 B)** | `OK` |
| | **Merge Sort** | 0.6667 | 117,675 | 267,232 | $O(n)$ (40,000 B) | `OK` |
| | **Quick Sort** | 0.6667 | 178,949 | 55,301 | $O(\log n)$ (132 B) | `OK` |
| | **Insertion Sort** | 28.0000 | 22,903,136 | 22,903,139 | $O(1)$ (0 B) | `OK` |

**Analysis:**
- **Heap Sort** is the only comparison sort that simultaneously guarantees **$O(n \log n)$ worst-case time** across all four distributions ($2.67\text{–}4.67\text{ ms}$ at $N = 10,000$) and **$O(1)$ auxiliary memory (0 extra bytes)**.
- **Merge Sort** achieves fewer comparisons ($120,456$ vs $235,553$ on random input) at the cost of $O(n)$ auxiliary buffer allocation ($40,000\text{ B}$) and $267,232$ array moves.
- **Quick Sort** (with median-of-three pivot and smaller-half tail recursion) has the fastest cache-friendly random runtime ($1.00\text{ ms}$) and $O(\log n)$ stack space ($120\text{–}156\text{ B}$), whereas **Insertion Sort** excels on already-sorted input ($9,999$ comparisons) but degrades to $\Theta(n^2)$ ($49,995,000$ comparisons, $67.0\text{ ms}$) on reverse-sorted input.
