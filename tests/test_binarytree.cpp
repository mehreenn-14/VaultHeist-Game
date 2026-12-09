#include <iostream>
#include <cstdlib>
#include <string>
#include "core/binarytree.h"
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

static bool nodeArraysEqual(BinaryTree& tree, Nodearray& a, Nodearray& b)
{
	if (a.getsize() != b.getsize()) return false;
	for (int i = 0; i < a.getsize(); i++)
	{
		TreeNode* na = tree.findNodeById(a.getid(i));
		TreeNode* nb = tree.findNodeById(b.getid(i));
		if (na == nullptr || nb == nullptr) return false;
		if (na->key != nb->key || na->id != nb->id) return false;
	}
	return true;
}

static bool keysMatchExpected(BinaryTree& tree, Nodearray& arr, const int* expected, int n)
{
	if (arr.getsize() != n) return false;
	for (int i = 0; i < n; i++)
	{
		TreeNode* node = tree.findNodeById(arr.getid(i));
		if (node == nullptr || node->key != expected[i]) return false;
	}
	return true;
}

static void testTraversalsRecursiveAndIterative()
{
	std::cout << "--- Testing BinaryTree Traversals (Preorder, Inorder, Postorder, Level-Order) ---" << std::endl;

	// 1. Empty tree
	BinaryTree emptyTree;
	Nodearray preR, preI, inR, inI, postR, postI, lvl;
	emptyTree.getPreorder(preR, true);
	emptyTree.getPreorder(preI, false);
	emptyTree.getInorder(inR, true);
	emptyTree.getInorder(inI, false);
	emptyTree.getPostorder(postR, true);
	emptyTree.getPostorder(postI, false);
	emptyTree.getLevelorder(lvl, true);
	check(preR.getsize() == 0 && preI.getsize() == 0 && inR.getsize() == 0 &&
		inI.getsize() == 0 && postR.getsize() == 0 && postI.getsize() == 0 && lvl.getsize() == 0,
		"All 4 traversals return 0 elements on empty tree");

	// 2. Single-node tree
	BinaryTree singleTree;
	singleTree.setRoot(new TreeNode(singleTree.getNextId(), 42));
	singleTree.getPreorder(preR, true);
	singleTree.getPreorder(preI, false);
	singleTree.getInorder(inR, true);
	singleTree.getInorder(inI, false);
	singleTree.getPostorder(postR, true);
	singleTree.getPostorder(postI, false);
	singleTree.getLevelorder(lvl, true);
	int singleExp[1] = { 42 };
	check(keysMatchExpected(singleTree, preR, singleExp, 1) && nodeArraysEqual(singleTree, preR, preI) &&
		nodeArraysEqual(singleTree, inR, inI) && nodeArraysEqual(singleTree, postR, postI) &&
		keysMatchExpected(singleTree, lvl, singleExp, 1),
		"Single-node recursive == iterative across all 4 traversals");

	// 3. Complete 7-node tree: root 50, children (30, 70), leaves (20, 40, 60, 80)
	BinaryTree compTree;
	int keys[7] = { 50, 30, 70, 20, 40, 60, 80 };
	TreeNode* nodes[7];
	for (int i = 0; i < 7; i++) nodes[i] = new TreeNode(compTree.getNextId(), keys[i]);
	for (int i = 0; i < 7; i++)
	{
		int l = 2 * i + 1, r = 2 * i + 2;
		if (l < 7) { nodes[i]->left = nodes[l]; nodes[l]->parent = nodes[i]; }
		if (r < 7) { nodes[i]->right = nodes[r]; nodes[r]->parent = nodes[i]; }
	}
	compTree.setRoot(nodes[0]);

	compTree.getPreorder(preR, true);
	compTree.getPreorder(preI, false);
	compTree.getInorder(inR, true);
	compTree.getInorder(inI, false);
	compTree.getPostorder(postR, true);
	compTree.getPostorder(postI, false);
	compTree.getLevelorder(lvl, true);

	int expPre[7]  = { 50, 30, 20, 40, 70, 60, 80 };
	int expIn[7]   = { 20, 30, 40, 50, 60, 70, 80 };
	int expPost[7] = { 20, 40, 30, 60, 80, 70, 50 };
	int expLvl[7]  = { 50, 30, 70, 20, 40, 60, 80 };

	check(keysMatchExpected(compTree, preR, expPre, 7) && nodeArraysEqual(compTree, preR, preI),
		"7-node Preorder recursive == iterative and matches expected order");
	check(keysMatchExpected(compTree, inR, expIn, 7) && nodeArraysEqual(compTree, inR, inI),
		"7-node Inorder recursive == iterative and matches expected order");
	check(keysMatchExpected(compTree, postR, expPost, 7) && nodeArraysEqual(compTree, postR, postI),
		"7-node Postorder recursive == iterative and matches expected order");
	check(keysMatchExpected(compTree, lvl, expLvl, 7),
		"7-node Level-order matches expected breadth-first order");

	// 4. Skewed 5-node tree (right-skewed)
	BinaryTree skewTree;
	TreeNode* sRoot = new TreeNode(skewTree.getNextId(), 10);
	TreeNode* cur = sRoot;
	for (int k = 20; k <= 50; k += 10)
	{
		TreeNode* nxt = new TreeNode(skewTree.getNextId(), k);
		cur->right = nxt;
		nxt->parent = cur;
		cur = nxt;
	}
	skewTree.setRoot(sRoot);
	skewTree.getPreorder(preR, true);
	skewTree.getPreorder(preI, false);
	skewTree.getInorder(inR, true);
	skewTree.getInorder(inI, false);
	skewTree.getPostorder(postR, true);
	skewTree.getPostorder(postI, false);
	check(nodeArraysEqual(skewTree, preR, preI) && nodeArraysEqual(skewTree, inR, inI) &&
		nodeArraysEqual(skewTree, postR, postI),
		"Skewed 5-node tree recursive == iterative across Pre/In/Post");
}

