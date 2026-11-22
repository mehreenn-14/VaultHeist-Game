# Vault Heist: The Living Vault

A four-act puzzle-strategy game built in **C++** and **SFML 2.6.2** that visualises and gamifies core hierarchical data structures from the ground up: **Binary Trees (Act 1)**, **Binary Search Trees (Act 2)**, **Self-Balancing AVL Trees (Act 3)**, and **Binary Max Heaps & Heap Sort (Act 4)**, plus an **Endless Survival** mode and an interactive **4-Mode Structure Sandbox**.

---

## 1. Getting Started (Download & Setup)

### Prerequisites
- **C++ Compiler** supporting C++17 / C++20 (Visual Studio 2022+ on Windows, or MinGW-w64 `g++`).
- **SFML 2.6.2 (64-bit)** downloaded from the official SFML website matching your compiler toolchain.

### Step 1: Download the Project
Clone the repository or download and extract the project folder so that your root directory contains:
- All `.h` and `.cpp` source files
- The JSON level files (`levels_act1.json`, `levels_act2.json`, `levels_act3.json`, `levels_act4.json`)
- The `assets/` folder (`assets/Audio/`, `assets/Backgrounds/`, `assets/Fonts/`, `assets/Icons/`)

### Step 2: Configure SFML & Build

#### Option A: Visual Studio (`x64`)
1. Open `VaultHeist-DS-Project` folder in Visual Studio.
2. Select the **x64** platform (`Debug` or `Release`).
3. Open **Project Properties -> C/C++ -> General -> Additional Include Directories** and point it to your SFML `include` folder (`<path-to-SFML-2.6.2>/include`).
4. Open **Project Properties -> Linker -> General -> Additional Library Directories** and point it to your SFML `lib` folder (`<path-to-SFML-2.6.2>/lib`).
5. Ensure the SFML runtime DLLs (`sfml-graphics-2.dll`, `sfml-window-2.dll`, `sfml-system-2.dll`, `sfml-audio-2.dll`, `openal32.dll`, or their `-d` debug variants) are in your executable output directory or system `PATH`.
6. Build and run (`Ctrl + F5`), keeping the project root (where `assets/` and `levels_act*.json` live) as the working directory.

#### Option B: Command-Line `g++` (MinGW-w64)
From the project root directory:

```bash
g++ -std=c++17 -O2 -Wall -Wextra \
    main.cpp avl.cpp heap.cpp TreeNode.cpp nodearray.cpp queue.cpp stack.cpp \
    binarytree.cpp bst.cpp EventLog.cpp SaveManager.cpp ScoreSystem.cpp \
    LevelManager.cpp LayoutEngine.cpp AnimationController.cpp Renderer.cpp \
    ScreenManager.cpp StartupScreen.cpp MainMenuScreen.cpp CampaignScreen.cpp \
    GameplayScreen.cpp SandboxScreen.cpp PauseMenu.cpp ResultScreen.cpp \
    FailureScreen.cpp PlaceholderScreen.cpp \
    -I"<path-to-SFML>/include" -L"<path-to-SFML>/lib" \
    -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio \
    -o VaultHeist.exe
```
---

## 2. Course Constraints & Custom Data Structures

Every data structure, helper container, traversal, validator, serializer, and sorting algorithm is implemented from scratch with **no STL containers (`std::vector`, `std::stack`, `std::queue`, `std::map`, etc.)** and **no `<algorithm>` utilities**:

- **Allowed C++ Standard Headers Only:** `<iostream>`, `<string>`, `<fstream>`, `<ctime>`, `<cstdlib>`, `<iomanip>`, `<cmath>` (plus `<SFML/...>` in GUI translation units).
- **Custom Auxiliary Containers:**
  - `stack.h` / `stack.cpp` — Dynamic LIFO stack of `TreeNode*` for iterative traversals, height/size validation, and stack-safe tree destruction.
  - `queue.h` / `queue.cpp` — Dynamic FIFO queue of `TreeNode*` for breadth-first (level-order) traversal and level-order insertion.
  - `nodearray.h` / `nodearray.cpp` — Dynamic integer array for traversal node IDs and range query results.
