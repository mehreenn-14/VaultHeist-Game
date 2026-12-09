# Vault Heist — Level Authoring Guide

This guide explains how to modify existing levels or author brand-new levels for **Vault Heist: The Living Vault**.

Levels are stored in four human-readable JSON files in the `levels/` directory:
- `levels/levels_act1.json` — Act 1 (Binary Tree)
- `levels/levels_act2.json` — Act 2 (Binary Search Tree)
- `levels/levels_act3.json` — Act 3 (AVL Tree & Endless Survival)
- `levels/levels_act4.json` — Act 4 (Max Heap & Heap Sort)

When the game starts, `LevelManager` parses these four files in order. If a file is missing or contains a syntax error, the engine falls back to its built-in default levels so the game still runs safely.

---

## 1. JSON Level Structure

Each `levels_act*.json` file contains a root object with a `"levels"` array. Every object inside `"levels"` defines one level:

```json
{
  "levels": [
    {
      "id": 10,
      "act": 3,
      "code": "3.1",
      "name": "3.1 - Read the Badges",
      "mode": "badges",
      "briefing": "Click every unbalanced room (|BF| > 1).",
      "hint": "Balance Factor = height(left) - height(right).",
      "optimalSteps": 0,
      "alarmLimit": 0,
      "k": 1,
      "rangeLow": 25,
      "rangeHigh": 75,
      "targetExtractions": 3,
      "keys": [ 50, 30, 70, 20, 10, 80, 90 ],
      "queries": [],
      "stages": []
    }
  ]
}
```

### Field Reference

| Field | Type | Required | Description |
| :--- | :--- | :--- | :--- |
| `id` | `int` | Yes | Unique integer ID for the level. If an ID matches an existing built-in level ID, it overrides that level; if it is a new ID, it is appended as an extra level. |
| `act` | `int` | Yes | Act number (`1`, `2`, `3`, or `4`). |
| `code` | `string` | No | Short level code (`"1.1"`, `"2.5"`, `"3.4B"`, `"4.5"`). |
| `name` | `string` | Yes | Display title shown in the top HUD bar and menus. |
| `mode` | `string` | Yes | Gameplay mechanic mode identifier (see Section 2 below). |
| `briefing` | `string` | Yes | Objective instructions displayed in the right-hand HUD panel. |
| `hint` | `string` | Yes | Hint shown when the player clicks **Hint** (using a hint caps the run at 2 stars). |
| `optimalSteps` | `int` | No | Optional manual override for $S_{\text{opt}}$. Leave as `0` (or omit) to let `LevelManager` calculate the exact optimal step count automatically by simulating the level's data structure operations. |
| `alarmLimit` | `int` | No | Optional explicit alarm capacity override. Leave as `0` (or omit) to use the standard formula $\lceil 1.5 \times S_{\text{opt}} \rceil + 2$. |
| `k` | `int` | No | Default 1-based rank target for order-statistic levels (clamped automatically to `[1, keyCount]`). |
| `rangeLow`, `rangeHigh` | `int` | No | Inclusive bounds `[lo, hi]` for range query levels (`bst_range` and `boss_os`). |
| `targetExtractions` | `int` | No | Number of `extractMax` operations required in `heap_extract`. |
| `keys` | `int[]` | No | Initial keys for single-stage levels (up to 32 keys). Ignored if `stages` is non-empty. |
| `queries` | `int[]` | No | Target keys for search waves, insertion waves, deletion waves, LCA endpoints (`[keyA, keyB]`), or $k$-th order-statistic queries. |
| `stages` | `object[]` | No | Array of multi-stage definitions (up to 6 stages per level). Each stage object has `{ "label": "...", "keys": [...], "deleteKeys": [...] }`. |

---

## 2. Available Level Modes (`"mode"`)

### Act 1 — Binary Tree (`"act": 1`)
| `"mode"` String | Gameplay Mechanic | Key JSON Fields Used |
| :--- | :--- | :--- |
| `"traversal"` | Player clicks rooms in traversal order across stages (Stage 0 = Preorder, Stage 1 = Inorder, Stage 2 = Postorder, Stage 3 = Level-Order). | `stages` (each stage provides `label` and `keys`) |
| `"reconstruct"` | Reconstruct a binary tree from displayed traversal sequences by dragging token pills onto `[+L]` / `[+R]` child slots or using the Reconstruct controls. | `keys` or `stages` |
| `"height_diameter"` | Visit rooms bottom-up to compute node heights, then report the tree's longest path diameter. | `keys` or `stages` |
| `"lca_path"` | Trace the shortest path between two rooms (`queries[0]` and `queries[1]`) through their Lowest Common Ancestor. Both forward and reverse paths are accepted. | `keys`, `queries` (2 keys: `[keyA, keyB]`) |
| `"mirror"` | Swap left and right children across internal nodes to mirror the tree. | `keys` or `stages` |

### Act 2 — Binary Search Tree (`"act": 2`)
| `"mode"` String | Gameplay Mechanic | Key JSON Fields Used |
| :--- | :--- | :--- |
| `"bst_search"` | Follow the $O(h)$ directional BST search path for each target key in `queries`. | `keys`, `queries` |
| `"bst_insert"` | Step down to the insertion slot for each incoming key in `queries`, or click **Reject Duplicate** if the key already exists in the BST. | `keys`, `queries` |
| `"bst_delete"` | Identify the deletion case (`Leaf`, `1-Child`, or `2-Children`) and remove each target key in `queries`. | `keys`, `queries` |
| `"bst_range"` | Prune subtrees outside `[rangeLow, rangeHigh]` and collect all rooms inside the range. | `keys`, `rangeLow`, `rangeHigh` |
| `"bst_boss"` | Search a degenerate sorted-insertion BST under a tight alarm budget to experience $O(n)$ skew vs $O(\log n)$ balance. | `keys`, `queries` |