static void testBuildFromTraversals()
{
	std::cout << "--- Testing BinaryTree Construction from Pre+In and Post+In ---" << std::endl;

	Nodearray pre, in, post;
	int preKeys[7]  = { 50, 30, 20, 40, 70, 60, 80 };
	int inKeys[7]   = { 20, 30, 40, 50, 60, 70, 80 };
	int postKeys[7] = { 20, 40, 30, 60, 80, 70, 50 };
	for (int i = 0; i < 7; i++)
	{
		pre.checksize(preKeys[i]);
		in.checksize(inKeys[i]);
		post.checksize(postKeys[i]);
	}

	BinaryTree t1;
	check(t1.buildFromPreIn(pre, in), "buildFromPreIn succeeds on valid traversals");
	check(t1.isValid() && t1.countNodes() == 7 && t1.getRoot() != nullptr && t1.getRoot()->key == 50,
		"buildFromPreIn constructs valid 7-node tree with root 50");

	Nodearray checkPost;
	t1.getPostorder(checkPost, true);
	check(keysMatchExpected(t1, checkPost, postKeys, 7),
		"Tree built from Pre+In produces exact expected Postorder");

	// Build from Post+In
	BinaryTree t2;
	check(t2.buildFromPostIn(post, in), "buildFromPostIn succeeds on valid traversals");
	check(t2.isValid() && t2.countNodes() == 7 && t2.getRoot() != nullptr && t2.getRoot()->key == 50,
		"buildFromPostIn constructs valid 7-node tree with root 50");

	Nodearray checkPre;
	t2.getPreorder(checkPre, true);
	check(keysMatchExpected(t2, checkPre, preKeys, 7),
		"Tree built from Post+In produces exact expected Preorder");

	// Reject mismatched / corrupt traversals without clobbering existing tree
	Nodearray badIn;
	for (int i = 0; i < 7; i++) badIn.checksize(inKeys[i] + 1);
	check(!t1.buildFromPreIn(pre, badIn), "buildFromPreIn rejects mismatched Inorder keys");
	check(t1.isValid() && t1.countNodes() == 7 && t1.getRoot()->key == 50,
		"Failed buildFromPreIn preserves existing live tree");
	check(!t2.buildFromPostIn(post, badIn), "buildFromPostIn rejects mismatched Inorder keys");
	check(t2.isValid() && t2.countNodes() == 7 && t2.getRoot()->key == 50,
		"Failed buildFromPostIn preserves existing live tree");
}