- **Core Data Structure Hierarchy:**
  - `TreeNode.h` / `TreeNode.cpp` — Base node (`id`, `key`, `left`, `right`, `parent`), recursive & iterative Preorder/Inorder/Postorder/Level-order traversals, $O(n)$ bottom-up diameter, iterative height/count/delete, mirror, and symmetry checks.
  - `binarytree.h` / `binarytree.cpp` — General `BinaryTree` class with validated Pre+In and Post+In tree reconstruction, LCA by ID and by key, root-to-node path extraction, mirror transformation, structural validator (`isValid()`), and preorder buffer serialization.
  - `bst.h` / `bst.cpp` — `BST` class (using `TreeNode`) with iterative stack-safe insertion, duplicate rejection (`EVENT_DUPLICATE`), 3-case deletion (leaf, single child, two children via inorder successor), `findMin`/`findMax`, `successor`/`predecessor`, pruned `rangeQuery` with `HIGHLIGHT_SKIPPED`/`HIGHLIGHT_RESULT` events, iterative `kthSmallest`, $O(h)$ `lca`, and global BST invariant validator (`BST::isValid()`).
  - `avl.h` / `avl.cpp` — `AVLNode : public TreeNode` and `AVLTree : public BST` with bottom-up `height` and subtree `size` maintenance, `balanceFactor`, single & double rotations (`LL`, `RR`, `LR`, `RL`), manual rotation repair (`rotateAtNode`), $O(\log n)$ order statistics (`kth`, `rank`, `countInRange`), cycle-safe & parent-checked `isValid()`, and checked/unchecked snapshot serialization.
  - `heap.h` / `heap.cpp` — 0-indexed `MaxHeap` with $O(n)$ bottom-up `buildMaxHeap`, `siftDown` (`heapify`), `siftUpWithEvents`, `insert`, `extractMax`, in-place `heapSort` and single-step `heapSortStep`, parent-child swap validator (`isValidParentChildSwap`), `isMaxHeap()`, `checkSortedRegion()`, and inverse-event undo support.

---

## 3. Architecture & Separation of Concerns

```
+-----------------------------------------------------------------------+
|                           ScreenManager                               |
|  StartupScreen -> MainMenuScreen -> CampaignScreen -> GameplayScreen  |
|                                  -> SandboxScreen                     |
|                                  -> PauseMenu / Result / Failure      |
+-----------------------------------+-----------------------------------+
                                    |
                                    v
+-----------------------------------------------------------------------+
|                            LevelManager                               |
|  - Loads JSON levels (levels_act1..4.json) with built-in fallbacks    |
|  - Orchestrates 21 campaign levels + Endless Survival                 |
|  - Manages multi-step undo ring, ScoreSystem, and SaveManager (V3)    |
+----------------+------------------+------------------+----------------+
                 |                  |                  |
                 v                  v                  v
        +----------------+ +----------------+ +----------------+
        |  BinaryTree /  | |    AVLTree     | |    MaxHeap     |
        |      BST       | |  (Act 3 + OS)  | | (Act 4 + Sort) |
        +--------+-------+ +--------+-------+ +--------+-------+
                 |                  |                  |
                 +------------------+------------------+
                                    | Emits discrete events
                                    v
                     +------------------------------+
                     |   EventLog / HeapEventLog    |
                     |  (8192-event capacity each)  |
                     +--------------+---------------+
                                    |
                                    v
+-----------------------------------------------------------------------+
|        LayoutEngine + AnimationController + Renderer (SFML)           |
|  - O(n) inorder X / depth Y tree layout & dual tree+array heap layout |
|  - Step-by-step playback, scrubber seek, pause, step back/forward     |
|  - Colorblind badges ([!]/[v]/[S]) & non-colour status pills          |
+-----------------------------------------------------------------------+
```

---

## 4. Campaign Acts & Levels