### Act 3 — AVL Tree (`"act": 3`)
| `"mode"` String | Gameplay Mechanic | Key JSON Fields Used |
| :--- | :--- | :--- |
| `"badges"` | Tree is built without auto-rebalancing; player clicks every room whose balance factor satisfies $\|\text{BF}\| > 1$. | `keys` |
| `"single_rot"` | Multi-stage manual `LL` (Rotate Right) or `RR` (Rotate Left) repair at the lowest unbalanced pivot. | `stages` |
| `"double_rot"` | Multi-stage `LR` / `RL` repair: first identify `LR` vs `RL`, then rotate the child pivot, then rotate the root pivot. | `stages` |
| `"predict"` | Predict the rotation (`NONE`, `LL`, `RR`, `LR`, `RL`) before each incoming insertion (`keys`) or deletion (`deleteKeys`). | `stages` (`keys` and optional `deleteKeys`) |
| `"boss_os"` | Walk directly to the $k$-th most valuable room (`(size - k + 1)`-th smallest) in $O(\log n)$ steps using subtree `size` badges. | `keys`, `queries` ($k$ values), `rangeLow`, `rangeHigh` |
| `"endless"` | Endless survival mode with procedural insertions/deletions and an accelerating decision timer. | `keys` (starter tree) |

### Act 4 — Max Heap & Heap Sort (`"act": 4`)
| `"mode"` String | Gameplay Mechanic | Key JSON Fields Used |
| :--- | :--- | :--- |
| `"heap_build"` | Load an unsorted array (`keys`) and restore the Max Heap property via parent-child swaps or bottom-up `Build Max Heap`. | `keys` |
| `"heap_repair"` | Multi-stage lock repair using `Sift Down`, `Sift Up`, or manual parent-child swaps. | `stages` |
| `"heap_extract"` | Build a valid Max Heap and execute `targetExtractions` `extractMax` operations into the sorted suffix. | `keys`, `targetExtractions` |
| `"heap_race"` | Multi-stage heap restoration challenge under a strict optimal-swap alarm budget. | `stages` |
| `"heap_boss"` | Execute full in-place Heap Sort (`buildMaxHeap` followed by repeated `extractMax` until `heapSize == 0`). | `keys` |

---

## 3. Step-by-Step: Adding or Customizing a Level

### Case A: Adding New Stages or Waves to an Existing Level
You can immediately expand any level without recompiling the C++ code:
1. Open the corresponding `levels/levels_act*.json` file in any text editor.
2. Add new keys to `"keys"`, add new wave targets to `"queries"`, or append a new stage object to `"stages"` (up to 6 stages per level, 32 keys per stage).
3. Set `"optimalSteps": 0` so `LevelManager` automatically recomputes the optimal step count and alarm budget for your modified level.
4. Save the JSON file and launch the game.

**Example — Adding a Custom Stage to Level `3.2` (`levels_act3.json`):**
```json
{
  "label": "Stage 5: Custom Deep RR Imbalance",
  "keys": [ 40, 20, 60, 50, 70, 80, 90 ]
}
```

### Case B: Adding a Brand-New Level Node to the Campaign Map
If you want to add a completely new level ID (beyond the 22 default nodes) and have it appear as a clickable node on the Campaign Map:
1. Add your new level object with a unique `"id"` (for example, `"id": 25`) to the appropriate `levels_act*.json` file:
   ```json
   {
     "id": 25,
     "act": 4,
     "code": "4.6",
     "name": "4.6 - Bonus Vault Challenge",
     "mode": "heap_race",
     "briefing": "Restore all three high-security heap stages without tripping the alarm.",
     "hint": "Always swap a violating parent with its LARGER child.",
     "optimalSteps": 0,
     "stages": [
       { "label": "Stage 1", "keys": [ 15, 60, 45, 70, 50, 30, 20 ] },
       { "label": "Stage 2", "keys": [ 25, 80, 90, 40, 75, 85, 95 ] }
     ]
   }
   ```
2. Register the new level ID and label in the `CAMPAIGN[]` table in `src/engine/LevelManager.h` so the Campaign Map UI renders a node for it and links it into the progression order.
3. Rebuild the project.

---

## 4. Authoring Tips & Validation Rules

- **Unique Keys for BST / AVL Levels:** In Act 2 and Act 3 (`BST` and `AVLTree`), duplicate keys in `"keys"` are ignored during initial tree construction. Use distinct integers for initial `"keys"`, and place intentional duplicate keys in `"queries"` when authoring Act 2 duplicate-rejection waves (`"bst_insert"`).
- **Duplicate Keys Allowed in Max Heap Levels:** Act 4 (`MaxHeap`) supports duplicate keys freely.
- **Keep Keys Readable:** 1- to 3-digit positive integers (`1..999`) fit comfortably inside the circular room badges and array cells at all zoom levels.
- **Automatic Optimal Step Calculation:** Leave `"optimalSteps": 0` whenever possible so the engine simulates the exact data structure operations and sets an accurate 3-star threshold and alarm capacity.