static void testMirrorAndSymmetry()
{
	std::cout << "--- Testing BinaryTree Mirror & Symmetry ---" << std::endl;

	// Symmetric tree (keys mirrored: root 10, left 20, right 20, children 30, 40, 40, 30)
	BinaryTree symTree;
	TreeNode* r = new TreeNode(symTree.getNextId(), 10);
	r->left = new TreeNode(symTree.getNextId(), 20); r->left->parent = r;
	r->right = new TreeNode(symTree.getNextId(), 20); r->right->parent = r;
	r->left->left = new TreeNode(symTree.getNextId(), 30); r->left->left->parent = r->left;
	r->left->right = new TreeNode(symTree.getNextId(), 40); r->left->right->parent = r->left;
	r->right->left = new TreeNode(symTree.getNextId(), 40); r->right->left->parent = r->right;
	r->right->right = new TreeNode(symTree.getNextId(), 30); r->right->right->parent = r->right;
	symTree.setRoot(r);

	check(symTree.isSymmetric() && symTree.isValid(), "Symmetric 7-node tree recognized as symmetric");

	// Asymmetric tree
	BinaryTree asymTree;
	int preK[7] = { 50, 30, 20, 40, 70, 60, 80 };
	int inK[7]  = { 20, 30, 40, 50, 60, 70, 80 };
	Nodearray pre, in;
	for (int i = 0; i < 7; i++) { pre.checksize(preK[i]); in.checksize(inK[i]); }
	asymTree.buildFromPreIn(pre, in);
	check(!asymTree.isSymmetric(), "Distinct-key tree is not key-symmetric");

	asymTree.mirrorTree();
	// Verify mirrorTree only emits EVENT_SWAP_VALUE on internal nodes (3 internal nodes in 7-node complete tree)
	int swapEvents = 0;
	for (int i = 0; i < asymTree.getEventLog().getCount(); i++)
	{
		if (asymTree.getEventLog().getEvent(i)->type == EVENT_SWAP_VALUE)
			swapEvents++;
	}
	check(swapEvents == 3, "mirrorTree logs EVENT_SWAP_VALUE only for the 3 internal nodes (no leaf event spam)");

	int mirroredIn[7] = { 80, 70, 60, 50, 40, 30, 20 };
	Nodearray curIn;
	asymTree.getInorder(curIn, true);
	check(keysMatchExpected(asymTree, curIn, mirroredIn, 7) && asymTree.isValid(),
		"mirrorTree reverses inorder sequence and preserves parent pointers");

	// Double-mirror restores exact original tree
	asymTree.mirrorTree();
	asymTree.getInorder(curIn, true);
	check(keysMatchExpected(asymTree, curIn, inK, 7) && asymTree.isValid(),
		"Double mirrorTree restores exact original tree");
}

