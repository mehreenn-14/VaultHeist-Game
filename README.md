<div align="center">

# Vault Heist: The Living Vault

**A tactical C++20 & SFML 2.6.2 puzzle-strategy game that turns core hierarchical data structures into an interactive heist campaign — built from scratch with zero STL containers.**

![C++](https://img.shields.io/badge/C%2B%2B-17%20%2F%2020-00599C?style=flat-square&logo=cplusplus)
![SFML](https://img.shields.io/badge/SFML-2.6.2-8CC445?style=flat-square&logo=sfml)
![Zero STL](https://img.shields.io/badge/STL%20Containers-Zero-9C27B0?style=flat-square)
![Tests](https://img.shields.io/badge/Unit%20Tests-424%2F424%20Passing-2ECC71?style=flat-square)

<br/>

<img src="docs/screenshots/startup.png" alt="Vault Heist Startup Screen" width="880" />

</div>

---

## Overview

**Vault Heist: The Living Vault** gamifies four foundational data structures across a **21-level Campaign**, an **Endless Survival** mode, and an interactive **4-Mode Sandbox**:

- **Act 1 — Binary Trees:** Traversals (Preorder, Inorder, Postorder, Level-Order), Pre+In / Post+In drag-and-drop reconstruction, bottom-up heights & $O(n)$ diameter, LCA path tracing, and tree mirroring.
- **Act 2 — Binary Search Trees:** $O(h)$ search, leaf insertion with duplicate rejection, 3-case deletion, pruned range queries, and a degenerate skewed-tree boss battle.
- **Act 3 — Self-Balancing AVL Trees:** Balance factor auditing, manual single (`LL`/`RR`) and double (`LR`/`RL`) rotations, rotation prediction gauntlets, and $O(\log n)$ order-statistic queries (`kth`, `rank`, `countInRange`).
- **Act 4 — Max Heaps & Heap Sort:** Synchronized Tree + Array views, bottom-up $O(n)$ `buildMaxHeap`, targeted `siftUp`/`siftDown` repairs, `extractMax`, and full in-place Heap Sort.

Every data structure, helper container, event logger, validator, serializer, and sorting algorithm is implemented from scratch using **zero STL containers** and **zero `<algorithm>` utilities**.

---

## Screenshots

| Main Menu | 4-Act Campaign Map |
| :---: | :---: |
| <img src="docs/screenshots/main_menu.png" alt="Main Menu" width="440" /> | <img src="docs/screenshots/campaign_map.png" alt="Campaign Map" width="440" /> |
| **Act 3 — AVL Tree (Balance Factor Badges)** | **Act 4 — Max Heap (Tree + Array Sync)** |
| <img src="docs/screenshots/gameplay_avl.png" alt="AVL Gameplay" width="440" /> | <img src="docs/screenshots/gameplay_heap.png" alt="Max Heap Gameplay" width="440" /> |

<div align="center">
  <b>4-Mode Interactive Sandbox (Binary Tree · BST · AVL · Max Heap)</b><br/><br/>
  <img src="docs/screenshots/sandbox.png" alt="Interactive Sandbox" width="760" />
</div>

---

## Project Structure

```text
VaultHeist-DS-Project/
├── src/
│   ├── main.cpp                    # SFML 2 event loop & audio bootstrap
│   ├── core/                       # Custom zero-STL data structures
│   │   ├── TreeNode.h / .cpp       # Base node, recursive & iterative traversals, diameter
│   │   ├── stack.h / .cpp          # Dynamic LIFO stack (TreeNode*)
│   │   ├── queue.h / .cpp          # Dynamic FIFO circular queue (TreeNode*)
│   │   ├── nodearray.h / .cpp      # Dynamic integer array for traversal/query results
│   │   ├── binarytree.h / .cpp     # BinaryTree, reconstruction, LCA, mirror, validator
│   │   ├── bst.h / .cpp            # BST, 3-case delete, pruned rangeQuery, kthSmallest
│   │   ├── avl.h / .cpp            # AVLTree : BST, rotations, O(log n) order statistics
│   │   ├── heap.h / .cpp           # 0-indexed MaxHeap, buildMaxHeap, in-place heapSort
│   │   └── EventLog.h / .cpp       # Discrete animation event log (8,192-event capacity)
│   ├── engine/                     # Game logic, rendering, animation & persistence
│   │   ├── LevelManager.h / .cpp   # JSON level loader, 21 campaign levels + Endless, undo ring
│   │   ├── LayoutEngine.h / .cpp   # O(n) inorder tree layout & dual tree+array heap layout
│   │   ├── AnimationController.*   # Step-by-step playback, scrubber, pause & step controls
│   │   ├── Renderer.h / .cpp       # SFML glassmorphism UI, glowing nodes, curved BF badges
│   │   ├── SaveManager.h / .cpp    # V3 save/load persistence & snapshot serialization
│   │   ├── ScoreSystem.h / .cpp    # Star ratings, alarm budget, penalties & leaderboard
│   │   ├── GameFonts.h             # Shared font loader & typography scaling
│   │   └── GameSettings.h          # Audio, animation speed & accessibility settings
│   └── screens/                    # All game screens & navigation
│       ├── Screen.h                # Base Screen interface & ScreenID constants
│       ├── ScreenManager.h / .cpp  # Screen registry & animated transitions
│       ├── StartupScreen.h / .cpp  # Animated cavern title screen & loader
│       ├── MainMenuScreen.h / .cpp # Main menu hub
│       ├── CampaignScreen.h / .cpp # Scrollable 4-Act vault campaign map
│       ├── GameplayScreen.h / .cpp # Main playable canvas, HUD, toolbar & event log
│       ├── SandboxScreen.h / .cpp  # 4-mode interactive data structure sandbox
│       ├── PauseMenu.h / .cpp      # In-game pause overlay
│       ├── ResultScreen.h / .cpp   # Victory & star rating screen
│       ├── FailureScreen.h / .cpp  # Alarm triggered screen
│       └── PlaceholderScreen.*     # Leaderboard & Settings screens
├── levels/                         # External JSON level definitions
│   ├── levels_act1.json            # Act 1: Binary Tree levels (1.1 – 1.5)
│   ├── levels_act2.json            # Act 2: BST levels (2.1 – 2.5)
│   ├── levels_act3.json            # Act 3: AVL Tree levels (3.1 – 3.5 + Endless)
│   └── levels_act4.json            # Act 4: Max Heap & Heap Sort levels (4.1 – 4.5)
├── assets/                         # Static media (Audio, Backgrounds, Fonts)
├── tests/                          # Unit test suites (424 checks) & performance benchmarks
│   ├── test_binarytree.cpp
│   ├── test_bst.cpp
│   ├── test_avl.cpp
│   ├── test_heap.cpp
│   ├── benchmark_avl.cpp
│   └── benchmark_heap.cpp
├── docs/                           # Guides, reports, solution manual & screenshots
│   ├── SOLUTION_MANUAL.pdf         # Complete walkthrough & level solutions (Acts 1–4)
│   ├── LEVEL_AUTHORING_GUIDE.md    # JSON schema & guide for creating custom levels
│   ├── TEST_REPORT.md              # Unit test coverage & experimental benchmark results
│   └── screenshots/                # Gameplay screenshots
├── VaultHeist-DS-Project.slnx      # Visual Studio solution
└── VaultHeist-DS-Project.vcxproj   # Visual Studio C++ project
```

---

## Campaign Progression

| Act | Data Structure | Levels | Core Concepts |
| :--- | :--- | :---: | :--- |
| **Act 1** | Binary Tree | `1.1 – 1.5` | Preorder / Inorder / Postorder / Level-Order, Pre+In & Post+In reconstruction, $O(n)$ diameter, LCA & path tracing, tree mirror |
| **Act 2** | Binary Search Tree | `2.1 – 2.5` | Directional search, insertion & duplicate rejection, 3-case deletion, pruned range queries, skewed BST boss |
| **Act 3** | Self-Balancing AVL Tree | `3.1 – 3.5`, `Endless` | Balance factors, manual `LL`/`RR`/`LR`/`RL` rotations, rotation prediction, $O(\log n)$ `kth`/`rank`/`countInRange`, timed survival |
| **Act 4** | Max Heap & Heap Sort | `4.1 – 4.5` | Dual Tree + Array view, $O(n)$ bottom-up `buildMaxHeap`, `siftUp`/`siftDown` repair, `extractMax`, full in-place Heap Sort |

---

## Getting Started

### Prerequisites
- **C++17 / C++20 Compiler:** Visual Studio 2022+ (`MSVC`, `x64`) or MinGW-w64 (`g++`).
- **SFML 2.6.2 (64-bit):** Matching your compiler toolchain.

### Option A: Visual Studio (`x64`)
1. Open `VaultHeist-DS-Project.slnx` in Visual Studio.
2. Select **x64** (`Debug` or `Release`).
3. Update **Project Properties -> C/C++ -> General -> Additional Include Directories** and **Linker -> General -> Additional Library Directories** to point to your local SFML 2.6.2 `include` and `lib` folders (keep `$(ProjectDir)src` in Include Directories).
4. Ensure SFML runtime DLLs are in the output directory (handled automatically by the Post-Build Event when SFML's path is set).
5. Build and run (`Ctrl + F5`).

### Option B: Command-Line `g++`
From the repository root:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Isrc \
    src/main.cpp src/core/*.cpp src/engine/*.cpp src/screens/*.cpp \
    -I"<path-to-SFML>/include" -L"<path-to-SFML>/lib" \
    -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio \
    -o VaultHeist.exe
```

### Running Unit Tests & Benchmarks
No SFML dependency is required for the core unit test suites (`424 / 424` passing, `0` warnings):

```bash
# Unit Tests
g++ -std=c++17 -Wall -Wextra -Isrc tests/test_binarytree.cpp src/core/*.cpp src/engine/SaveManager.cpp src/engine/ScoreSystem.cpp src/engine/LevelManager.cpp src/engine/LayoutEngine.cpp src/engine/AnimationController.cpp -o test_binarytree && ./test_binarytree
g++ -std=c++17 -Wall -Wextra -Isrc tests/test_bst.cpp        src/core/*.cpp src/engine/SaveManager.cpp src/engine/ScoreSystem.cpp src/engine/LevelManager.cpp src/engine/LayoutEngine.cpp src/engine/AnimationController.cpp -o test_bst        && ./test_bst
g++ -std=c++17 -Wall -Wextra -Isrc tests/test_avl.cpp        src/core/*.cpp src/engine/SaveManager.cpp src/engine/ScoreSystem.cpp src/engine/LevelManager.cpp src/engine/LayoutEngine.cpp src/engine/AnimationController.cpp -o test_avl        && ./test_avl
g++ -std=c++17 -Wall -Wextra -Isrc tests/test_heap.cpp       src/core/*.cpp src/engine/SaveManager.cpp src/engine/ScoreSystem.cpp src/engine/LevelManager.cpp src/engine/LayoutEngine.cpp src/engine/AnimationController.cpp -o test_heap       && ./test_heap

# Performance Benchmarks
g++ -std=c++17 -O2 -Wall -Wextra -Isrc tests/benchmark_avl.cpp  src/core/*.cpp -o benchmark_avl  && ./benchmark_avl
g++ -std=c++17 -O2 -Wall -Wextra -Isrc tests/benchmark_heap.cpp src/core/*.cpp -o benchmark_heap && ./benchmark_heap
```

---

## Controls & Shortcuts

| Input | Action |
| :--- | :--- |
| **Left Click** | Select node / heap cell, click panel actions, drag Level `1.2` tokens, or scrub replay timeline |
| **Mouse Wheel / Drag** | Smooth zoom (`0.30x` – `25.0x`) and pan across large trees and heaps |
| `Space` / `←` `→` | Play/Pause animation playback, or step backward / forward one event |
| `L` / `P` (or `R`) | Rotate Left / Rotate Right at selected AVL node |
| `Z` / `F` / `H` | Undo last operation / Auto-fit camera / Toggle Hint banner |
| `G` / `K` / `R` *(Sandbox)* | Generate 200-node stress structure / Query `kth(k)` / Query `rank(x)` |
| `Esc` | Open Pause Menu (audio & colorblind symbol badge toggles) |

---

## Documentation

- **[Solution Manual (PDF)](docs/SOLUTION_MANUAL.pdf)** — Complete walkthrough, exact step sequences, and negative penalty tests for all 22 levels.
- **[Level Authoring Guide](docs/LEVEL_AUTHORING_GUIDE.md)** — JSON schema and instructions for adding or customizing campaign levels in `levels/`.
- **[Test & Benchmark Report](docs/TEST_REPORT.md)** — Summary of all 424 unit test checks and empirical AVL vs. BST & Heap Sort benchmarks.