| Act | Level | Title | Mode | Core Concept Tested |
| :--- | :--- | :--- | :--- | :--- |
| **Act 1: Binary Tree** | `1.1` | The Patrol Route | `traversal` | All 4 traversals: Preorder, Inorder, Postorder, Level-Order |
| | `1.2` | Decode the Blueprint | `reconstruct` | Drag-and-drop / Pre+In & Post+In tree reconstruction |
| | `1.3` | Upward Alarm | `height_diameter` | Bottom-up node heights & longest path diameter |
| | `1.4` | Escape Route Junction | `lca_path` | Lowest Common Ancestor & path tracing between two rooms |
| | `1.5` | Mirror the Vault | `mirror` | Subtree child swap & tree reflection symmetry |
| **Act 2: BST** | `2.1` | Search Heist | `bst_search` | $O(h)$ directional search path comparisons |
| | `2.2` | Stash Loot | `bst_insert` | Leaf insertion & explicit duplicate key rejection |
| | `2.3` | Steal and Collapse | `bst_delete` | 3-case deletion (leaf, 1-child splice, 2-child inorder successor) |
| | `2.4` | Range Raid | `bst_range` | Pruned range query `[lo, hi]` with skipped-subtree visualization |
| | `2.5` | Boss: The Lazy Architect | `bst_boss` | Degenerate skewed BST vs balanced AVL alarm budget comparison |
| **Act 3: AVL Tree** | `3.1` | Read the Badges | `badges` | Identifying unbalanced rooms ($\|\text{BF}\| > 1$) |
| | `3.2` | Single Rotations | `single_rot` | Manual `LL` (Rotate Right) & `RR` (Rotate Left) at lowest pivot |
| | `3.3` | Double Rotations | `double_rot` | Two-step `LR` and `RL` case identification and child-then-pivot repair |
| | `3.4` | Auto + Prediction | `predict` | Predicting `NONE`, `LL`, `RR`, `LR`, or `RL` before insertion/deletion |
| | `3.4B` | Architect's Gauntlet | `predict` | High-density multi-wave rotation prediction gauntlet |
| | `3.5` | Boss: Order-Statistic | `boss_os` | $O(\log n)$ `kth`, `rank`, and `countInRange` using subtree `size` |
| | `Endless` | Endless Survival | `endless` | Timed survival waves with accelerating intervals & leaderboard |
| **Act 4: Max Heap** | `4.1` | Activate the Vault | `heap_build` | Parent-child sift-down swaps & $O(n)$ bottom-up `buildMaxHeap` |
| | `4.2` | Repair Security Locks | `heap_repair` | Targeted `siftDown` / `siftUp` violation repair |
| | `4.3` | Extract Greatest Treasure | `heap_extract` | Repeated `extractMax` into the ascending sorted suffix |
| | `4.4` | Beat the Clock | `heap_race` | Minimum-swap heap restoration under tight alarm capacity |
| | `4.5` | Boss: The Final Vault | `heap_boss` | Full in-place Heap Sort (`buildMaxHeap` + $n$ extractions) |

---

## 5. Controls & Accessibility

- **Mouse Left-Click:** Select room node / heap index, click action buttons, drag Level `1.2` tokens onto `[+L]` / `[+R]` drop targets, or scrub the animation timeline.
- **Mouse Wheel / Canvas Drag:** Smooth zoom (`0.30x` to `25.0x`) and pan across large trees/heaps (up to 200+ nodes).
- **Keyboard Shortcuts (Gameplay & Sandbox):**
  - `Space`: Play / Pause step-by-step animation playback.
  - `Left` / `Right` Arrow: Step backward / forward one discrete event in `EventLog`.
  - `L` / `P` (or `R`): Manual Rotate Left / Rotate Right at selected AVL node.
  - `K` / `R`: Query `kth(k)` or `rank(x)` in Sandbox.
  - `G`: Generate 200-node stress-test structure in Sandbox (`AVL`, `MaxHeap`, `BST`, `BinaryTree`).
  - `Z` / `U`: Undo last operation via snapshot restoration.
  - `F`: Auto-fit camera to structure bounds.
  - `Esc`: Open Pause Menu (with Audio and Colorblind Symbol Badges `[!]`/`[v]`/`[S]` toggles persisted to `settings.txt`).