static void testLCAHeightDiameterAndValidator()
{
	std::cout << "--- Testing BinaryTree LCA, Height, O(n) Diameter, Validator & Serialization ---" << std::endl;

	BinaryTree tree;
	int preK[7] = { 50, 30, 20, 40, 70, 60, 80 };
	int inK[7]  = { 20, 30, 40, 50, 60, 70, 80 };
	Nodearray pre, in;
	for (int i = 0; i < 7; i++) { pre.checksize(preK[i]); in.checksize(inK[i]); }
	tree.buildFromPreIn(pre, in);

	TreeNode* lca1 = tree.findLCAByKey(20, 80);
	check(lca1 != nullptr && lca1->key == 50, "findLCAByKey(20, 80) == 50 (root)");
	TreeNode* lca2 = tree.findLCAByKey(20, 40);
	check(lca2 != nullptr && lca2->key == 30, "findLCAByKey(20, 40) == 30 (left child)");
	TreeNode* lca3 = tree.findLCAByKey(30, 40);
	check(lca3 != nullptr && lca3->key == 30, "findLCAByKey(30, 40) == 30 (ancestor of other)");
	check(tree.findLCAByKey(20, 999) == nullptr, "findLCAByKey returns nullptr when a key is missing");

	TreeNode* n20 = tree.getRoot()->left->left;
	TreeNode* n40 = tree.getRoot()->left->right;
	TreeNode* lcaId = tree.findLCAById(n20->id, n40->id);
	check(lcaId != nullptr && lcaId->id == tree.getRoot()->left->id, "findLCAById resolves exact node IDs");

	check(tree.getHeight() == 3, "7-node complete tree has height 3");
	check(tree.getDiameter() == 5, "7-node complete tree has diameter 5 nodes");

	// Diameter NOT passing through root (left subtree has a deep 7-node path, right subtree is empty)
	BinaryTree subDiamTree;
	TreeNode* sr = new TreeNode(subDiamTree.getNextId(), 1);
	TreeNode* hub = new TreeNode(subDiamTree.getNextId(), 2);
	sr->left = hub; hub->parent = sr;
	// Left arm of hub: depth 3
	TreeNode* la1 = new TreeNode(subDiamTree.getNextId(), 3); hub->left = la1; la1->parent = hub;
	TreeNode* la2 = new TreeNode(subDiamTree.getNextId(), 4); la1->left = la2; la2->parent = la1;
	TreeNode* la3 = new TreeNode(subDiamTree.getNextId(), 5); la2->left = la3; la2->parent = la2;
	// Right arm of hub: depth 3
	TreeNode* ra1 = new TreeNode(subDiamTree.getNextId(), 6); hub->right = ra1; ra1->parent = hub;
	TreeNode* ra2 = new TreeNode(subDiamTree.getNextId(), 7); ra1->right = ra2; ra2->parent = ra1;
	TreeNode* ra3 = new TreeNode(subDiamTree.getNextId(), 8); ra2->right = ra3; ra3->parent = ra2;
	subDiamTree.setRoot(sr);
	check(subDiamTree.getDiameter() == 7, "O(n) diameter finds longest path (7 nodes) inside left subtree");

	// Validator parent-pointer corruption check
	TreeNode* savedParent = n20->parent;
	n20->parent = nullptr;
	check(!tree.isValid(), "BinaryTree::isValid rejects broken child->parent link");
	n20->parent = savedParent;
	check(tree.isValid(), "BinaryTree::isValid passes after restoring parent link");

	// Serialization & restore round-trip
	char buf[1024];
	int len = 0;
	check(tree.serializeToBuffer(buf, 1024, len), "BinaryTree::serializeToBuffer succeeds");
	BinaryTree restored;
	check(restored.restoreFromBuffer(buf), "BinaryTree::restoreFromBuffer succeeds");
	check(restored.isValid() && restored.countNodes() == 7 && restored.getRoot()->key == 50,
		"Restored BinaryTree matches original structure");
	check(!restored.restoreFromBuffer("50 30 # # 70 # # trailing_garbage"),
		"BinaryTree::restoreFromBuffer rejects trailing garbage");
	check(restored.isValid() && restored.countNodes() == 7,
		"Failed restoreFromBuffer preserves existing BinaryTree");
}

static void testAct1LevelsInLevelManager()
{
	std::cout << "--- Testing Act 1 Levels (1.1 to 1.5) in LevelManager ---" << std::endl;
	LevelManager lm;
	for (int id = 1; id <= 5; id++)
	{
		check(lm.getLevelDefById(id) != nullptr, "Act 1 level definition loaded");
	}

	// Level 1.1 (id 1) has 4 stages (Preorder, Inorder, Postorder, Level-Order)
	const LevelDefinition* def11 = lm.getLevelDefById(1);
	check(def11 != nullptr && def11->stageCount == 4, "Level 1.1 has all 4 traversal stages (Pre, In, Post, Level)");
	check(lm.startLevelById(1), "Start Level 1.1");

	// Level 1.2 (id 2) drag-and-drop reconstruction
	check(lm.startLevelById(2), "Start Level 1.2");
	check(lm.getAct1TokenCount() > 0, "Level 1.2 initializes traversal tokens");

	// Level 1.3 (id 3) height & diameter
	check(lm.startLevelById(3), "Start Level 1.3 (Upward Alarm)");

	// Level 1.4 (id 4) LCA path
	check(lm.startLevelById(4), "Start Level 1.4 (Escape Route Junction)");
	check(lm.getBinaryTree()->getRoot() != nullptr, "Level 1.4 builds binary tree for LCA path");

	// Level 1.5 (id 5) Mirror the Vault
	check(lm.startLevelById(5), "Start Level 1.5 (Mirror the Vault)");
	check(lm.handleAct1AutoMirror(), "Level 1.5 handleAct1AutoMirror succeeds");
}

int main()
{
	std::cout << "====================================================" << std::endl;
	std::cout << "  VAULT HEIST - ACT 1 BINARY TREE UNIT TEST SUITE" << std::endl;
	std::cout << "====================================================" << std::endl;

	testTraversalsRecursiveAndIterative();
	testBuildFromTraversals();
	testMirrorAndSymmetry();
	testLCAHeightDiameterAndValidator();
	testAct1LevelsInLevelManager();

	std::cout << "====================================================" << std::endl;
	std::cout << "  Passed: " << gPassed << " | Failed: " << gFailed << std::endl;
	std::cout << "====================================================" << std::endl;
	return (gFailed == 0) ? 0 : 1;
}
