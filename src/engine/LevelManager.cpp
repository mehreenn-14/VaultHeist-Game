#include "engine/LevelManager.h"
using namespace std;

static void jsonSkipWhitespace(const string& content, int& pos)
{
	int len = static_cast<int>(content.length());
	while (pos < len)
	{
		char c = content[pos];
		if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == ',' || c == ':')
		{
			pos++;
		}
		else
		{
			break;
		}
	}
}

static bool jsonReadQuotedString(const string& content, int& pos, string& outStr)
{
	jsonSkipWhitespace(content, pos);
	int len = static_cast<int>(content.length());
	if (pos >= len || content[pos] != '"')
	{
		return false;
	}
	pos++;
	outStr = "";
	while (pos < len && content[pos] != '"')
	{
		if (content[pos] == '\\' && pos + 1 < len)
		{
			pos++;
			char esc = content[pos];
			if (esc == 'n') outStr += '\n';
			else if (esc == 't') outStr += '\t';
			else if (esc == 'r') outStr += '\r';
			else outStr += esc;
		}
		else
		{
			outStr += content[pos];
		}
		pos++;
	}
	if (pos < len && content[pos] == '"')
	{
		pos++;
		return true;
	}
	return false;
}

static bool jsonReadInteger(const string& content, int& pos, int& outVal)
{
	jsonSkipWhitespace(content, pos);
	int len = static_cast<int>(content.length());
	if (pos >= len)
	{
		return false;
	}
	bool neg = false;
	if (content[pos] == '-')
	{
		neg = true;
		pos++;
	}
	if (pos >= len || content[pos] < '0' || content[pos] > '9')
	{
		return false;
	}
	int maximum = static_cast<int>((~0u) >> 1);
	int minimum = -maximum - 1;
	long long limit = neg ? (static_cast<long long>(maximum) + 1) : static_cast<long long>(maximum);
	long long val = 0;
	while (pos < len && content[pos] >= '0' && content[pos] <= '9')
	{
		int digit = content[pos] - '0';
		if (val > (limit - digit) / 10)
		{
			return false;
		}
		val = val * 10 + digit;
		pos++;
	}
	if (neg && val == static_cast<long long>(maximum) + 1)
		outVal = minimum;
	else if (neg)
		outVal = -static_cast<int>(val);
	else
		outVal = static_cast<int>(val);
	return true;
}

static void jsonSkipValue(const string& content, int& pos)
{
	jsonSkipWhitespace(content, pos);
	int len = static_cast<int>(content.length());
	if (pos >= len) return;
	if (content[pos] == '"')
	{
		string ignored;
		jsonReadQuotedString(content, pos, ignored);
		return;
	}
	if (content[pos] == '{' || content[pos] == '[')
	{
		char openCh = content[pos];
		char closeCh = (openCh == '{') ? '}' : ']';
		int depth = 1;
		pos++;
		while (pos < len && depth > 0)
		{
			if (content[pos] == '"')
			{
				string ignored;
				jsonReadQuotedString(content, pos, ignored);
				continue;
			}
			if (content[pos] == openCh) depth++;
			else if (content[pos] == closeCh) depth--;
			pos++;
		}
		return;
	}
	while (pos < len)
	{
		char c = content[pos];
		if (c == ',' || c == '}' || c == ']' || c == ' ' || c == '\t' || c == '\r' || c == '\n')
			break;
		pos++;
	}
}

LevelDefinition::LevelDefinition()
{
	levelId = 0;
	code = "";
	mode = LEVEL_MODE_BADGES;
	seed = 1001;
	name = "";
	objective = "";
	hint = "";
	stageCount = 0;
	for (int s = 0; s < MAX_STAGE_COUNT; s++)
	{
		stageKeyCounts[s] = 0;
		for (int k = 0; k < MAX_STAGE_KEYS; k++)
		{
			stageKeys[s][k] = 0;
		}
	}
	queryCount = 0;
	for (int q = 0; q < MAX_BOSS_QUERIES; q++)
	{
		queryK[q] = 1;
	}
}

LevelManager::LevelManager()
{
	levelCount = 0;
	currentLevelIndex = 0;
	activeTree = new AVLTree();
	scratchTree = new AVLTree();
	activeHeap = new MaxHeap();
	scratchHeap = new MaxHeap();
	activeBinaryTree = new BinaryTree();
	expectedBinaryTree = new BinaryTree();
	activeBST = new BST();
	undoCount = 0;
	for (int i = 0; i < MAX_UNDO_HISTORY; i++)
	{
		undoBuffers[i][0] = '\0';
		undoSubIndex[i] = 0;
		undoStageIndex[i] = 0;
		undoDoubleStep[i] = 0;
		undoIdentifiedCase[i] = NONE;
		undoHeapExtractedCount[i] = 0;
	}

	for (int i = 0; i < MAX_BADGE_TARGETS; i++)
	{
		act1ExpectedIds[i] = 0;
		act1ReverseIds[i] = 0;
		act1Tagged[i] = false;
		act2PathNodeIds[i] = 0;
		act2SkippedIds[i] = 0;
	}
	act1UsingReversePath = false;
	act1OriginalKeyCount = 0;
	act1TokenCount = 0;
	for (int i = 0; i < MAX_STAGE_KEYS; i++)
	{
		act1OriginalKeys[i] = 0;
		act1TokenKeys[i] = 0;
		act1TokenPlaced[i] = false;
	}
	act1TotalSteps = 0;
	act1Step = 0;
	act1TraversalType = 0;
	act1TargetA = 0;
	act1TargetB = 0;
	act1ExpectedLCAId = 0;
	act1LCAFound = false;
	act1HeightsDone = false;
	act1ExpectedDiameter = 0;
	act1SeqLine1 = "";
	act1SeqLine2 = "";

	act2QueryIndex = 0;
	act2TargetKey = 0;
	act2PathLength = 0;
	act2PathStep = 0;
	act2RangeLo = 0;
	act2RangeHi = 0;
	act2SkippedCount = 0;
	act2RangeRevealed = false;

	heapSelectedIndex = -1;
	heapExtractedCount = 0;
	heapTargetExtractions = 0;
	heapSortCompletedBadge = false;

	currentStage = 0;
	currentSubIndex = 0;
	levelWon = false;
	levelFailed = false;
	duplicateRejected = false;
	lastRejectedKey = 0;
	statusMessage = "";
	stageWaitingAdvance = false;
	stageAdvanceTimer = 0.0f;

	unbalancedTotal = 0;
	unbalancedFoundCount = 0;
	for (int i = 0; i < MAX_BADGE_TARGETS; i++)
	{
		unbalancedNodeIds[i] = 0;
		unbalancedFound[i] = false;
		bossPathNodeIds[i] = 0;
	}

	doubleRotStep = 0;
	expectedDoubleCase = NONE;
	firstRotPivotId = 0;
	firstRotLeft = false;
	secondRotPivotId = 0;
	secondRotLeft = false;

	expectedPredictionRot = NONE;

	bossPathLength = 0;
	bossPathStep = 0;
	currentKMostValuable = 1;
	currentTargetSmallestIndex = 1;
	currentTargetKey = 0;
	bossSizeCheckPassed = true;
	lastRankQueryResult = 0;
	lastRangeQueryResult = 0;

	endlessElapsedSeconds = 0.0f;
	endlessOpTimer = 0.0f;
	endlessOpInterval = 4.5f;
	endlessOpsCompleted = 0;
	endlessNextKey = 25;
	endlessNextIsDelete = false;
	endlessWaitingPrediction = true;
	endlessRunSaved = false;

	onTreeWillMutate = nullptr;
	onTreeMutated = nullptr;
	callbackUserData = nullptr;

	if (!loadLevelFile("levels/levels_act1.json", false))
	{
		loadDefaultAct1Levels();
	}
	if (!loadLevelFile("levels/levels_act2.json", true))
	{
		loadDefaultAct2Levels();
	}
	if (!loadLevelFile("levels/levels_act3.json", true))
	{
		loadDefaultLevels();
	}
	if (!loadLevelFile("levels/levels_act4.json", true))
	{
		loadDefaultAct4Levels();
	}
	scoreSystem.loadLeaderboard("leaderboard.txt");
}

void LevelManager::setTreeMutatedCallbacks(TreeMutationCallback willMutateCb, TreeMutationCallback didMutateCb, void* userData)
{
	onTreeWillMutate = willMutateCb;
	onTreeMutated = didMutateCb;
	callbackUserData = userData;
}

void LevelManager::notifyTreeWillMutate()
{
	if (onTreeWillMutate != nullptr)
	{
		onTreeWillMutate(callbackUserData);
	}
}

void LevelManager::notifyTreeMutated()
{
	if (onTreeMutated != nullptr)
	{
		onTreeMutated(callbackUserData);
	}
}

LevelManager::~LevelManager()
{
	delete activeTree;
	delete scratchTree;
	delete activeHeap;
	delete scratchHeap;
	delete activeBinaryTree;
	delete expectedBinaryTree;
	delete activeBST;
}

bool LevelManager::loadLevelFile(const char* fileName, bool append)
{
	if (fileName == nullptr || fileName[0] == '\0')
	{
		return false;
	}

	string rawName(fileName);
	string candidates[6] = {
		rawName,
		string("../") + rawName,
		string("../../") + rawName,
		string("levels/") + rawName,
		string("../levels/") + rawName,
		string("../../levels/") + rawName
	};

	fstream file;
	for (int c = 0; c < 6; c++)
	{
		file.open(candidates[c].c_str(), ios::in);
		if (file.is_open())
		{
			break;
		}
		file.clear();
	}
	if (!file.is_open())
	{
		return false;
	}

	string content = "";
	string line = "";
	while (getline(file, line))
	{
		content += line;
		content += '\n';
	}
	file.close();

	if (!append)
	{
		levelCount = 0;
	}
	int initialCount = levelCount;
	int pos = 0;
	int len = static_cast<int>(content.length());

	while (pos < len)
	{
		jsonSkipWhitespace(content, pos);
		if (pos >= len)
		{
			break;
		}

		// Find next level object '{' inside the "levels" array
		if (content[pos] == '{')
		{
			pos++;
			LevelDefinition current;
			bool hasId = false;

			while (pos < len)
			{
				jsonSkipWhitespace(content, pos);
				if (pos >= len) break;
				if (content[pos] == '}')
				{
					pos++;
					break;
				}
				if (content[pos] == '{' || content[pos] == '[' || content[pos] == ']')
				{
					pos++;
					continue;
				}

				string key = "";
				if (!jsonReadQuotedString(content, pos, key))
				{
					pos++;
					continue;
				}

				if (key == "levels")
				{
					// Outer wrapper object {"levels": [ ... ]}; continue into array
					continue;
				}
				else if (key == "id")
				{
					if (jsonReadInteger(content, pos, current.levelId))
					{
						hasId = true;
					}
				}
				else if (key == "code")
				{
					jsonReadQuotedString(content, pos, current.code);
				}
				else if (key == "mode")
				{
					jsonReadInteger(content, pos, current.mode);
				}
				else if (key == "seed")
				{
					jsonReadInteger(content, pos, current.seed);
				}
				else if (key == "name")
				{
					jsonReadQuotedString(content, pos, current.name);
				}
				else if (key == "objective")
				{
					jsonReadQuotedString(content, pos, current.objective);
				}
				else if (key == "hint")
				{
					jsonReadQuotedString(content, pos, current.hint);
				}
				else if (key == "stages")
				{
					jsonSkipWhitespace(content, pos);
					if (pos < len && content[pos] == '[')
					{
						pos++;
						while (pos < len)
						{
							jsonSkipWhitespace(content, pos);
							if (pos < len && content[pos] == ']')
							{
								pos++;
								break;
							}
							if (pos < len && content[pos] == '[')
							{
								pos++;
								int s = current.stageCount;
								int kCount = 0;
								while (pos < len)
								{
									jsonSkipWhitespace(content, pos);
									if (pos < len && content[pos] == ']')
									{
										pos++;
										break;
									}
									int val = 0;
									if (jsonReadInteger(content, pos, val))
									{
										if (s < MAX_STAGE_COUNT && kCount < MAX_STAGE_KEYS)
										{
											current.stageKeys[s][kCount] = val;
											kCount++;
										}
									}
									else
									{
										pos++;
									}
								}
								if (s < MAX_STAGE_COUNT)
								{
									current.stageKeyCounts[s] = kCount;
									current.stageCount++;
								}
							}
							else
							{
								pos++;
							}
						}
					}
				}
				else if (key == "queries")
				{
					jsonSkipWhitespace(content, pos);
					if (pos < len && content[pos] == '[')
					{
						pos++;
						int qCount = 0;
						while (pos < len)
						{
							jsonSkipWhitespace(content, pos);
							if (pos < len && content[pos] == ']')
							{
								pos++;
								break;
							}
							int qVal = 0;
							if (jsonReadInteger(content, pos, qVal))
							{
								if (qCount < MAX_BOSS_QUERIES)
								{
									current.queryK[qCount] = qVal;
									qCount++;
								}
							}
							else
							{
								pos++;
							}
						}
						current.queryCount = qCount;
					}
				}
				else
				{
					jsonSkipValue(content, pos);
				}
			}

			bool dupId = false;
			for (int k = 0; k < levelCount; k++)
			{
				if (levels[k].levelId == current.levelId) { dupId = true; break; }
			}
			if (hasId && !dupId && current.stageCount > 0 &&
				current.mode >= LEVEL_MODE_BADGES && current.mode <= LEVEL_MODE_BST_BOSS &&
				levelCount < MAX_LEVEL_DEFS)
			{
				levels[levelCount] = current;
				levelCount++;
			}
		}
		else
		{
			pos++;
		}
	}

	return levelCount > initialCount;
}

void LevelManager::loadDefaultAct1Levels()
{
	if (levelCount + 5 > MAX_LEVEL_DEFS) return;

	LevelDefinition l11;
	l11.levelId = 1; l11.code = "1.1"; l11.mode = LEVEL_MODE_TRAVERSAL; l11.seed = 1101;
	l11.name = "1.1 - The Patrol Route";
	l11.objective = "Guards patrol the vault rooms. Click rooms in the exact order the patrol will visit them.";
	l11.hint = "Preorder: Root-Left-Right. Inorder: Left-Root-Right. Postorder: Left-Right-Root. Level-order: Top-to-bottom.";
	l11.stageCount = 4;
	int s11a[7] = { 50, 30, 70, 20, 40, 60, 80 };
	int s11b[7] = { 40, 20, 60, 10, 30, 50, 70 };
	int s11c[7] = { 60, 30, 80, 15, 45, 75, 90 };
	int s11d[7] = { 55, 25, 85, 12, 35, 65, 95 };
	l11.stageKeyCounts[0] = 7; for (int i = 0; i < 7; i++) l11.stageKeys[0][i] = s11a[i];
	l11.stageKeyCounts[1] = 7; for (int i = 0; i < 7; i++) l11.stageKeys[1][i] = s11b[i];
	l11.stageKeyCounts[2] = 7; for (int i = 0; i < 7; i++) l11.stageKeys[2][i] = s11c[i];
	l11.stageKeyCounts[3] = 7; for (int i = 0; i < 7; i++) l11.stageKeys[3][i] = s11d[i];
	levels[levelCount++] = l11;

	LevelDefinition l12;
	l12.levelId = 2; l12.code = "1.2"; l12.mode = LEVEL_MODE_RECONSTRUCT; l12.seed = 1202;
	l12.name = "1.2 - Decode the Blueprint";
	l12.objective = "Reconstruct the hidden vault blueprint from Preorder+Inorder and Postorder+Inorder sequences.";
	l12.hint = "Preorder starts with the root; Postorder ends with the root. Use Inorder to split left and right subtrees.";
	l12.stageCount = 2;
	int s12a[7] = { 50, 25, 75, 10, 30, 60, 90 };
	int s12b[7] = { 40, 20, 60, 15, 35, 55, 85 };
	l12.stageKeyCounts[0] = 7; for (int i = 0; i < 7; i++) l12.stageKeys[0][i] = s12a[i];
	l12.stageKeyCounts[1] = 7; for (int i = 0; i < 7; i++) l12.stageKeys[1][i] = s12b[i];
	levels[levelCount++] = l12;

	LevelDefinition l13;
	l13.levelId = 3; l13.code = "1.3"; l13.mode = LEVEL_MODE_HEIGHT_DIAMETER; l13.seed = 1303;
	l13.name = "1.3 - Upward Alarm";
	l13.objective = "Alarm spreads upward from the leaves! Verify each room's height in postorder, then report the diameter.";
	l13.hint = "Leaf height is 1. Height(node) = 1 + max(left, right). Click leaves first, then work upward to the root.";
	l13.stageCount = 1;
	int s13[9] = { 50, 30, 70, 20, 40, 60, 80, 10, 25 };
	l13.stageKeyCounts[0] = 9; for (int i = 0; i < 9; i++) l13.stageKeys[0][i] = s13[i];
	levels[levelCount++] = l13;

	LevelDefinition l14;
	l14.levelId = 4; l14.code = "1.4"; l14.mode = LEVEL_MODE_LCA_PATH; l14.seed = 1404;
	l14.name = "1.4 - Escape Route Junction";
	l14.objective = "Find where two escape routes meet! Click the Lowest Common Ancestor (LCA), then trace the escape path.";
	l14.hint = "The LCA is the lowest room that is an ancestor of both highlighted target rooms.";
	l14.stageCount = 1;
	int s14[7] = { 50, 30, 70, 20, 40, 60, 80 };
	l14.stageKeyCounts[0] = 7; for (int i = 0; i < 7; i++) l14.stageKeys[0][i] = s14[i];
	l14.queryCount = 2; l14.queryK[0] = 20; l14.queryK[1] = 40;
	levels[levelCount++] = l14;

	LevelDefinition l15;
	l15.levelId = 5; l15.code = "1.5"; l15.mode = LEVEL_MODE_MIRROR; l15.seed = 1505;
	l15.name = "1.5 - Mirror the Vault";
	l15.objective = "Invert the vault! Swap left and right children by clicking rooms bottom-up (or press Auto Mirror).";
	l15.hint = "Click each room that has children to swap its left & right subtrees until the tree matches the mirror.";
	l15.stageCount = 1;
	int s15[7] = { 50, 30, 70, 20, 40, 60, 80 };
	l15.stageKeyCounts[0] = 7; for (int i = 0; i < 7; i++) l15.stageKeys[0][i] = s15[i];
	levels[levelCount++] = l15;
}

void LevelManager::loadDefaultAct2Levels()
{
	if (levelCount + 5 > MAX_LEVEL_DEFS) return;

	LevelDefinition l21;
	l21.levelId = 6; l21.code = "2.1"; l21.mode = LEVEL_MODE_BST_SEARCH; l21.seed = 2101;
	l21.name = "2.1 - Search Heist";
	l21.objective = "Search for target loot rooms in the BST! Navigate left/right at each room; alarm counts comparisons.";
	l21.hint = "Smaller keys go left, larger go right. Follow the exact BST search path from the root.";
	l21.stageCount = 1;
	int s21[7] = { 50, 30, 70, 15, 35, 65, 85 };
	l21.stageKeyCounts[0] = 7; for (int i = 0; i < 7; i++) l21.stageKeys[0][i] = s21[i];
	l21.queryCount = 3; l21.queryK[0] = 35; l21.queryK[1] = 85; l21.queryK[2] = 15;
	levels[levelCount++] = l21;

	LevelDefinition l22;
	l22.levelId = 7; l22.code = "2.2"; l22.mode = LEVEL_MODE_BST_INSERT; l22.seed = 2202;
	l22.name = "2.2 - Stash Loot";
	l22.objective = "Stash incoming treasure keys into the BST! Follow the sorted path to the parent slot; reject duplicates.";
	l22.hint = "Smaller keys go left, larger go right. Click Reject Duplicate when an incoming key already exists.";
	l22.stageCount = 1;
	int s22[3] = { 50, 25, 75 };
	l22.stageKeyCounts[0] = 3; for (int i = 0; i < 3; i++) l22.stageKeys[0][i] = s22[i];
	l22.queryCount = 5; l22.queryK[0] = 15; l22.queryK[1] = 35; l22.queryK[2] = 65; l22.queryK[3] = 85; l22.queryK[4] = 25;
	levels[levelCount++] = l22;

	LevelDefinition l23;
	l23.levelId = 8; l23.code = "2.3"; l23.mode = LEVEL_MODE_BST_DELETE; l23.seed = 2303;
	l23.name = "2.3 - Steal and Collapse";
	l23.objective = "Delete target rooms! Pick the deletion case (Leaf, One Child, or Two Children) to watch the animation.";
	l23.hint = "Leaf: unlink. One child: bypass. Two children: swap with inorder successor, then delete successor.";
	l23.stageCount = 1;
	int s23[8] = { 50, 30, 70, 20, 40, 60, 80, 35 };
	l23.stageKeyCounts[0] = 8; for (int i = 0; i < 8; i++) l23.stageKeys[0][i] = s23[i];
	l23.queryCount = 3; l23.queryK[0] = 20; l23.queryK[1] = 40; l23.queryK[2] = 50;
	levels[levelCount++] = l23;

	LevelDefinition l24;
	l24.levelId = 9; l24.code = "2.4"; l24.mode = LEVEL_MODE_BST_RANGE; l24.seed = 2404;
	l24.name = "2.4 - Range Raid";
	l24.objective = "Raid all rooms in range [20, 65]! Skipped subtrees are greyed out; score rewards pruning.";
	l24.hint = "Click every room with key in [20, 65] without clicking greyed-out skipped subtrees.";
	l24.stageCount = 1;
	int s24[9] = { 50, 25, 75, 10, 35, 60, 90, 20, 65 };
	l24.stageKeyCounts[0] = 9; for (int i = 0; i < 9; i++) l24.stageKeys[0][i] = s24[i];
	l24.queryCount = 2; l24.queryK[0] = 20; l24.queryK[1] = 65;
	levels[levelCount++] = l24;

	LevelDefinition l25;
	l25.levelId = 17; l25.code = "2.5"; l25.mode = LEVEL_MODE_BST_BOSS; l25.seed = 2505;
	l25.name = "2.5 - Boss: The Lazy Architect";
	l25.objective = "Sorted deliveries turned the BST into a height-n corridor! Search for target 70 before alarm fills.";
	l25.hint = "Inserting sorted keys creates a degenerate O(n) chain — showing why AVL balancing is needed!";
	l25.stageCount = 1;
	int s25[7] = { 10, 20, 30, 40, 50, 60, 70 };
	l25.stageKeyCounts[0] = 7; for (int i = 0; i < 7; i++) l25.stageKeys[0][i] = s25[i];
	l25.queryCount = 1; l25.queryK[0] = 70;
	levels[levelCount++] = l25;
}

void LevelManager::loadDefaultLevels()
{
	if (levelCount + 7 > MAX_LEVEL_DEFS) return;

	// 3.1 Badges (levelId = 10)
	LevelDefinition l1;
	l1.levelId = 10;
	l1.code = "3.1";
	l1.mode = LEVEL_MODE_BADGES;
	l1.seed = 3101;
	l1.name = "3.1 - Read the Badges";
	l1.objective = "Every room shows a badge. Green means -1, 0 or 1. Red means violation. Click all unbalanced rooms.";
	l1.hint = "Balance Factor = height(left) - height(right). Click rooms where BF is +2, -2, or worse.";
	l1.stageCount = 1;
	int k1[8] = { 50, 25, 80, 15, 10, 8, 90, 95 };
	l1.stageKeyCounts[0] = 8;
	for (int i = 0; i < 8; i++) l1.stageKeys[0][i] = k1[i];
	levels[levelCount++] = l1;

	// 3.2 Single Rotations (levelId = 11; LL and RR appear twice each)
	LevelDefinition l2;
	l2.levelId = 11;
	l2.code = "3.2";
	l2.mode = LEVEL_MODE_SINGLE_ROT;
	l2.seed = 3202;
	l2.name = "3.2 - Single Rotations";
	l2.objective = "Select the unbalanced pivot room and click Rotate Right (LL) or Rotate Left (RR).";
	l2.hint = "LL (BF +2, left child BF >= 0) -> Rotate Right. RR (BF -2, right child BF <= 0) -> Rotate Left.";
	l2.stageCount = 4;
	int s20[5] = { 60, 40, 80, 30, 20 };
	int s21[5] = { 40, 20, 60, 70, 80 };
	int s22[3] = { 50, 30, 15 };
	int s23[3] = { 30, 50, 75 };
	l2.stageKeyCounts[0] = 5; for (int i = 0; i < 5; i++) l2.stageKeys[0][i] = s20[i];
	l2.stageKeyCounts[1] = 5; for (int i = 0; i < 5; i++) l2.stageKeys[1][i] = s21[i];
	l2.stageKeyCounts[2] = 3; for (int i = 0; i < 3; i++) l2.stageKeys[2][i] = s22[i];
	l2.stageKeyCounts[3] = 3; for (int i = 0; i < 3; i++) l2.stageKeys[3][i] = s23[i];
	levels[levelCount++] = l2;

	// 3.3 Double Rotations (levelId = 12; LR and RL appear twice each)
	LevelDefinition l3;
	l3.levelId = 12;
	l3.code = "3.3";
	l3.mode = LEVEL_MODE_DOUBLE_ROT;
	l3.seed = 3303;
	l3.name = "3.3 - Double Rotations";
	l3.objective = "Step 1: Click Identify LR or RL. Step 2: Rotate child pivot. Step 3: Rotate upper pivot.";
	l3.hint = "LR: Rotate Left on left child, then Rotate Right on pivot. RL: Rotate Right on right child, then Rotate Left on pivot.";
	l3.stageCount = 4;
	int s30[3] = { 50, 20, 35 };
	int s31[3] = { 30, 60, 45 };
	int s32[5] = { 70, 40, 90, 20, 30 };
	int s33[5] = { 30, 10, 60, 80, 70 };
	l3.stageKeyCounts[0] = 3; for (int i = 0; i < 3; i++) l3.stageKeys[0][i] = s30[i];
	l3.stageKeyCounts[1] = 3; for (int i = 0; i < 3; i++) l3.stageKeys[1][i] = s31[i];
	l3.stageKeyCounts[2] = 5; for (int i = 0; i < 5; i++) l3.stageKeys[2][i] = s32[i];
	l3.stageKeyCounts[3] = 5; for (int i = 0; i < 5; i++) l3.stageKeys[3][i] = s33[i];
	levels[levelCount++] = l3;

	// 3.4 Auto + Prediction (levelId = 13)
	LevelDefinition l4;
	l4.levelId = 13;
	l4.code = "3.4";
	l4.mode = LEVEL_MODE_PREDICT;
	l4.seed = 3404;
	l4.name = "3.4 - Auto + Prediction";
	l4.objective = "The vault repairs itself with animation. Before each insert, predict which rotation (if any) will occur.";
	l4.hint = "Trace where the new key lands and check if any ancestor reaches BF +2 or -2.";
	l4.stageCount = 1;
	int s40[8] = { 40, 20, 10, 30, 35, 50, 60, 55 };
	l4.stageKeyCounts[0] = 8; for (int i = 0; i < 8; i++) l4.stageKeys[0][i] = s40[i];
	levels[levelCount++] = l4;

	// 3.4B Architect's Gauntlet (levelId = 14)
	LevelDefinition l4b;
	l4b.levelId = 14;
	l4b.code = "3.4B";
	l4b.mode = LEVEL_MODE_PREDICT;
	l4b.seed = 3455;
	l4b.name = "3.4B - Architect's Gauntlet";
	l4b.objective = "Predict every AVL rotation across a rapid 10-key vault sequence.";
	l4b.hint = "Compare the new key against the unbalanced ancestor and its heavy child to distinguish LL/LR and RR/RL.";
	l4b.stageCount = 1;
	int s4b[10] = { 50, 30, 20, 40, 35, 70, 80, 75, 15, 10 };
	l4b.stageKeyCounts[0] = 10; for (int i = 0; i < 10; i++) l4b.stageKeys[0][i] = s4b[i];
	levels[levelCount++] = l4b;

	// 3.5 Boss: Order-Statistic Heist (levelId = 15)
	LevelDefinition l5;
	l5.levelId = 15;
	l5.code = "3.5";
	l5.mode = LEVEL_MODE_BOSS_OS;
	l5.seed = 3505;
	l5.name = "3.5 - Boss: Order-Statistic";
	l5.objective = "Steal the k-th most valuable treasure in O(log n) steps using subtree sizes!";
	l5.hint = "k-th most valuable = (size - k + 1)-th smallest. Compare target index with left->size + 1 at each room.";
	l5.stageCount = 1;
	int s50[11] = { 50, 30, 70, 20, 40, 60, 80, 10, 25, 65, 90 };
	l5.stageKeyCounts[0] = 11; for (int i = 0; i < 11; i++) l5.stageKeys[0][i] = s50[i];
	l5.queryCount = 3;
	l5.queryK[0] = 3;
	l5.queryK[1] = 7;
	l5.queryK[2] = 1;
	levels[levelCount++] = l5;

	// Endless Survival (levelId = 99, LAST level of Act 3)
	LevelDefinition lEnd;
	lEnd.levelId = 99;
	lEnd.code = "ENDLESS";
	lEnd.mode = LEVEL_MODE_ENDLESS;
	lEnd.seed = 9909;
	lEnd.name = "Endless Survival";
	lEnd.objective = "Survive the accelerating stream of inserts and deletes while keeping the AVL vault valid!";
	lEnd.hint = "Predict incoming rotations before the timer expires to avoid alarm penalties as difficulty ramps up.";
	lEnd.stageCount = 1;
	int sEnd[7] = { 50, 30, 70, 20, 40, 60, 80 };
	lEnd.stageKeyCounts[0] = 7; for (int i = 0; i < 7; i++) lEnd.stageKeys[0][i] = sEnd[i];
	levels[levelCount++] = lEnd;
}

void LevelManager::loadDefaultAct4Levels()
{
	if (levelCount + 5 > MAX_LEVEL_DEFS)
	{
		return;
	}

	LevelDefinition l41;
	l41.levelId = 20; l41.code = "4.1"; l41.mode = LEVEL_MODE_HEAP_BUILD; l41.seed = 4101;
	l41.name = "4.1 - Activate the Vault";
	l41.objective = "Build a valid Max Heap! Click a parent and its LARGER child (in Tree or Array View) to swap until every parent >= its children.";
	l41.hint = "Work bottom-up from index (n/2 - 1) to 0. Swap each red violating parent with its larger child (or press Build Max Heap).";
	l41.stageCount = 2;
	int s41a[7] = { 18, 42, 27, 65, 31, 54, 12 };
	int s41b[7] = { 10, 20, 30, 40, 50, 60, 70 };
	l41.stageKeyCounts[0] = 7; for (int i = 0; i < 7; i++) l41.stageKeys[0][i] = s41a[i];
	l41.stageKeyCounts[1] = 7; for (int i = 0; i < 7; i++) l41.stageKeys[1][i] = s41b[i];
	levels[levelCount++] = l41;

	LevelDefinition l42;
	l42.levelId = 21; l42.code = "4.2"; l42.mode = LEVEL_MODE_HEAP_REPAIR; l42.seed = 4202;
	l42.name = "4.2 - Repair the Security Locks";
	l42.objective = "Repair the deliberately disturbed Max Heap using sift-up and sift-down swaps (or select the faulty node and click Heapify).";
	l42.hint = "Stage 1 has an oversized leaf that must sift UP to the root. Stage 2 has a weak root that must sift DOWN with its larger child.";
	l42.stageCount = 2;
	int s42a[7] = { 80, 65, 70, 40, 55, 30, 95 };
	int s42b[7] = { 15, 75, 68, 52, 48, 40, 35 };
	l42.stageKeyCounts[0] = 7; for (int i = 0; i < 7; i++) l42.stageKeys[0][i] = s42a[i];
	l42.stageKeyCounts[1] = 7; for (int i = 0; i < 7; i++) l42.stageKeys[1][i] = s42b[i];
	levels[levelCount++] = l42;

	LevelDefinition l43;
	l43.levelId = 22; l43.code = "4.3"; l43.mode = LEVEL_MODE_HEAP_EXTRACT; l43.seed = 4303;
	l43.name = "4.3 - Extract the Greatest Treasure";
	l43.objective = "Extract the 4 highest-value treasures! Click Extract Max to move the root to the sorted region, then restore the active Max Heap.";
	l43.hint = "Click Extract Max when the active heap is valid, then sift the new root down until every red violation disappears.";
	l43.stageCount = 1;
	int s43[7] = { 90, 75, 75, 50, 60, 40, 70 };
	l43.stageKeyCounts[0] = 7; for (int i = 0; i < 7; i++) l43.stageKeys[0][i] = s43[i];
	l43.queryCount = 1; l43.queryK[0] = 4;
	levels[levelCount++] = l43;

	LevelDefinition l44;
	l44.levelId = 23; l44.code = "4.4"; l44.mode = LEVEL_MODE_HEAP_RACE; l44.seed = 4404;
	l44.name = "4.4 - Race Against the Guards";
	l44.objective = "Beat the alarm! Build the Max Heap and complete 5 Extract Max + Heapify iterations before the alarm meter fills.";
	l44.hint = "Eliminate all red violations first, then alternate Extract Max and sift-down repairs without making invalid swaps.";
	l44.stageCount = 1;
	int s44[8] = { 45, 70, 45, 90, 70, 30, 90, 60 };
	l44.stageKeyCounts[0] = 8; for (int i = 0; i < 8; i++) l44.stageKeys[0][i] = s44[i];
	l44.queryCount = 1; l44.queryK[0] = 5;
	levels[levelCount++] = l44;

	LevelDefinition l45;
	l45.levelId = 24; l45.code = "4.5"; l45.mode = LEVEL_MODE_HEAP_BOSS; l45.seed = 4505;
	l45.name = "4.5 - Final Vault Boss";
	l45.objective = "Complete the full Heap Sort workflow! Build the Max Heap and extract every treasure until the entire array is sorted ascending.";
	l45.hint = "Step 1: Make every parent >= its children. Step 2: Repeatedly Extract Max and repair the root until all 9 treasures are sorted!";
	l45.stageCount = 1;
	int s45[9] = { 24, 62, 15, 88, 41, 73, 55, 19, 88 };
	l45.stageKeyCounts[0] = 9; for (int i = 0; i < 9; i++) l45.stageKeys[0][i] = s45[i];
	levels[levelCount++] = l45;
}

int LevelManager::getLevelCount() const
{
	return levelCount;
}

const LevelDefinition* LevelManager::getLevelDef(int index) const
{
	if (index < 0 || index >= levelCount)
	{
		return nullptr;
	}
	return &levels[index];
}

const LevelDefinition* LevelManager::getLevelDefById(int levelId) const
{
	for (int i = 0; i < levelCount; i++)
	{
		if (levels[i].levelId == levelId)
		{
			return &levels[i];
		}
	}
	return nullptr;
}

const LevelDefinition* LevelManager::getCurrentLevelDef() const
{
	return getLevelDef(currentLevelIndex);
}

int LevelManager::getNextLevelId() const
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || def->mode == LEVEL_MODE_ENDLESS)
	{
		return -1;
	}

	// Dynamically walk loaded JSON campaign levels, skipping Endless Survival so Act 3 Boss advances to Act 4
	for (int i = currentLevelIndex + 1; i < levelCount; i++)
	{
		if (levels[i].mode != LEVEL_MODE_ENDLESS)
		{
			return levels[i].levelId;
		}
	}
	return -1;
}

bool LevelManager::startLevelById(int levelId)
{
	for (int i = 0; i < levelCount; i++)
	{
		if (levels[i].levelId == levelId)
		{
			return startLevelByIndex(i);
		}
	}
	return false;
}

void LevelManager::scanUnbalancedNodes(AVLNode* node)
{
	if (node == nullptr)
	{
		return;
	}
	int bf = activeTree->balanceFactor(node);
	if ((bf < -1 || bf > 1) && unbalancedTotal < MAX_BADGE_TARGETS)
	{
		unbalancedNodeIds[unbalancedTotal] = node->id;
		unbalancedFound[unbalancedTotal] = false;
		unbalancedTotal++;
	}
	scanUnbalancedNodes(node->leftAVL());
	scanUnbalancedNodes(node->rightAVL());
}

AVLNode* LevelManager::findLowestUnbalanced(AVLNode* node) const
{
	if (node == nullptr)
	{
		return nullptr;
	}
	AVLNode* leftUnb = findLowestUnbalanced(node->leftAVL());
	if (leftUnb != nullptr)
	{
		return leftUnb;
	}
	AVLNode* rightUnb = findLowestUnbalanced(node->rightAVL());
	if (rightUnb != nullptr)
	{
		return rightUnb;
	}
	int bf = activeTree->balanceFactor(node);
	if (bf < -1 || bf > 1)
	{
		return node;
	}
	return nullptr;
}

void LevelManager::computeDoubleRotationPlan()
{
	doubleRotStep = 0;
	expectedDoubleCase = NONE;
	firstRotPivotId = 0;
	firstRotLeft = false;
	secondRotPivotId = 0;
	secondRotLeft = false;

	AVLNode* pivot = findLowestUnbalanced(activeTree->getRoot());
	if (pivot == nullptr)
	{
		return;
	}

	int bf = activeTree->balanceFactor(pivot);
	secondRotPivotId = pivot->id;
	if (bf > 1 && pivot->left != nullptr && activeTree->balanceFactor(pivot->leftAVL()) < 0)
	{
		expectedDoubleCase = LR;
		firstRotPivotId = pivot->left->id;
		firstRotLeft = true;
		secondRotLeft = false;
	}
	else if (bf < -1 && pivot->right != nullptr && activeTree->balanceFactor(pivot->rightAVL()) > 0)
	{
		expectedDoubleCase = RL;
		firstRotPivotId = pivot->right->id;
		firstRotLeft = false;
		secondRotLeft = true;
	}
}

void LevelManager::computePredictionForNextKey()
{
	expectedPredictionRot = NONE;
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr)
	{
		return;
	}

	int nextKey = 0;
	if (def->mode == LEVEL_MODE_PREDICT)
	{
		if (currentSubIndex >= def->stageKeyCounts[0])
		{
			return;
		}
		nextKey = getNextPredictionKey();
	}
	else if (def->mode == LEVEL_MODE_ENDLESS)
	{
		nextKey = endlessNextKey;
	}
	else
	{
		return;
	}

	// Use a snapshot into scratchTree so the real tree is never modified by prediction!
	char snap[SNAPSHOT_BUF_CAPACITY];
	int len = 0;
	if (saveManager.captureSnapshot(*activeTree, snap, SNAPSHOT_BUF_CAPACITY, len))
	{
		scratchTree->setEventRecording(false);
		if (saveManager.restoreSnapshot(*scratchTree, snap))
		{
			if (def->mode == LEVEL_MODE_ENDLESS && endlessNextIsDelete)
			{
				scratchTree->remove(nextKey);
			}
			else
			{
				scratchTree->insert(nextKey);
			}
			expectedPredictionRot = scratchTree->getLastRotation();
		}
	}
}

void LevelManager::setupBossQuery(int queryIdx)
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || queryIdx >= def->queryCount)
	{
		return;
	}

	bossSizeCheckPassed = activeTree->validateSizes() && activeTree->isValid();

	int totalSize = activeTree->getSize(activeTree->getRoot());
	int kValuable = def->queryK[queryIdx];
	if (kValuable < 1) kValuable = 1;
	if (kValuable > totalSize) kValuable = totalSize;

	currentKMostValuable = kValuable;
	// Mapping required by spec: "k-th most valuable" = (size - k + 1)-th smallest
	currentTargetSmallestIndex = totalSize - kValuable + 1;

	// Compute exact O(log n) path on scratchTree so live tree state/events aren't touched
	bossPathLength = 0;
	bossPathStep = 0;
	currentTargetKey = 0;

	AVLNode* curr = activeTree->getRoot();
	int remK = currentTargetSmallestIndex;
	while (curr != nullptr && bossPathLength < MAX_BADGE_TARGETS)
	{
		bossPathNodeIds[bossPathLength] = curr->id;
		bossPathLength++;
		int leftSize = activeTree->getSize(curr->leftAVL());
		if (remK == leftSize + 1)
		{
			currentTargetKey = curr->key;
			break;
		}
		else if (remK <= leftSize)
		{
			curr = curr->leftAVL();
		}
		else
		{
			remK = remK - leftSize - 1;
			curr = curr->rightAVL();
		}
	}

	statusMessage = "Boss Heist Wave " + to_string(queryIdx + 1) + "/" + to_string(def->queryCount) +
		": Steal #" + to_string(currentKMostValuable) + " most valuable (= " +
		to_string(currentTargetSmallestIndex) + "-th smallest of " + to_string(totalSize) + ").";
}

int LevelManager::computeOptimalStepsForLevel(const LevelDefinition& def)
{
	scratchTree->setEventRecording(false);
	scratchTree->clear();

	if (def.mode == LEVEL_MODE_BADGES)
	{
		int seedOffset = (def.seed % 3) - 1;
		for (int i = 0; i < def.stageKeyCounts[0]; i++)
		{
			scratchTree->insertUnbalanced(def.stageKeys[0][i] + seedOffset);
		}
		int count = 0;
		// Count unbalanced nodes in scratchTree
		// Simple recursive traversal via stack array of pointers
		AVLNode* stack[64];
		int top = 0;
		if (scratchTree->getRoot() != nullptr)
		{
			stack[top++] = scratchTree->getRoot();
		}
		while (top > 0)
		{
			top--;
			AVLNode* n = stack[top];
			int bf = scratchTree->balanceFactor(n);
			if (bf < -1 || bf > 1)
			{
				count++;
			}
			if (n->left != nullptr && top < 63) stack[top++] = n->leftAVL();
			if (n->right != nullptr && top < 63) stack[top++] = n->rightAVL();
		}
		return count > 0 ? count : 1;
	}
	else if (def.mode == LEVEL_MODE_SINGLE_ROT)
	{
		// 1 rotation step per stage
		return def.stageCount > 0 ? def.stageCount : 4;
	}
	else if (def.mode == LEVEL_MODE_DOUBLE_ROT)
	{
		// 2 rotation steps per stage (case identification is free if correct, rotations take 1 step each)
		int stages = def.stageCount > 0 ? def.stageCount : 4;
		return stages * 2;
	}
	else if (def.mode == LEVEL_MODE_PREDICT)
	{
		scratchTree->clear();
		scratchTree->resetStepCount();
		int seedOffset = (def.seed % 3);
		for (int i = 0; i < def.stageKeyCounts[0]; i++)
		{
			scratchTree->insert(def.stageKeys[0][i] + seedOffset);
		}
		int steps = scratchTree->getStepCount();
		return steps > 0 ? steps : def.stageKeyCounts[0];
	}
	else if (def.mode == LEVEL_MODE_BOSS_OS)
	{
		scratchTree->clear();
		for (int i = 0; i < def.stageKeyCounts[0]; i++)
		{
			scratchTree->insert(def.stageKeys[0][i]);
		}
		scratchTree->resetStepCount();
		int totalSteps = 0;
		for (int q = 0; q < def.queryCount; q++)
		{
			int sz = scratchTree->getSize(scratchTree->getRoot());
			int kVal = def.queryK[q];
			if (kVal < 1) kVal = 1;
			if (kVal > sz) kVal = sz;
			int smallestIdx = sz - kVal + 1;
			scratchTree->resetStepCount();
			scratchTree->kth(smallestIdx);
			totalSteps += scratchTree->getStepCount();
			if (q == 0)
			{
				scratchTree->insert(15);
				scratchTree->insert(85);
			}
			else if (q == 1)
			{
				scratchTree->remove(30);
			}
		}
		return totalSteps > 0 ? totalSteps : 9;
	}
	else if (isAct1Mode(def.mode))
	{
		BinaryTree scratchBT;
		scratchBT.setEventRecording(false);
		if (def.mode == LEVEL_MODE_TRAVERSAL)
		{
			int total = 0;
			for (int s = 0; s < def.stageCount; s++)
			{
				buildAct1TreeFromKeys(&scratchBT, def.stageKeys[s], def.stageKeyCounts[s]);
				total += scratchBT.countNodes();
			}
			return total > 0 ? total : 7;
		}
		else if (def.mode == LEVEL_MODE_RECONSTRUCT)
		{
			return def.stageCount > 0 ? def.stageCount * 2 : 4;
		}
		else if (def.mode == LEVEL_MODE_HEIGHT_DIAMETER)
		{
			buildAct1TreeFromKeys(&scratchBT, def.stageKeys[0], def.stageKeyCounts[0]);
			return scratchBT.countNodes() + 1;
		}
		else if (def.mode == LEVEL_MODE_LCA_PATH)
		{
			buildAct1TreeFromKeys(&scratchBT, def.stageKeys[0], def.stageKeyCounts[0]);
			int keyA = (def.queryCount >= 2) ? def.queryK[0] : 20;
			int keyB = (def.queryCount >= 2) ? def.queryK[1] : 40;
			TreeNode* lcaNode = scratchBT.findLCAByKey(keyA, keyB);
			// Find nodes A and B by key via preorder
			Nodearray pre;
			scratchBT.getPreorder(pre, true);
			TreeNode* nodeA = nullptr;
			TreeNode* nodeB = nullptr;
			for (int i = 0; i < pre.getsize(); i++)
			{
				TreeNode* n = scratchBT.findNodeById(pre.getid(i));
				if (n != nullptr && n->key == keyA) nodeA = n;
				if (n != nullptr && n->key == keyB) nodeB = n;
			}
			if (lcaNode != nullptr && nodeA != nullptr && nodeB != nullptr)
			{
				Nodearray pA = scratchBT.getPathTo(nodeA->id);
				Nodearray pB = scratchBT.getPathTo(nodeB->id);
				int lA = 0, lB = 0;
				for (int i = 0; i < pA.getsize(); i++) if (pA.getid(i) == lcaNode->id) lA = i;
				for (int i = 0; i < pB.getsize(); i++) if (pB.getid(i) == lcaNode->id) lB = i;
				int pathNodes = (pA.getsize() - lA) + (pB.getsize() - lB - 1);
				return 1 + pathNodes; // 1 LCA click + path nodes
			}
			return 4;
		}
		else if (def.mode == LEVEL_MODE_MIRROR)
		{
			buildAct1TreeFromKeys(&scratchBT, def.stageKeys[0], def.stageKeyCounts[0]);
			Nodearray pre;
			scratchBT.getPreorder(pre, true);
			int internalNodes = 0;
			for (int i = 0; i < pre.getsize(); i++)
			{
				TreeNode* n = scratchBT.findNodeById(pre.getid(i));
				if (n != nullptr && (n->left != nullptr || n->right != nullptr))
				{
					internalNodes++;
				}
			}
			return internalNodes > 0 ? internalNodes : 1;
		}
		return 6;
	}
	else if (isAct2Mode(def.mode))
	{
		BST scratchBst;
		scratchBst.setEventRecording(false);
		for (int i = 0; i < def.stageKeyCounts[0]; i++)
		{
			scratchBst.insert(def.stageKeys[0][i]);
		}
		scratchBst.resetStepCount();
		if (def.mode == LEVEL_MODE_BST_SEARCH || def.mode == LEVEL_MODE_BST_BOSS)
		{
			int total = 0;
			for (int q = 0; q < def.queryCount; q++)
			{
				scratchBst.resetStepCount();
				scratchBst.search(def.queryK[q]);
				total += scratchBst.getStepCount();
			}
			return total > 0 ? total : 1;
		}
		else if (def.mode == LEVEL_MODE_BST_INSERT)
		{
			int total = 0;
			for (int q = 0; q < def.queryCount; q++)
			{
				scratchBst.resetStepCount();
				bool ok = scratchBst.insert(def.queryK[q]);
				int s = scratchBst.getStepCount();
				total += ok ? s : 1;
			}
			return total > 0 ? total : 1;
		}
		else if (def.mode == LEVEL_MODE_BST_DELETE)
		{
			return def.queryCount > 0 ? def.queryCount : 1;
		}
		else if (def.mode == LEVEL_MODE_BST_RANGE)
		{
			int lo = (def.queryCount >= 2) ? def.queryK[0] : 20;
			int hi = (def.queryCount >= 2) ? def.queryK[1] : 65;
			Nodearray res;
			scratchBst.rangeQuery(lo, hi, res);
			return res.getsize() > 0 ? res.getsize() : 1;
		}
		return 6;
	}
	else if (isHeapMode(def.mode))
	{
		scratchHeap->setEventRecording(false);
		int totalSteps = 0;
		if (def.mode == LEVEL_MODE_HEAP_BUILD || def.mode == LEVEL_MODE_HEAP_REPAIR)
		{
			for (int s = 0; s < def.stageCount; s++)
			{
				scratchHeap->clear();
				scratchHeap->loadUnsortedArray(def.stageKeys[s], def.stageKeyCounts[s]);
				scratchHeap->resetMetrics();
				scratchHeap->buildMaxHeap();
				totalSteps += scratchHeap->getSwapCount();
			}
		}
		else if (def.mode == LEVEL_MODE_HEAP_EXTRACT)
		{
			scratchHeap->clear();
			scratchHeap->loadUnsortedArray(def.stageKeys[0], def.stageKeyCounts[0]);
			scratchHeap->resetMetrics();
			int targetExt = (def.queryCount > 0 && def.queryK[0] > 0) ? def.queryK[0] : 4;
			if (targetExt > def.stageKeyCounts[0]) targetExt = def.stageKeyCounts[0];
			for (int e = 0; e < targetExt; e++)
			{
				scratchHeap->extractMax();
			}
			totalSteps = scratchHeap->getStepCount();
		}
		else if (def.mode == LEVEL_MODE_HEAP_RACE)
		{
			scratchHeap->clear();
			scratchHeap->loadUnsortedArray(def.stageKeys[0], def.stageKeyCounts[0]);
			scratchHeap->resetMetrics();
			scratchHeap->buildMaxHeap();
			int targetExt = (def.queryCount > 0 && def.queryK[0] > 0) ? def.queryK[0] : 5;
			if (targetExt > def.stageKeyCounts[0]) targetExt = def.stageKeyCounts[0];
			for (int e = 0; e < targetExt; e++)
			{
				scratchHeap->extractMax();
			}
			totalSteps = scratchHeap->getStepCount();
		}
		else if (def.mode == LEVEL_MODE_HEAP_BOSS)
		{
			scratchHeap->clear();
			scratchHeap->loadUnsortedArray(def.stageKeys[0], def.stageKeyCounts[0]);
			scratchHeap->resetMetrics();
			scratchHeap->heapSort();
			totalSteps = scratchHeap->getStepCount();
		}
		return totalSteps > 0 ? totalSteps : 4;
	}
	else
	{
		// Endless mode
		return 20;
	}
}

void LevelManager::setupStage(int stageIdx)
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr)
	{
		return;
	}

	currentStage = stageIdx;
	stageWaitingAdvance = false;
	stageAdvanceTimer = 0.0f;
	activeTree->clear();
	activeTree->setEventRecording(false);

	if (def->mode == LEVEL_MODE_BADGES)
	{
		int seedOffset = (def->seed % 3) - 1;
		for (int i = 0; i < def->stageKeyCounts[0]; i++)
		{
			activeTree->insertUnbalanced(def->stageKeys[0][i] + seedOffset);
		}
		unbalancedTotal = 0;
		unbalancedFoundCount = 0;
		scanUnbalancedNodes(activeTree->getRoot());
		statusMessage = "Inspect room badges: click all " + to_string(unbalancedTotal) + " RED unbalanced rooms (|BF| > 1).";
	}
	else if (def->mode == LEVEL_MODE_SINGLE_ROT)
	{
		int s = stageIdx;
		if (s >= def->stageCount) s = 0;
		int seedOffset = (def->seed + s * 3) % 5;
		for (int i = 0; i < def->stageKeyCounts[s]; i++)
		{
			activeTree->insertUnbalanced(def->stageKeys[s][i] + seedOffset);
		}
		AVLNode* pivot = findLowestUnbalanced(activeTree->getRoot());
		int bf = pivot != nullptr ? activeTree->balanceFactor(pivot) : 0;
		string caseStr = (bf > 1) ? "LL (Left-Left)" : "RR (Right-Right)";
		statusMessage = "Stage " + to_string(s + 1) + "/" + to_string(def->stageCount) +
			" [" + caseStr + "]: Select pivot room or drag its heavy child to rotate!";
	}
	else if (def->mode == LEVEL_MODE_DOUBLE_ROT)
	{
		int s = stageIdx;
		if (s >= def->stageCount) s = 0;
		int seedOffset = (def->seed + s * 2) % 4;
		for (int i = 0; i < def->stageKeyCounts[s]; i++)
		{
			activeTree->insertUnbalanced(def->stageKeys[s][i] + seedOffset);
		}
		computeDoubleRotationPlan();
		statusMessage = "Stage " + to_string(s + 1) + "/" + to_string(def->stageCount) +
			": Step 1 - Identify the imbalance case (click LR or RL in the operation panel).";
	}
	else if (def->mode == LEVEL_MODE_PREDICT)
	{
		int seedOffset = (def->seed % 3);
		// Insert the first key so the vault starts with an entrance room
		if (def->stageKeyCounts[0] > 0)
		{
			activeTree->insert(def->stageKeys[0][0] + seedOffset);
			currentSubIndex = 1;
		}
		computePredictionForNextKey();
		statusMessage = "Predict which rotation will occur when inserting key " +
			to_string(getNextPredictionKey()) + " (choose NONE, LL, RR, LR, or RL).";
	}
	else if (def->mode == LEVEL_MODE_BOSS_OS)
	{
		for (int i = 0; i < def->stageKeyCounts[0]; i++)
		{
			activeTree->insert(def->stageKeys[0][i]);
		}
		currentSubIndex = 0;
		setupBossQuery(0);
	}
	else if (def->mode == LEVEL_MODE_ENDLESS)
	{
		for (int i = 0; i < def->stageKeyCounts[0]; i++)
		{
			activeTree->insert(def->stageKeys[0][i]);
		}
		endlessElapsedSeconds = 0.0f;
		endlessOpTimer = 0.0f;
		endlessOpInterval = 4.5f;
		endlessOpsCompleted = 0;
		endlessNextKey = 10 + (rand() % 85);
		endlessNextIsDelete = false;
		endlessWaitingPrediction = true;
		endlessRunSaved = false;
		computePredictionForNextKey();
		statusMessage = "ENDLESS SURVIVAL: Predict rotation for incoming INSERT " + to_string(endlessNextKey) + " before timer expires!";
	}
	else if (isAct1Mode(def->mode))
	{
		setupAct1Stage(stageIdx);
		notifyTreeMutated();
		return;
	}
	else if (isAct2Mode(def->mode))
	{
		setupAct2Stage(stageIdx);
		notifyTreeMutated();
		return;
	}
	else if (isHeapMode(def->mode))
	{
		int s = stageIdx;
		if (s < 0 || s >= def->stageCount) s = 0;
		activeHeap->clear();
		activeHeap->setEventRecording(false);
		activeHeap->loadUnsortedArray(def->stageKeys[s], def->stageKeyCounts[s]);
		activeHeap->setEventRecording(true);
		activeHeap->resetMetrics();
		heapSelectedIndex = -1;
		heapExtractedCount = 0;
		heapSortCompletedBadge = false;

		if (def->mode == LEVEL_MODE_HEAP_BUILD)
		{
			heapTargetExtractions = 0;
			statusMessage = "Stage " + to_string(s + 1) + "/" + to_string(def->stageCount) +
				": Click a violating parent and its LARGER child to build a Max Heap!";
		}
		else if (def->mode == LEVEL_MODE_HEAP_REPAIR)
		{
			heapTargetExtractions = 0;
			statusMessage = "Stage " + to_string(s + 1) + "/" + to_string(def->stageCount) +
				(s == 0
					? ": Repair the oversized leaf (sift-up swaps or select & click Heapify)!"
					: ": Repair the weak root (sift-down swaps or select & click Heapify)!");
		}
		else if (def->mode == LEVEL_MODE_HEAP_EXTRACT)
		{
			heapTargetExtractions = (def->queryCount > 0 && def->queryK[0] > 0) ? def->queryK[0] : 4;
			if (heapTargetExtractions > def->stageKeyCounts[s]) heapTargetExtractions = def->stageKeyCounts[s];
			statusMessage = "Click Extract Max (0/" + to_string(heapTargetExtractions) +
				" extracted), then repair the remaining active Max Heap!";
		}
		else if (def->mode == LEVEL_MODE_HEAP_RACE)
		{
			heapTargetExtractions = (def->queryCount > 0 && def->queryK[0] > 0) ? def->queryK[0] : 5;
			if (heapTargetExtractions > def->stageKeyCounts[s]) heapTargetExtractions = def->stageKeyCounts[s];
			statusMessage = "Race the alarm! Build Max Heap first, then complete " +
				to_string(heapTargetExtractions) + " Extract Max + Heapify iterations.";
		}
		else if (def->mode == LEVEL_MODE_HEAP_BOSS)
		{
			heapTargetExtractions = def->stageKeyCounts[s];
			statusMessage = "FINAL VAULT BOSS: Build Max Heap, then repeatedly Extract Max & repair until sorted ascending!";
		}
	}

	activeTree->setEventRecording(true);
	activeTree->getEventLog().clear();
	activeTree->resetStepCount();
	notifyTreeMutated();
}

bool LevelManager::startLevelByIndex(int index)
{
	if (index < 0 || index >= levelCount)
	{
		return false;
	}

	currentLevelIndex = index;
	const LevelDefinition& def = levels[index];
	srand(static_cast<unsigned int>(def.seed));

	int optSteps = computeOptimalStepsForLevel(def);
	scoreSystem.resetForLevel(optSteps);
	if (def.mode == LEVEL_MODE_BST_BOSS)
	{
		// Level 2.5 Boss: tighter shrinking alarm capacity (manual §3.2)
		scoreSystem.setAlarmCapacity(optSteps + 2);
	}

	currentStage = 0;
	currentSubIndex = 0;
	levelWon = false;
	levelFailed = false;
	duplicateRejected = false;
	lastRejectedKey = 0;
	undoCount = 0;

	setupStage(0);
	return true;
}

void LevelManager::resetCurrentLevel()
{
	startLevelByIndex(currentLevelIndex);
}

void LevelManager::pushUndoState()
{
	if (undoCount >= MAX_UNDO_HISTORY)
	{
		for (int i = 0; i < MAX_UNDO_HISTORY - 1; i++)
		{
			for (int c = 0; c < SNAPSHOT_BUF_CAPACITY; c++)
			{
				undoBuffers[i][c] = undoBuffers[i + 1][c];
				if (undoBuffers[i][c] == '\0') break;
			}
			undoSubIndex[i] = undoSubIndex[i + 1];
			undoStageIndex[i] = undoStageIndex[i + 1];
			undoDoubleStep[i] = undoDoubleStep[i + 1];
			undoIdentifiedCase[i] = undoIdentifiedCase[i + 1];
			undoHeapExtractedCount[i] = undoHeapExtractedCount[i + 1];
		}
		undoCount = MAX_UNDO_HISTORY - 1;
	}

	int len = 0;
	bool captured = false;
	if (isCurrentLevelHeap())
		captured = saveManager.captureHeapSnapshot(*activeHeap, undoBuffers[undoCount], SNAPSHOT_BUF_CAPACITY, len);
	else if (isCurrentLevelAct1())
		captured = activeBinaryTree->serializeToBuffer(undoBuffers[undoCount], SNAPSHOT_BUF_CAPACITY, len);
	else if (isCurrentLevelAct2())
		captured = activeBST->serializeToBuffer(undoBuffers[undoCount], SNAPSHOT_BUF_CAPACITY, len);
	else
		captured = saveManager.captureSnapshot(*activeTree, undoBuffers[undoCount], SNAPSHOT_BUF_CAPACITY, len);
	if (captured)
	{
		undoSubIndex[undoCount] = isCurrentLevelAct2() ? act2QueryIndex : currentSubIndex;
		undoStageIndex[undoCount] = currentStage;
		undoDoubleStep[undoCount] = doubleRotStep;
		undoIdentifiedCase[undoCount] = expectedDoubleCase;
		undoHeapExtractedCount[undoCount] = heapExtractedCount;
		undoCount++;
	}
}

bool LevelManager::undoLastAction()
{
	if (levelWon || levelFailed)
	{
		statusMessage = "Cannot undo after level end.";
		return false;
	}
	if (undoCount <= 0)
	{
		statusMessage = "Nothing to undo.";
		return false;
	}

	undoCount--;
	const LevelDefinition* def = getCurrentLevelDef();
	if (isCurrentLevelHeap())
	{
		if (saveManager.restoreHeapSnapshot(*activeHeap, undoBuffers[undoCount]))
		{
			currentStage = undoStageIndex[undoCount];
			heapExtractedCount = undoHeapExtractedCount[undoCount];
			heapSelectedIndex = -1;
			stageWaitingAdvance = false;
			levelWon = false;
			levelFailed = false;
			heapSortCompletedBadge = false;
			statusMessage = "Undid last heap action via snapshot.";
			notifyTreeMutated();
			return true;
		}
		return false;
	}

	if (isCurrentLevelAct1())
	{
		if (def != nullptr && (def->mode == LEVEL_MODE_MIRROR || def->mode == LEVEL_MODE_RECONSTRUCT) &&
			activeBinaryTree->restoreFromBuffer(undoBuffers[undoCount]))
		{
			currentStage = undoStageIndex[undoCount];
			levelWon = false;
			levelFailed = false;
			stageWaitingAdvance = false;
			if (def->mode == LEVEL_MODE_RECONSTRUCT)
			{
				Nodearray curIds;
				bool wasRec = activeBinaryTree->getEventLog().isRecording();
				activeBinaryTree->setEventRecording(false);
				activeBinaryTree->getPreorder(curIds, true);
				activeBinaryTree->setEventRecording(wasRec);
				for (int i = 0; i < act1TokenCount; i++)
				{
					bool present = false;
					for (int j = 0; j < curIds.getsize(); j++)
					{
						TreeNode* n = activeBinaryTree->findNodeById(curIds.getid(j));
						if (n != nullptr && n->key == act1TokenKeys[i]) { present = true; break; }
					}
					act1TokenPlaced[i] = present;
				}
				statusMessage = "Undid last blueprint placement via snapshot.";
			}
			else
			{
				statusMessage = "Undid last mirror swap via snapshot.";
			}
			notifyTreeMutated();
			return true;
		}
		setupStage(undoStageIndex[undoCount]);
		statusMessage = "Undid last Act 1 action; stage restored.";
		return true;
	}

	if (isCurrentLevelAct2())
	{
		if (activeBST->restoreFromBuffer(undoBuffers[undoCount]))
		{
			currentStage = undoStageIndex[undoCount];
			act2QueryIndex = undoSubIndex[undoCount];
			levelWon = false;
			levelFailed = false;
			stageWaitingAdvance = false;
			setupAct2Wave(act2QueryIndex);
			statusMessage = "Undid last BST action via snapshot.";
			notifyTreeMutated();
			return true;
		}
		setupStage(undoStageIndex[undoCount]);
		statusMessage = "Undid last Act 2 action; stage restored.";
		return true;
	}

	if (def != nullptr && def->mode == LEVEL_MODE_DOUBLE_ROT &&
		saveManager.restoreSnapshotUnchecked(*activeTree, undoBuffers[undoCount]))
	{
		currentStage = undoStageIndex[undoCount];
		stageWaitingAdvance = false;
		levelWon = false;
		levelFailed = false;
		computeDoubleRotationPlan();
		doubleRotStep = undoDoubleStep[undoCount];
		expectedDoubleCase = undoIdentifiedCase[undoCount];
		statusMessage = "Undid last rotation; step " + to_string(doubleRotStep + 1) + " restored.";
		notifyTreeMutated();
		return true;
	}

	if (def != nullptr && (def->mode == LEVEL_MODE_SINGLE_ROT || def->mode == LEVEL_MODE_DOUBLE_ROT || def->mode == LEVEL_MODE_BADGES))
	{
		setupStage(undoStageIndex[undoCount]);
		levelWon = false;
		levelFailed = false;
		statusMessage = "Undid last action; stage restored.";
		return true;
	}

	if (saveManager.restoreSnapshot(*activeTree, undoBuffers[undoCount]))
	{
		currentSubIndex = undoSubIndex[undoCount];
		currentStage = undoStageIndex[undoCount];
		doubleRotStep = undoDoubleStep[undoCount];
		expectedDoubleCase = undoIdentifiedCase[undoCount];
		stageWaitingAdvance = false;
		levelWon = false;
		levelFailed = false;
		if (def != nullptr && (def->mode == LEVEL_MODE_PREDICT || def->mode == LEVEL_MODE_ENDLESS))
		{
			computePredictionForNextKey();
		}
		else if (def != nullptr && def->mode == LEVEL_MODE_BOSS_OS)
		{
			setupBossQuery(currentSubIndex);
		}
		statusMessage = "Undid last action via tree snapshot.";
		notifyTreeMutated();
		return true;
	}
	return false;
}

bool LevelManager::canUndo() const
{
	return undoCount > 0;
}

bool LevelManager::handleNodeClick(int nodeId)
{
	if (levelWon || levelFailed || stageWaitingAdvance)
	{
		return false;
	}

	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr)
	{
		return false;
	}

	duplicateRejected = false;

	if (isAct1Mode(def->mode))
	{
		TreeNode* clicked = activeBinaryTree->findNodeById(nodeId);
		if (clicked == nullptr) return false;

		if (def->mode == LEVEL_MODE_TRAVERSAL)
		{
			if (act1Step < act1TotalSteps && act1ExpectedIds[act1Step] == nodeId)
			{
				act1Tagged[act1Step] = true;
				act1Step++;
				scoreSystem.addSteps(1);
				scoreSystem.addBonus(15);
				activeBinaryTree->recordVisit(nodeId);
				if (scoreSystem.isAlarmFull())
				{
					levelFailed = true;
					statusMessage = "ALARM FULL! Guards locked down the patrol wing.";
					return true;
				}
				if (act1Step >= act1TotalSteps)
				{
					if (currentStage + 1 < def->stageCount)
					{
						stageWaitingAdvance = true;
						stageAdvanceTimer = 1.25f;
						statusMessage = "Patrol route matched! Preparing next patrol pattern...";
					}
					else
					{
						levelWon = true;
						statusMessage = "All patrol traversals mastered! Level 1.1 cleared!";
					}
				}
				else
				{
					statusMessage = "Correct room [" + to_string(clicked->key) + "] (" +
						to_string(act1Step) + "/" + to_string(act1TotalSteps) + "). Click next room in traversal!";
				}
				return true;
			}
			scoreSystem.applyWrongClickPenalty();
			statusMessage = "Wrong patrol room (+1 Alarm)! Follow the current traversal order.";
			if (scoreSystem.isAlarmFull())
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! Patrol sweep failed.";
			}
			return false;
		}
		else if (def->mode == LEVEL_MODE_HEIGHT_DIAMETER)
		{
			if (act1HeightsDone)
			{
				statusMessage = "All room heights verified! Click [Report Diameter] in the Operation Panel.";
				return true;
			}
			// Must click nodes whose children are already verified (bottom-up postorder)
			int idx = -1;
			for (int i = 0; i < act1TotalSteps; i++)
			{
				if (act1ExpectedIds[i] == nodeId) { idx = i; break; }
			}
			if (idx < 0) return false;
			if (act1Tagged[idx])
			{
				statusMessage = "Room [" + to_string(clicked->key) + "] height (" + to_string(TreeNode::height(clicked)) + ") already verified!";
				return true;
			}
			bool leftReady = (clicked->left == nullptr) || isAct12NodeTagged(clicked->left->id);
			bool rightReady = (clicked->right == nullptr) || isAct12NodeTagged(clicked->right->id);
			if (!leftReady || !rightReady)
			{
				scoreSystem.applyWrongClickPenalty();
				statusMessage = "Bottom-up order (+1 Alarm)! Verify children of [" + to_string(clicked->key) + "] first.";
				if (scoreSystem.isAlarmFull())
				{
					levelFailed = true;
					statusMessage = "ALARM FULL! Failed bottom-up height check.";
				}
				return false;
			}
			act1Tagged[idx] = true;
			act1Step++;
			scoreSystem.addSteps(1);
			scoreSystem.addBonus(15);
			activeBinaryTree->recordVisit(nodeId);
			int h = TreeNode::height(clicked);
			if (scoreSystem.isAlarmFull())
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! Guards locked down the vault wing.";
				return true;
			}
			if (act1Step >= act1TotalSteps)
			{
				act1HeightsDone = true;
				statusMessage = "Room [" + to_string(clicked->key) + "] height=" + to_string(h) +
					". All heights verified! Now click [Report Diameter] (" + to_string(act1ExpectedDiameter) + " nodes)!";
			}
			else
			{
				statusMessage = "Verified room [" + to_string(clicked->key) + "] height = " + to_string(h) +
					" (" + to_string(act1Step) + "/" + to_string(act1TotalSteps) + ").";
			}
			return true;
		}
		else if (def->mode == LEVEL_MODE_LCA_PATH)
		{
			if (!act1LCAFound)
			{
				if (nodeId == act1ExpectedLCAId)
				{
					act1LCAFound = true;
					scoreSystem.addSteps(1);
					scoreSystem.addBonus(35);
					activeBinaryTree->recordVisit(nodeId);
					if (scoreSystem.isAlarmFull())
					{
						levelFailed = true;
						statusMessage = "ALARM FULL! Guards locked down the escape wing.";
						return true;
					}
					statusMessage = "Correct LCA = room [" + to_string(clicked->key) +
						"]! Now trace the path between the two target rooms (either direction, or Auto-Step).";
					return true;
				}
				scoreSystem.applyWrongClickPenalty();
				statusMessage = "Not the LCA (+1 Alarm)! Find the lowest meeting room for the two gold-ringed rooms.";
				if (scoreSystem.isAlarmFull())
				{
					levelFailed = true;
					statusMessage = "ALARM FULL! Failed to locate LCA in time.";
				}
				return false;
			}
			else
			{
				bool matchForward = (act1Step < act1TotalSteps && act1ExpectedIds[act1Step] == nodeId);
				bool matchReverse = (act1Step < act1TotalSteps && act1ReverseIds[act1Step] == nodeId);
				bool validStep = false;
				if (act1Step == 0)
				{
					if (matchForward)
					{
						act1UsingReversePath = false;
						validStep = true;
					}
					else if (matchReverse)
					{
						act1UsingReversePath = true;
						validStep = true;
					}
				}
				else
				{
					validStep = act1UsingReversePath ? matchReverse : matchForward;
				}

				if (validStep)
				{
					act1Tagged[act1Step] = true;
					act1Step++;
					scoreSystem.addSteps(1);
					scoreSystem.addBonus(15);
					activeBinaryTree->recordVisit(nodeId);
					if (scoreSystem.isAlarmFull())
					{
						levelFailed = true;
						statusMessage = "ALARM FULL! Guards cut off the escape route.";
						return true;
					}
					if (act1Step >= act1TotalSteps)
					{
						levelWon = true;
						statusMessage = "Escape route traced through LCA (path length = " + to_string(act1TotalSteps - 1) + " edges)! Level 1.4 cleared!";
					}
					else
					{
						statusMessage = "Path step " + to_string(act1Step) + "/" + to_string(act1TotalSteps) + " traced!";
					}
					return true;
				}
				scoreSystem.applyWrongClickPenalty();
				statusMessage = "Wrong path room (+1 Alarm)! Follow the escape route between the two gold-ringed rooms via LCA.";
				if (scoreSystem.isAlarmFull())
				{
					levelFailed = true;
					statusMessage = "ALARM FULL! Escape route failed.";
				}
				return false;
			}
		}
		else if (def->mode == LEVEL_MODE_MIRROR)
		{
			if (clicked->left == nullptr && clicked->right == nullptr)
			{
				statusMessage = "Leaf room [" + to_string(clicked->key) + "] has no children to swap.";
				return false;
			}
			pushUndoState();
			notifyTreeWillMutate();
			TreeNode* tmp = clicked->left;
			clicked->left = clicked->right;
			clicked->right = tmp;
			activeBinaryTree->getEventLog().clear();
			activeBinaryTree->logEvent(EVENT_SWAP_VALUE,
				clicked->left ? clicked->left->id : 0,
				clicked->right ? clicked->right->id : 0,
				clicked->id,
				EVENT_SIDE_ROOT,
				clicked->key,
				clicked->left ? clicked->left->key : 0,
				clicked->right ? clicked->right->key : 0);
			activeBinaryTree->logEvent(EVENT_DONE, clicked->id, 0, 0, EVENT_SIDE_ROOT, clicked->key, 1, 0, activeBinaryTree->countNodes());
			scoreSystem.addSteps(1);
			if (scoreSystem.isAlarmFull())
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! Mirror heist failed.";
			}
			else if (TreeNode::isSameTree(activeBinaryTree->getRoot(), expectedBinaryTree->getRoot()))
			{
				scoreSystem.addBonus(50);
				levelWon = true;
				statusMessage = "Vault mirrored! Tree equals exact mirror of original — Level 1.5 cleared!";
			}
			else
			{
				statusMessage = "Swapped children of room [" + to_string(clicked->key) + "]. Keep mirroring remaining nodes!";
			}
			notifyTreeMutated();
			return true;
		}
		return true;
	}

	if (isAct2Mode(def->mode))
	{
		TreeNode* clicked = activeBST->findNodeById(nodeId);
		if (clicked == nullptr) return false;

		if (def->mode == LEVEL_MODE_BST_SEARCH || def->mode == LEVEL_MODE_BST_BOSS)
		{
			if (act2PathStep < act2PathLength && act2PathNodeIds[act2PathStep] == nodeId)
			{
				act2PathStep++;
				scoreSystem.addSteps(1);
				activeBST->recordVisit(nodeId);
				if (scoreSystem.isAlarmFull())
				{
					levelFailed = true;
					statusMessage = "ALARM FULL! Guards locked down the BST corridor.";
					return true;
				}
				if (act2PathStep >= act2PathLength)
				{
					scoreSystem.addBonus(35);
					act2QueryIndex++;
					if (act2QueryIndex >= def->queryCount)
					{
						levelWon = true;
						statusMessage = (def->mode == LEVEL_MODE_BST_BOSS)
							? "LAZY ARCHITECT DEFEATED! Degenerate BST height reached n — AVL balancing is essential!"
							: "All BST targets located! Level 2.1 cleared!";
					}
					else
					{
						setupAct2Wave(act2QueryIndex);
					}
				}
				else
				{
					statusMessage = "Visited room [" + to_string(clicked->key) + "]. Select the next room for target [" + to_string(act2TargetKey) + "].";
				}
				return true;
			}
			scoreSystem.applyWrongClickPenalty();
			statusMessage = "Wrong branch (+1 Alarm)! Smaller keys go left, larger go right (target = " + to_string(act2TargetKey) + ").";
			if (scoreSystem.isAlarmFull())
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! Too many wrong BST turns.";
			}
			return false;
		}
		else if (def->mode == LEVEL_MODE_BST_INSERT)
		{
			bool isDup = false;
			for (TreeNode* c = activeBST->getRoot(); c != nullptr; )
			{
				if (c->key == act2TargetKey) { isDup = true; break; }
				c = (act2TargetKey < c->key) ? c->left : c->right;
			}
			if (isDup)
			{
				if (clicked->key == act2TargetKey)
				{
					return handleAct2RejectDuplicate();
				}
				if (act2PathStep < act2PathLength && act2PathNodeIds[act2PathStep] == nodeId)
				{
					act2PathStep++;
					scoreSystem.addSteps(1);
					if (scoreSystem.isAlarmFull())
					{
						levelFailed = true;
						statusMessage = "ALARM FULL! Guards locked down the stash vault.";
						return true;
					}
					if (act2PathStep >= act2PathLength) return handleAct2RejectDuplicate();
					statusMessage = "Visited room [" + to_string(clicked->key) + "] for incoming key [" + to_string(act2TargetKey) + "].";
					return true;
				}
				scoreSystem.applyWrongClickPenalty();
				statusMessage = "Key " + to_string(act2TargetKey) + " is a DUPLICATE! Click it or press [Reject Duplicate].";
				if (scoreSystem.isAlarmFull())
				{
					levelFailed = true;
					statusMessage = "ALARM FULL! Failed duplicate detection.";
				}
				return false;
			}

			if (act2PathStep < act2PathLength && act2PathNodeIds[act2PathStep] == nodeId)
			{
				act2PathStep++;
				scoreSystem.addSteps(1);
				if (scoreSystem.isAlarmFull())
				{
					levelFailed = true;
					statusMessage = "ALARM FULL! Guards locked down the stash vault.";
					return true;
				}
				if (act2PathStep >= act2PathLength)
				{
					pushUndoState();
					notifyTreeWillMutate();
					activeBST->insert(act2TargetKey);
					scoreSystem.addBonus(25);
					act2QueryIndex++;
					if (act2QueryIndex >= def->queryCount)
					{
						levelWon = true;
						statusMessage = "All loot stashed in the BST! Level 2.2 cleared!";
					}
					else
					{
						setupAct2Wave(act2QueryIndex);
					}
					notifyTreeMutated();
				}
				else
				{
					statusMessage = "Visited room [" + to_string(clicked->key) + "]. Select the next room for incoming key [" + to_string(act2TargetKey) + "].";
				}
				return true;
			}
			scoreSystem.applyWrongClickPenalty();
			statusMessage = "Wrong insert branch (+1 Alarm)! Navigate from root to the leaf slot for " + to_string(act2TargetKey) + ".";
			if (scoreSystem.isAlarmFull())
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! Too many wrong insert branches.";
			}
			return false;
		}
		else if (def->mode == LEVEL_MODE_BST_DELETE)
		{
			statusMessage = "Pick the deletion case (Leaf / One Child / Two Children) in the Operation Panel for key [" + to_string(act2TargetKey) + "].";
			return true;
		}
		else if (def->mode == LEVEL_MODE_BST_RANGE)
		{
			if (isAct2NodeSkipped(nodeId))
			{
				scoreSystem.applyWrongClickPenalty();
				statusMessage = "Pruned subtree (+1 Alarm)! Room [" + to_string(clicked->key) + "] is outside [" +
					to_string(act2RangeLo) + ", " + to_string(act2RangeHi) + "] — skip greyed subtrees!";
				if (scoreSystem.isAlarmFull())
				{
					levelFailed = true;
					statusMessage = "ALARM FULL! Entered too many pruned subtrees.";
				}
				return false;
			}
			for (int i = 0; i < act1TotalSteps; i++)
			{
				if (act1ExpectedIds[i] == nodeId)
				{
					if (act1Tagged[i])
					{
						statusMessage = "Room [" + to_string(clicked->key) + "] already raided!";
						return true;
					}
					act1Tagged[i] = true;
					act1Step++;
					scoreSystem.addSteps(1);
					scoreSystem.addBonus(20);
					activeBST->recordVisit(nodeId);
					if (scoreSystem.isAlarmFull())
					{
						levelFailed = true;
						statusMessage = "ALARM FULL! Range raid cut short.";
						return true;
					}
					if (act1Step >= act1TotalSteps)
					{
						scoreSystem.addBonus(act2SkippedCount * 15);
						levelWon = true;
						statusMessage = "Range [" + to_string(act2RangeLo) + ", " + to_string(act2RangeHi) +
							"] raided! Pruned " + to_string(act2SkippedCount) + " skipped nodes for bonus!";
					}
					else
					{
						statusMessage = "Raided [" + to_string(clicked->key) + "] (" +
							to_string(act1Step) + "/" + to_string(act1TotalSteps) + " in range).";
					}
					return true;
				}
			}
			scoreSystem.applyWrongClickPenalty();
			statusMessage = "Room [" + to_string(clicked->key) + "] is outside [" +
				to_string(act2RangeLo) + ", " + to_string(act2RangeHi) + "] (+1 Alarm)!";
			if (scoreSystem.isAlarmFull())
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! Too many out-of-range clicks.";
			}
			return false;
		}
		return true;
	}

	AVLNode* clicked = activeTree->findNodeById(nodeId);
	if (clicked == nullptr)
	{
		return false;
	}

	if (def->mode == LEVEL_MODE_BADGES)
	{
		for (int i = 0; i < unbalancedTotal; i++)
		{
			if (unbalancedNodeIds[i] == nodeId)
			{
				if (unbalancedFound[i])
				{
					statusMessage = "Room " + to_string(clicked->key) + " was already tagged!";
					return true;
				}
				unbalancedFound[i] = true;
				unbalancedFoundCount++;
				scoreSystem.addSteps(1);
				scoreSystem.addBonus(20);
				statusMessage = "Correct! Room " + to_string(clicked->key) + " has violation BF = " +
					to_string(activeTree->balanceFactor(clicked)) + " (" +
					to_string(unbalancedFoundCount) + "/" + to_string(unbalancedTotal) + " found).";

				if (scoreSystem.isAlarmFull())
				{
					levelFailed = true;
					statusMessage = "ALARM FULL! Guards locked down the wing.";
				}
				else if (unbalancedFoundCount >= unbalancedTotal)
				{
					levelWon = true;
					statusMessage = "All unbalanced rooms identified! Wing 3.1 cleared!";
				}
				return true;
			}
		}

		// Clicked a balanced room -> penalty!
		scoreSystem.applyWrongClickPenalty();
		statusMessage = "Penalty (+1 Alarm)! Room " + to_string(clicked->key) + " is balanced (BF = " +
			to_string(activeTree->balanceFactor(clicked)) + ").";
		if (scoreSystem.isAlarmFull())
		{
			levelFailed = true;
			statusMessage = "ALARM FULL! Too many wrong badge clicks.";
		}
		return false;
	}
	else if (def->mode == LEVEL_MODE_BOSS_OS)
	{
		if (bossPathStep < bossPathLength && bossPathNodeIds[bossPathStep] == nodeId)
		{
			scoreSystem.addSteps(1);
			activeTree->recordVisit(nodeId);
			bossPathStep++;
			if (scoreSystem.isAlarmFull())
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! The Boss caught you before you escaped.";
				return true;
			}
			if (bossPathStep >= bossPathLength)
			{
				scoreSystem.addBonus(50);
				currentSubIndex++;
				if (currentSubIndex >= def->queryCount)
				{
					levelWon = true;
					statusMessage = "BOSS DEFEATED! All k-th most valuable treasures stolen in O(log n)!";
				}
				else
				{
					// Boss modifies vault between rounds and validates subtree sizes after rotations!
					pushUndoState();
					notifyTreeWillMutate();
					if (currentSubIndex == 1)
					{
						activeTree->insert(15);
						activeTree->insert(85);
					}
					else if (currentSubIndex == 2)
					{
						activeTree->remove(30);
					}
					bossSizeCheckPassed = activeTree->validateSizes() && activeTree->isValid();
					setupBossQuery(currentSubIndex);
					if (!bossSizeCheckPassed)
					{
						statusMessage = "[SIZE INVARIANT WARNING] " + statusMessage;
					}
					notifyTreeMutated();
				}
			}
			else
			{
				statusMessage = "Entered room [" + to_string(clicked->key) + "] (left size = " +
					to_string(activeTree->getSize(clicked->leftAVL())) + "). Choose the next branch on the O(log n) path.";
			}
			return true;
		}
		else
		{
			scoreSystem.applyWrongClickPenalty();
			statusMessage = "Wrong room! Use left->size + 1 vs target index (" +
				to_string(currentTargetSmallestIndex) + ") to follow the O(log n) path.";
			if (scoreSystem.isAlarmFull())
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! Failed the Boss Order-Statistic Heist.";
			}
			return false;
		}
	}

	return true;
}

bool LevelManager::handleManualRotation(int pivotId, bool rotateLeftDir)
{
	if (levelWon || levelFailed || stageWaitingAdvance)
	{
		return false;
	}

	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr)
	{
		return false;
	}

	if (isAct1Mode(def->mode) || isAct2Mode(def->mode) || isHeapMode(def->mode))
	{
		return false;
	}

	duplicateRejected = false;

	AVLNode* pivot = activeTree->findNodeById(pivotId);
	if (pivot == nullptr)
	{
		return false;
	}

	if (def->mode == LEVEL_MODE_SINGLE_ROT)
	{
		AVLNode* expectedPivot = findLowestUnbalanced(activeTree->getRoot());
		if (expectedPivot == nullptr)
		{
			return false;
		}
		int bf = activeTree->balanceFactor(expectedPivot);
		bool expectedLeftDir = (bf < -1); // RR needs Rotate Left; LL needs Rotate Right

		if (pivotId != expectedPivot->id || rotateLeftDir != expectedLeftDir)
		{
			scoreSystem.applyWrongRotationPenalty();
			statusMessage = "Wrong rotation choice (+2 Alarm, -50 pts)! Pivot is room " +
				to_string(expectedPivot->key) + " and needs Rotate " + (expectedLeftDir ? "Left (RR)." : "Right (LL).");
			if (scoreSystem.isAlarmFull())
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! Too many wrong rotation attempts.";
			}
			return false;
		}

		pushUndoState();
		notifyTreeWillMutate();
		activeTree->resetStepCount();
		activeTree->rotateAtNode(expectedPivot->id, rotateLeftDir);
		scoreSystem.addSteps(1);
		scoreSystem.addBonus(30);

		if (scoreSystem.isAlarmFull())
		{
			levelFailed = true;
			statusMessage = "ALARM FULL! Guards locked down the vault wing.";
		}
		else if (activeTree->isBalanced() && activeTree->isValid())
		{
			if (currentStage + 1 < def->stageCount)
			{
				stageWaitingAdvance = true;
				stageAdvanceTimer = 1.65f;
				statusMessage = "ROTATION COMPLETE! Vault Balanced! Next stage in 1.5s...";
			}
			else
			{
				levelWon = true;
				statusMessage = "All LL and RR single rotations mastered! Level 3.2 Complete!";
			}
		}
		notifyTreeMutated();
		return true;
	}
	else if (def->mode == LEVEL_MODE_DOUBLE_ROT)
	{
		if (doubleRotStep == 0)
		{
			scoreSystem.applyWrongRotationPenalty();
			statusMessage = "STEP 1 FIRST: Click [Identify LR] or [Identify RL] on the operation panel (+2 Alarm)!";
			if (scoreSystem.isAlarmFull())
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! Identify LR/RL before rotating.";
			}
			return false;
		}
		else if (doubleRotStep == 1)
		{
			AVLNode* p1 = activeTree->findNodeById(firstRotPivotId);
			if (pivotId != firstRotPivotId || rotateLeftDir != firstRotLeft)
			{
				scoreSystem.applyWrongRotationPenalty();
				statusMessage = "Wrong 1st rotation (+2 Alarm, -50 pts)! Select room " +
					(p1 != nullptr ? to_string(p1->key) : "?") + " and click Rotate " +
					string(firstRotLeft ? "Left" : "Right") + ".";
				if (scoreSystem.isAlarmFull())
				{
					levelFailed = true;
					statusMessage = "ALARM FULL! Too many wrong rotation attempts.";
				}
				return false;
			}

			pushUndoState();
			notifyTreeWillMutate();
			activeTree->rotateAtNode(firstRotPivotId, rotateLeftDir);
			scoreSystem.addSteps(1);
			doubleRotStep = 2;
			AVLNode* p2 = activeTree->findNodeById(secondRotPivotId);
			statusMessage = "1st rotation complete! Step 3: Select room " +
				(p2 != nullptr ? to_string(p2->key) : "?") + " and click Rotate " +
				string(secondRotLeft ? "Left" : "Right") + ".";
			if (scoreSystem.isAlarmFull())
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! Guards locked down the vault wing.";
			}
			notifyTreeMutated();
			return true;
		}
		else if (doubleRotStep == 2)
		{
			AVLNode* p2 = activeTree->findNodeById(secondRotPivotId);
			if (pivotId != secondRotPivotId || rotateLeftDir != secondRotLeft)
			{
				scoreSystem.applyWrongRotationPenalty();
				statusMessage = "Wrong 2nd rotation (+2 Alarm, -50 pts)! Select room " +
					(p2 != nullptr ? to_string(p2->key) : "?") + " and click Rotate " +
					string(secondRotLeft ? "Left" : "Right") + ".";
				if (scoreSystem.isAlarmFull())
				{
					levelFailed = true;
					statusMessage = "ALARM FULL! Too many wrong rotation attempts.";
				}
				return false;
			}

			pushUndoState();
			notifyTreeWillMutate();
			activeTree->rotateAtNode(secondRotPivotId, rotateLeftDir);
			scoreSystem.addSteps(1);
			scoreSystem.addBonus(40);

			if (scoreSystem.isAlarmFull())
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! Guards locked down the vault wing.";
			}
			else if (activeTree->isBalanced() && activeTree->isValid())
			{
				if (currentStage + 1 < def->stageCount)
				{
					stageWaitingAdvance = true;
					stageAdvanceTimer = 1.65f;
					statusMessage = "DOUBLE ROTATION COMPLETE! Vault Balanced! Next stage in 1.5s...";
				}
				else
				{
					levelWon = true;
					statusMessage = "All LR and RL double rotations mastered! Level 3.3 Complete!";
				}
			}
			notifyTreeMutated();
			return true;
		}
	}

	// General manual rotation in Endless / Sandbox
	pushUndoState();
	notifyTreeWillMutate();
	bool ok = activeTree->rotateAtNode(pivotId, rotateLeftDir);
	if (ok)
	{
		statusMessage = "Rotated " + string(rotateLeftDir ? "Left" : "Right") + " at node " + to_string(pivot->key) + ".";
		if (def->mode == LEVEL_MODE_ENDLESS)
		{
			if (!activeTree->isValid())
			{
				levelFailed = true;
				saveEndlessRunToLeaderboard();
				statusMessage = "ENDLESS RUN ENDED! Manual rotation broke AVL balance. Score saved!";
			}
			else
			{
				computePredictionForNextKey();
			}
		}
	}
	notifyTreeMutated();
	return ok;
}

bool LevelManager::handleCaseIdentification(int rotationCaseCode)
{
	if (levelWon || levelFailed || stageWaitingAdvance)
	{
		return false;
	}
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || def->mode != LEVEL_MODE_DOUBLE_ROT)
	{
		return false;
	}

	if (doubleRotStep != 0)
	{
		statusMessage = "Case already identified! Now perform the rotations on the tree.";
		return true;
	}

	if (rotationCaseCode == expectedDoubleCase)
	{
		doubleRotStep = 1;
		scoreSystem.addBonus(20);
		AVLNode* p1 = activeTree->findNodeById(firstRotPivotId);
		statusMessage = "Correct (" + activeTree->rotationName(expectedDoubleCase) +
			")! Step 2: Rotate " + string(firstRotLeft ? "Left" : "Right") +
			" at child room " + (p1 != nullptr ? to_string(p1->key) : "?");
		return true;
	}
	else
	{
		scoreSystem.applyWrongRotationPenalty();
		statusMessage = "Wrong case (+2 Alarm, -50 pts)! Check the signs of pivot BF and child BF.";
		if (scoreSystem.isAlarmFull())
		{
			levelFailed = true;
			statusMessage = "ALARM FULL! Too many wrong case identifications.";
		}
		return false;
	}
}

static bool avlContainsNoLog(const AVLNode* root, int key)
{
	const AVLNode* cur = root;
	while (cur != nullptr)
	{
		if (cur->key == key) return true;
		cur = (key < cur->key) ? cur->leftAVL() : cur->rightAVL();
	}
	return false;
}

static int avlKthKeyNoLog(const AVLNode* root, int k)
{
	const AVLNode* cur = root;
	int rem = k;
	while (cur != nullptr)
	{
		int leftSz = (cur->leftAVL() != nullptr) ? cur->leftAVL()->size : 0;
		if (rem == leftSz + 1) return cur->key;
		if (rem <= leftSz)
		{
			cur = cur->leftAVL();
		}
		else
		{
			rem -= (leftSz + 1);
			cur = cur->rightAVL();
		}
	}
	return 50;
}

bool LevelManager::executeEndlessOperation(int predictedRotationCode, bool timedOut)
{
	int actualExpected = expectedPredictionRot;
	duplicateRejected = false;
	notifyTreeWillMutate();
	activeTree->resetStepCount();
	bool endlessDeleteMissing = false;
	if (endlessNextIsDelete)
	{
		bool removed = activeTree->remove(endlessNextKey);
		if (!removed)
		{
			endlessDeleteMissing = true;
			cerr << "[LevelManager] Warning: Endless delete key " << endlessNextKey << " was not found." << endl;
		}
	}
	else
	{
		if (!activeTree->insert(endlessNextKey))
		{
			duplicateRejected = true;
			lastRejectedKey = endlessNextKey;
		}
	}

	endlessOpsCompleted++;
	endlessOpTimer = 0.0f;
	if (endlessOpInterval > 1.4f && endlessOpsCompleted % 3 == 0)
	{
		endlessOpInterval -= 0.25f;
	}

	bool correct = (!timedOut && predictedRotationCode == actualExpected);
	if (timedOut)
	{
		scoreSystem.addSteps(1);
		statusMessage = "TIME EXPIRED (+1 Alarm)! Auto-executed op #" + to_string(endlessOpsCompleted) +
			" (" + activeTree->rotationName(actualExpected) + "). ";
	}
	else if (endlessDeleteMissing)
	{
		statusMessage = "Key " + to_string(endlessNextKey) + " not found; nothing removed. ";
	}
	else if (correct)
	{
		scoreSystem.addBonus(35);
		statusMessage = "SURVIVAL OP #" + to_string(endlessOpsCompleted) + " (" +
			activeTree->rotationName(actualExpected) + ") PREDICTED! ";
	}
	else
	{
		scoreSystem.applyWrongRotationPenalty();
		statusMessage = "MISSED PREDICTION (was " + activeTree->rotationName(actualExpected) +
			", +2 Alarm)! ";
	}

	if (!activeTree->isValid() || scoreSystem.isAlarmFull())
	{
		levelFailed = true;
		saveEndlessRunToLeaderboard();
		statusMessage = "ENDLESS RUN ENDED! Survived " + to_string(static_cast<int>(endlessElapsedSeconds)) +
			"s (" + to_string(endlessOpsCompleted) + " ops). Score saved to Leaderboard!";
		notifyTreeMutated();
		return false;
	}

	// Pick next endless operation without mutating logs or allocating snapshot buffers
	int treeSz = activeTree->getSize(activeTree->getRoot());
	endlessNextIsDelete = (treeSz > 6 && (rand() % 100) < 35);
	if (endlessNextIsDelete)
	{
		int pickIdx = (rand() % treeSz) + 1;
		endlessNextKey = avlKthKeyNoLog(activeTree->getRoot(), pickIdx);
	}
	else
	{
		int candidate = 5 + (rand() % 90);
		for (int attempt = 0; attempt < 16; attempt++)
		{
			if (!avlContainsNoLog(activeTree->getRoot(), candidate)) break;
			candidate = 5 + (rand() % 90);
		}
		endlessNextKey = candidate;
	}
	computePredictionForNextKey();
	statusMessage += string("Next: ") + (endlessNextIsDelete ? "DELETE " : "INSERT ") + to_string(endlessNextKey);
	notifyTreeMutated();
	return correct;
}

bool LevelManager::handleRotationPrediction(int predictedRotationCode)
{
	if (levelWon || levelFailed || stageWaitingAdvance)
	{
		return false;
	}
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr)
	{
		return false;
	}

	duplicateRejected = false;

	if (def->mode == LEVEL_MODE_PREDICT)
	{
		if (currentSubIndex >= def->stageKeyCounts[0])
		{
			return false;
		}

		int nextKey = getNextPredictionKey();
		int actualExpected = expectedPredictionRot;

		pushUndoState();
		notifyTreeWillMutate();
		activeTree->resetStepCount();
		bool inserted = activeTree->insert(nextKey);
		if (!inserted)
		{
			duplicateRejected = true;
			lastRejectedKey = nextKey;
		}
		scoreSystem.addSteps(activeTree->getStepCount());

		bool correct = (predictedRotationCode == actualExpected);
		if (correct)
		{
			scoreSystem.addBonus(25);
			statusMessage = "Correct prediction (" + activeTree->rotationName(actualExpected) +
				")! Inserted " + to_string(nextKey) + ".";
		}
		else
		{
			scoreSystem.applyWrongRotationPenalty();
			statusMessage = "Wrong prediction (+2 Alarm, -50 pts)! Actual rotation was " +
				activeTree->rotationName(actualExpected) + " on inserting " + to_string(nextKey) + ".";
		}

		currentSubIndex++;
		if (scoreSystem.isAlarmFull())
		{
			levelFailed = true;
			statusMessage = "ALARM FULL! Prediction heist failed.";
			notifyTreeMutated();
			return false;
		}

		if (currentSubIndex >= def->stageKeyCounts[0])
		{
			levelWon = true;
			statusMessage = "All vault insertions and rotations predicted! Level Complete!";
		}
		else
		{
			computePredictionForNextKey();
			statusMessage += " Next key: " + to_string(getNextPredictionKey());
		}
		notifyTreeMutated();
		return correct;
	}
	else if (def->mode == LEVEL_MODE_ENDLESS)
	{
		return executeEndlessOperation(predictedRotationCode, false);
	}

	return false;
}

bool LevelManager::handleBossKthAutoStep()
{
	if (levelWon || levelFailed || stageWaitingAdvance)
	{
		return false;
	}
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || def->mode != LEVEL_MODE_BOSS_OS)
	{
		return false;
	}
	if (bossPathStep < bossPathLength)
	{
		return handleNodeClick(bossPathNodeIds[bossPathStep]);
	}
	return false;
}

int LevelManager::executeBossRankQuery(int key)
{
	activeTree->resetStepCount();
	lastRankQueryResult = activeTree->rank(key);
	statusMessage = "Order-Statistic rank(" + to_string(key) + ") = " +
		to_string(lastRankQueryResult) + " keys <= " + to_string(key) + ".";
	return lastRankQueryResult;
}

int LevelManager::executeBossRangeQuery(int low, int high)
{
	activeTree->resetStepCount();
	lastRangeQueryResult = activeTree->countInRange(low, high);
	statusMessage = "Order-Statistic countInRange(" + to_string(low) + ", " + to_string(high) +
		") = " + to_string(lastRangeQueryResult) + " treasures.";
	return lastRangeQueryResult;
}

bool LevelManager::sandboxInsert(int key)
{
	pushUndoState();
	notifyTreeWillMutate();
	activeTree->resetStepCount();
	bool ok = activeTree->insert(key);
	if (!ok)
	{
		duplicateRejected = true;
		lastRejectedKey = key;
		statusMessage = "DUPLICATE REJECTED: Key " + to_string(key) + " already exists in the AVL tree!";
	}
	else
	{
		duplicateRejected = false;
		statusMessage = "Inserted key " + to_string(key) + " (Last rotation: " +
			activeTree->rotationName(activeTree->getLastRotation()) + ").";
	}
	notifyTreeMutated();
	return ok;
}

void LevelManager::sandboxRemove(int key)
{
	pushUndoState();
	notifyTreeWillMutate();
	activeTree->resetStepCount();
	bool removed = activeTree->remove(key);
	if (removed)
	{
		statusMessage = "Removed key " + to_string(key) + " (Last rotation: " +
			activeTree->rotationName(activeTree->getLastRotation()) + ").";
	}
	else
	{
		statusMessage = "Key " + to_string(key) + " not found; nothing removed.";
	}
	notifyTreeMutated();
}

AVLNode* LevelManager::sandboxSearch(int key)
{
	activeTree->resetStepCount();
	AVLNode* found = activeTree->search(key);
	if (found != nullptr)
	{
		statusMessage = "Found key " + to_string(key) + " at node ID " + to_string(found->id) +
			" in " + to_string(activeTree->getStepCount()) + " steps.";
	}
	else
	{
		statusMessage = "Key " + to_string(key) + " not found (" + to_string(activeTree->getStepCount()) + " steps).";
	}
	return found;
}

AVLNode* LevelManager::sandboxKth(int k)
{
	activeTree->resetStepCount();
	AVLNode* found = activeTree->kth(k);
	if (found != nullptr)
	{
		statusMessage = "kth(" + to_string(k) + ") = key " + to_string(found->key) +
			" (found in " + to_string(activeTree->getStepCount()) + " steps).";
	}
	else
	{
		statusMessage = "kth(" + to_string(k) + ") is out of range (1.." +
			to_string(activeTree->getSize(activeTree->getRoot())) + ").";
	}
	return found;
}

int LevelManager::sandboxRank(int key)
{
	activeTree->resetStepCount();
	int r = activeTree->rank(key);
	statusMessage = "rank(" + to_string(key) + ") = " + to_string(r) +
		" keys <= " + to_string(key) + ".";
	return r;
}

void LevelManager::updateEndless(float dt)
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || def->mode != LEVEL_MODE_ENDLESS || levelFailed || levelWon)
	{
		return;
	}

	endlessElapsedSeconds += dt;
	endlessOpTimer += dt;
	if (endlessOpTimer >= endlessOpInterval)
	{
		// Timer expired without player prediction -> auto-execute with +1 alarm step (no prediction bonus)
		endlessOpTimer = 0.0f;
		executeEndlessOperation(NONE, true);
	}
}

bool LevelManager::updateStageTransition(float dt)
{
	if (!stageWaitingAdvance)
	{
		return false;
	}
	stageAdvanceTimer -= dt;
	if (stageAdvanceTimer <= 0.0f)
	{
		stageWaitingAdvance = false;
		const LevelDefinition* def = getCurrentLevelDef();
		if (def != nullptr && currentStage + 1 < def->stageCount)
		{
			setupStage(currentStage + 1);
			return true;
		}
	}
	return false;
}

int LevelManager::getRecommendedPivotId()
{
	return getExpectedPivotId();
}

int LevelManager::getExpectedPivotId() const
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr)
	{
		return 0;
	}
	if (def->mode == LEVEL_MODE_SINGLE_ROT)
	{
		AVLNode* p = findLowestUnbalanced(activeTree->getRoot());
		return p != nullptr ? p->id : 0;
	}
	else if (def->mode == LEVEL_MODE_DOUBLE_ROT)
	{
		if (doubleRotStep == 0) return 0;
		if (doubleRotStep == 1) return firstRotPivotId;
		if (doubleRotStep == 2) return secondRotPivotId;
		return 0;
	}
	else if (def->mode == LEVEL_MODE_BOSS_OS)
	{
		return getBossNextExpectedNodeId();
	}
	else if (def->mode == LEVEL_MODE_TRAVERSAL && act1Step < act1TotalSteps)
	{
		return act1ExpectedIds[act1Step];
	}
	else if (def->mode == LEVEL_MODE_HEIGHT_DIAMETER && !act1HeightsDone)
	{
		for (int i = 0; i < act1TotalSteps; i++)
		{
			if (!act1Tagged[i]) return act1ExpectedIds[i];
		}
		return 0;
	}
	else if (def->mode == LEVEL_MODE_LCA_PATH)
	{
		if (!act1LCAFound) return act1ExpectedLCAId;
		if (act1Step < act1TotalSteps)
			return act1UsingReversePath ? act1ReverseIds[act1Step] : act1ExpectedIds[act1Step];
	}
	else if ((def->mode == LEVEL_MODE_BST_SEARCH || def->mode == LEVEL_MODE_BST_INSERT || def->mode == LEVEL_MODE_BST_BOSS) &&
		act2PathStep < act2PathLength)
	{
		return act2PathNodeIds[act2PathStep];
	}
	else if (def->mode == LEVEL_MODE_BST_RANGE)
	{
		for (int i = 0; i < act1TotalSteps; i++)
		{
			if (!act1Tagged[i]) return act1ExpectedIds[i];
		}
		return 0;
	}
	else if (def->mode == LEVEL_MODE_BST_DELETE && activeBST != nullptr)
	{
		TreeNode* cur = activeBST->getRoot();
		while (cur != nullptr)
		{
			if (cur->key == act2TargetKey) return cur->id;
			cur = (act2TargetKey < cur->key) ? cur->left : cur->right;
		}
		return 0;
	}
	return 0;
}

bool LevelManager::isStageWaitingAdvance() const
{
	return stageWaitingAdvance;
}

int LevelManager::calculateEndlessScore() const
{
	int sec = static_cast<int>(endlessElapsedSeconds);
	return sec * 15 + endlessOpsCompleted * 25;
}

void LevelManager::saveEndlessRunToLeaderboard()
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || def->mode != LEVEL_MODE_ENDLESS || endlessRunSaved)
	{
		return;
	}
	int sec = static_cast<int>(endlessElapsedSeconds);
	int finalScore = calculateEndlessScore();
	if (sec > 0 || endlessOpsCompleted > 0)
	{
		scoreSystem.addLeaderboardEntry("AGENT_AVL", sec, endlessOpsCompleted, finalScore, def->seed);
		scoreSystem.saveLeaderboard("leaderboard.txt");
		endlessRunSaved = true;
	}
}

AVLTree* LevelManager::getTree()
{
	return activeTree;
}

const AVLTree* LevelManager::getTree() const
{
	return activeTree;
}

ScoreSystem& LevelManager::getScoreSystem()
{
	return scoreSystem;
}

const ScoreSystem& LevelManager::getScoreSystem() const
{
	return scoreSystem;
}

SaveManager& LevelManager::getSaveManager()
{
	return saveManager;
}

bool LevelManager::isLevelWon() const
{
	return levelWon;
}

bool LevelManager::isLevelFailed() const
{
	return levelFailed;
}

bool LevelManager::wasDuplicateRejected() const
{
	return duplicateRejected;
}

void LevelManager::clearDuplicateFlag()
{
	duplicateRejected = false;
}

int LevelManager::getLastRejectedKey() const
{
	return lastRejectedKey;
}

string LevelManager::getStatusMessage() const
{
	return statusMessage;
}

void LevelManager::setStatusMessage(const string& msg)
{
	statusMessage = msg;
}

int LevelManager::getCurrentStage() const
{
	return currentStage;
}

int LevelManager::getTotalStages() const
{
	const LevelDefinition* def = getCurrentLevelDef();
	return def != nullptr ? def->stageCount : 1;
}

int LevelManager::getCurrentSubIndex() const
{
	return currentSubIndex;
}

int LevelManager::getDoubleRotStep() const
{
	return doubleRotStep;
}

int LevelManager::getExpectedDoubleCase() const
{
	return expectedDoubleCase;
}

int LevelManager::getNextPredictionKey() const
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr)
	{
		return 0;
	}
	if (def->mode == LEVEL_MODE_PREDICT && currentSubIndex < def->stageKeyCounts[0])
	{
		int seedOffset = (def->seed % 3);
		return def->stageKeys[0][currentSubIndex] + seedOffset;
	}
	return endlessNextKey;
}

int LevelManager::getExpectedPredictionRot() const
{
	return expectedPredictionRot;
}

bool LevelManager::isUnbalancedNodeFound(int nodeId) const
{
	for (int i = 0; i < unbalancedTotal; i++)
	{
		if (unbalancedNodeIds[i] == nodeId)
		{
			return unbalancedFound[i];
		}
	}
	return false;
}

int LevelManager::getUnbalancedFoundCount() const
{
	return unbalancedFoundCount;
}

int LevelManager::getUnbalancedTotal() const
{
	return unbalancedTotal;
}

int LevelManager::getCurrentKMostValuable() const
{
	return currentKMostValuable;
}

int LevelManager::getCurrentTargetSmallestIndex() const
{
	return currentTargetSmallestIndex;
}

int LevelManager::getCurrentTargetKey() const
{
	return currentTargetKey;
}

int LevelManager::getBossTotalSize() const
{
	return activeTree->getSize(activeTree->getRoot());
}

int LevelManager::getBossNextExpectedNodeKey() const
{
	int id = getBossNextExpectedNodeId();
	if (id == 0)
	{
		return 0;
	}
	AVLNode* n = activeTree->findNodeById(id);
	return n != nullptr ? n->key : 0;
}

bool LevelManager::isBossSizeCheckPassed() const
{
	return bossSizeCheckPassed;
}

int LevelManager::getBossNextExpectedNodeId() const
{
	if (bossPathStep >= 0 && bossPathStep < bossPathLength)
	{
		return bossPathNodeIds[bossPathStep];
	}
	return 0;
}

int LevelManager::getLastRankQueryResult() const
{
	return lastRankQueryResult;
}

int LevelManager::getLastRangeQueryResult() const
{
	return lastRangeQueryResult;
}

float LevelManager::getEndlessElapsedSeconds() const
{
	return endlessElapsedSeconds;
}

float LevelManager::getEndlessOpTimer() const
{
	return endlessOpTimer;
}

float LevelManager::getEndlessOpInterval() const
{
	return endlessOpInterval;
}

int LevelManager::getEndlessOpsCompleted() const
{
	return endlessOpsCompleted;
}

int LevelManager::getEndlessNextKey() const
{
	return endlessNextKey;
}

bool LevelManager::isEndlessNextDelete() const
{
	return endlessNextIsDelete;
}

// ---------------------------------------------------------------------------
// Act 4 — The Heap Fortress (Max Heap & Heap Sort) Gameplay Logic
// ---------------------------------------------------------------------------
bool LevelManager::isHeapMode(int mode) const
{
	return mode >= LEVEL_MODE_HEAP_BUILD && mode <= LEVEL_MODE_HEAP_BOSS;
}

bool LevelManager::isCurrentLevelHeap() const
{
	const LevelDefinition* def = getCurrentLevelDef();
	return def != nullptr && isHeapMode(def->mode);
}

MaxHeap* LevelManager::getHeap()
{
	return activeHeap;
}

const MaxHeap* LevelManager::getHeap() const
{
	return activeHeap;
}

int LevelManager::getHeapSelectedIndex() const
{
	return heapSelectedIndex;
}

void LevelManager::setHeapSelectedIndex(int idx)
{
	if (idx < 0 || idx >= activeHeap->getHeapSize())
	{
		heapSelectedIndex = -1;
	}
	else
	{
		heapSelectedIndex = idx;
	}
}

int LevelManager::getHeapExtractedCount() const
{
	return heapExtractedCount;
}

int LevelManager::getHeapTargetExtractions() const
{
	return heapTargetExtractions;
}

int LevelManager::getRecommendedHeapIndex() const
{
	if (activeHeap == nullptr)
	{
		return -1;
	}
	return activeHeap->findFirstViolation();
}

bool LevelManager::hasFinalVaultBadge() const
{
	return heapSortCompletedBadge;
}

string LevelManager::getSortedArrayString() const
{
	if (activeHeap == nullptr || activeHeap->getTotalSize() <= 0)
	{
		return "[]";
	}
	string out = "[";
	int n = activeHeap->getTotalSize();
	for (int i = 0; i < n; i++)
	{
		if (i > 0) out += ", ";
		out += to_string(activeHeap->getValueAt(i));
	}
	out += "]";
	return out;
}

string LevelManager::getSortedSliceString() const
{
	if (activeHeap == nullptr || activeHeap->getTotalSize() <= 0)
	{
		return "[]";
	}
	int start = activeHeap->getHeapSize();
	int n = activeHeap->getTotalSize();
	if (start < 0) start = 0;
	if (start >= n) return "[]";
	string out = "[";
	for (int i = start; i < n; i++)
	{
		if (i > start) out += ", ";
		out += to_string(activeHeap->getValueAt(i));
	}
	out += "]";
	return out;
}

void LevelManager::checkAct4Completion()
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || !isHeapMode(def->mode) || levelWon || levelFailed)
	{
		return;
	}

	if (scoreSystem.isAlarmFull())
	{
		levelFailed = true;
		statusMessage = "ALARM FULL! The Heap Fortress guards locked down the vault!";
		return;
	}

	if (def->mode == LEVEL_MODE_HEAP_BUILD || def->mode == LEVEL_MODE_HEAP_REPAIR)
	{
		if (activeHeap->isMaxHeap())
		{
			scoreSystem.addBonus(35);
			if (currentStage + 1 < def->stageCount)
			{
				stageWaitingAdvance = true;
				stageAdvanceTimer = 1.0f;
				statusMessage = "Stage " + to_string(currentStage + 1) + "/" + to_string(def->stageCount) +
					" Max Heap Valid! Preparing next vault chamber...";
			}
			else
			{
				levelWon = true;
				statusMessage = (def->mode == LEVEL_MODE_HEAP_BUILD)
					? "Vault Activated! Every parent >= its children!"
					: "Security Locks Repaired! Max Heap property restored!";
			}
			return;
		}
	}
	else if (def->mode == LEVEL_MODE_HEAP_EXTRACT || def->mode == LEVEL_MODE_HEAP_RACE)
	{
		if (heapExtractedCount >= heapTargetExtractions && activeHeap->isMaxHeap() && activeHeap->checkSortedRegion())
		{
			scoreSystem.addBonus(60);
			levelWon = true;
			statusMessage = "Extracted " + to_string(heapExtractedCount) +
				" treasures into the sorted region with valid Max Heap!";
			return;
		}
	}
	else if (def->mode == LEVEL_MODE_HEAP_BOSS)
	{
		// Auto-finalize the final remaining active element (index 0) without wiping the preceding extraction log
		if (activeHeap->getHeapSize() == 1 && activeHeap->checkSortedRegion())
		{
			activeHeap->finalizeLastSortedAppend();
			heapExtractedCount = activeHeap->getSortedCount();
		}
		if (activeHeap->getHeapSize() == 0 && activeHeap->isSortedAscending())
		{
			scoreSystem.addBonus(100);
			heapSortCompletedBadge = true;
			levelWon = true;
			statusMessage = "FINAL VAULT UNLOCKED! Array sorted ascending: " + getSortedArrayString();
			return;
		}
	}
}

bool LevelManager::handleHeapIndexClick(int index)
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelHeap())
	{
		return false;
	}

	if (index < 0 || index >= activeHeap->getTotalSize())
	{
		heapSelectedIndex = -1;
		return false;
	}

	if (index >= activeHeap->getHeapSize())
	{
		statusMessage = "Index [" + to_string(index) + "] is already locked in the SORTED REGION! Select inside Active Heap [0.." +
			to_string(activeHeap->getHeapSize() - 1) + "].";
		heapSelectedIndex = -1;
		return false;
	}

	// First click selects the node/cell
	if (heapSelectedIndex < 0 || heapSelectedIndex >= activeHeap->getHeapSize())
	{
		heapSelectedIndex = index;
		statusMessage = "Selected [" + to_string(index) + "] (val=" + to_string(activeHeap->getValueAt(index)) +
			"). Click its parent or child to swap, or press Heapify.";
		return true;
	}

	// Clicking the same index deselects it
	if (heapSelectedIndex == index)
	{
		heapSelectedIndex = -1;
		statusMessage = "Selection cleared.";
		return true;
	}

	// Second click attempts a parent-child swap
	int idxA = heapSelectedIndex;
	int idxB = index;
	heapSelectedIndex = -1;

	if (!activeHeap->isValidParentChildSwap(idxA, idxB))
	{
		scoreSystem.applyWrongClickPenalty();
		bool isPair = (activeHeap->leftChildIndex(idxA) == idxB || activeHeap->rightChildIndex(idxA) == idxB ||
			activeHeap->leftChildIndex(idxB) == idxA || activeHeap->rightChildIndex(idxB) == idxA);
		if (!isPair)
		{
			statusMessage = "INVALID SWAP (+1 Alarm): [" + to_string(idxA) + "] and [" + to_string(idxB) + "] are not a parent-child pair!";
		}
		else
		{
			int p = (idxA < idxB) ? idxA : idxB;
			int c = (idxA < idxB) ? idxB : idxA;
			if (activeHeap->getValueAt(c) <= activeHeap->getValueAt(p))
			{
				statusMessage = "INVALID SWAP (+1 Alarm): Parent [" + to_string(p) + "]=" +
					to_string(activeHeap->getValueAt(p)) + " is already >= child [" + to_string(c) + "]=" +
					to_string(activeHeap->getValueAt(c)) + "!";
			}
			else
			{
				statusMessage = "INVALID SWAP (+1 Alarm): Must swap parent [" + to_string(p) +
					"] with its LARGER child!";
			}
		}
		checkAct4Completion();
		return false;
	}

	pushUndoState();
	notifyTreeWillMutate();
	activeHeap->swapIndices(idxA, idxB, HEAP_SWAP_MANUAL);
	scoreSystem.addSteps(1);
	statusMessage = "Swapped [" + to_string(idxA) + "] <-> [" + to_string(idxB) + "]! " +
		(activeHeap->isMaxHeap() ? "Max Heap property holds!" : "Keep repairing remaining violations.");
	checkAct4Completion();
	notifyTreeMutated();
	return true;
}

bool LevelManager::handleHeapBuildAction()
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelHeap())
	{
		return false;
	}
	const LevelDefinition* def = getCurrentLevelDef();
	if (def->mode != LEVEL_MODE_HEAP_BUILD && def->mode != LEVEL_MODE_HEAP_RACE && def->mode != LEVEL_MODE_HEAP_BOSS)
	{
		statusMessage = "Build Max Heap is disabled in this level.";
		return false;
	}
	if (activeHeap->isMaxHeap())
	{
		statusMessage = "Active heap is already a valid Max Heap!";
		return false;
	}

	pushUndoState();
	notifyTreeWillMutate();
	int beforeSwaps = activeHeap->getSwapCount();
	activeHeap->buildMaxHeap();
	int swapsDone = activeHeap->getSwapCount() - beforeSwaps;
	if (swapsDone < 1) swapsDone = 1;
	scoreSystem.addSteps(swapsDone);
	heapSelectedIndex = -1;
	statusMessage = "Bottom-up Build Max Heap completed (" + to_string(swapsDone) + " swaps).";
	checkAct4Completion();
	notifyTreeMutated();
	return true;
}

bool LevelManager::handleHeapifyAction(int index)
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelHeap())
	{
		return false;
	}

	int targetIdx = index;
	if (targetIdx < 0 || targetIdx >= activeHeap->getHeapSize())
	{
		targetIdx = (heapSelectedIndex >= 0 && heapSelectedIndex < activeHeap->getHeapSize())
			? heapSelectedIndex
			: activeHeap->findFirstViolation();
	}

	if (targetIdx < 0 || targetIdx >= activeHeap->getHeapSize())
	{
		scoreSystem.applyWrongClickPenalty();
		statusMessage = "Unnecessary Heapify (+1 Alarm): Active heap already satisfies the Max Heap property!";
		checkAct4Completion();
		return false;
	}

	// Check if target can sift down (parent < child) or sift up (child > parent)
	bool canDown = activeHeap->hasViolationAt(targetIdx);
	int parentIdx = activeHeap->parentIndex(targetIdx);
	bool canUp = (parentIdx >= 0 && activeHeap->getValueAt(targetIdx) > activeHeap->getValueAt(parentIdx));

	if (!canDown && !canUp)
	{
		scoreSystem.applyWrongClickPenalty();
		statusMessage = "Invalid Heapify (+1 Alarm): Node [" + to_string(targetIdx) +
			"] has no parent-child violation!";
		checkAct4Completion();
		return false;
	}

	pushUndoState();
	notifyTreeWillMutate();
	int beforeSwaps = activeHeap->getSwapCount();
	if (canDown)
	{
		activeHeap->heapify(targetIdx);
	}
	else
	{
		activeHeap->siftUpWithEvents(targetIdx);
	}
	int swapsDone = activeHeap->getSwapCount() - beforeSwaps;
	if (swapsDone < 1) swapsDone = 1;
	scoreSystem.addSteps(swapsDone);
	heapSelectedIndex = -1;
	statusMessage = string(canDown ? "Sift-Down Heapify" : "Sift-Up Repair") + " at [" +
		to_string(targetIdx) + "] (" + to_string(swapsDone) + " swap" + (swapsDone == 1 ? "" : "s") + ").";
	checkAct4Completion();
	notifyTreeMutated();
	return true;
}

bool LevelManager::handleHeapExtractMaxAction()
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelHeap())
	{
		return false;
	}
	const LevelDefinition* def = getCurrentLevelDef();
	if (def->mode != LEVEL_MODE_HEAP_EXTRACT && def->mode != LEVEL_MODE_HEAP_RACE && def->mode != LEVEL_MODE_HEAP_BOSS)
	{
		statusMessage = "Extract Max is disabled in this level.";
		return false;
	}

	if (!activeHeap->canExtractMax())
	{
		scoreSystem.applyWrongClickPenalty();
		statusMessage = (activeHeap->getHeapSize() <= 0)
			? "INVALID EXTRACTION (+1 Alarm): Active heap is empty!"
			: "INVALID EXTRACTION (+1 Alarm): Restore the Max Heap property before extracting the root!";
		checkAct4Completion();
		return false;
	}

	pushUndoState();
	notifyTreeWillMutate();
	int extracted = 0;
	if (activeHeap->extractMaxSwapOnly(extracted))
	{
		heapExtractedCount++;
		scoreSystem.addSteps(1);
		heapSelectedIndex = -1;
		statusMessage = "Extracted MAX = " + to_string(extracted) + " into Sorted Region (" +
			to_string(heapExtractedCount) + "/" + to_string(heapTargetExtractions) + "). " +
			(activeHeap->isMaxHeap() ? "Active heap valid!" : "Now sift-down root [0] to repair the active heap!");
		checkAct4Completion();
		notifyTreeMutated();
		return true;
	}
	notifyTreeMutated();
	return false;
}

bool LevelManager::handleHeapSortAction()
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelHeap())
	{
		return false;
	}
	const LevelDefinition* def = getCurrentLevelDef();
	if (def->mode != LEVEL_MODE_HEAP_RACE && def->mode != LEVEL_MODE_HEAP_BOSS)
	{
		statusMessage = "Heap Sort is only available in Levels 4.4 and 4.5.";
		return false;
	}

	pushUndoState();
	notifyTreeWillMutate();
	int beforeSteps = activeHeap->getStepCount();

	if (def->mode == LEVEL_MODE_HEAP_RACE)
	{
		// Execute one full extract + heapify iteration
		bool wasMaxHeap = activeHeap->isMaxHeap();
		bool stepped = activeHeap->heapSortStep();
		if (!stepped)
		{
			statusMessage = "No remaining active heap elements to step.";
			notifyTreeMutated();
			return false;
		}
		if (wasMaxHeap)
		{
			heapExtractedCount = activeHeap->getSortedCount();
		}
		int stepsDone = activeHeap->getStepCount() - beforeSteps;
		if (stepsDone < 1) stepsDone = 1;
		scoreSystem.addSteps(stepsDone);
		statusMessage = "Heap Sort Step completed (" + to_string(stepsDone) + " steps, " +
			to_string(heapExtractedCount) + "/" + to_string(heapTargetExtractions) + " extracted).";
	}
	else
	{
		// Level 4.5 Boss: complete full Heap Sort workflow in one animated log when fresh,
		// or finish remaining extraction steps cleanly when already partially sorted
		if (activeHeap->getSortedCount() == 0)
		{
			activeHeap->heapSort();
		}
		else
		{
			if (!activeHeap->isMaxHeap())
			{
				activeHeap->buildMaxHeap();
			}
			while (activeHeap->getHeapSize() > 1)
			{
				if (!activeHeap->heapSortStep()) break;
			}
			if (activeHeap->getHeapSize() == 1)
			{
				activeHeap->finalizeLastSortedAppend();
			}
		}
		heapExtractedCount = activeHeap->getSortedCount();
		int stepsDone = activeHeap->getStepCount() - beforeSteps;
		if (stepsDone < 1) stepsDone = 1;
		scoreSystem.addSteps(stepsDone);
	}

	heapSelectedIndex = -1;
	checkAct4Completion();
	notifyTreeMutated();
	return true;
}


// ---------------------------------------------------------------------------
// Act 1 (General Binary Tree) & Act 2 (Plain BST) Gameplay Logic
// ---------------------------------------------------------------------------

static TreeNode* findBstKeyNoLog(TreeNode* root, int key)
{
	TreeNode* cur = root;
	while (cur != nullptr)
	{
		if (cur->key == key) return cur;
		cur = (key < cur->key) ? cur->left : cur->right;
	}
	return nullptr;
}

static TreeNode* findAnyKeyNoLog(TreeNode* node, int key)
{
	if (node == nullptr) return nullptr;
	if (node->key == key) return node;
	TreeNode* l = findAnyKeyNoLog(node->left, key);
	if (l != nullptr) return l;
	return findAnyKeyNoLog(node->right, key);
}

static string formatKeyListFromIds(BinaryTree* bt, const Nodearray& ids)
{
	string out = "[";
	for (int i = 0; i < ids.getsize(); i++)
	{
		TreeNode* n = bt->findNodeById(ids.getid(i));
		if (i > 0) out += ", ";
		out += (n != nullptr) ? to_string(n->key) : "?";
	}
	out += "]";
	return out;
}

bool LevelManager::isAct1Mode(int mode) const
{
	return mode >= LEVEL_MODE_TRAVERSAL && mode <= LEVEL_MODE_MIRROR;
}

bool LevelManager::isAct2Mode(int mode) const
{
	return mode >= LEVEL_MODE_BST_SEARCH && mode <= LEVEL_MODE_BST_BOSS;
}

bool LevelManager::isCurrentLevelAct1() const
{
	const LevelDefinition* def = getCurrentLevelDef();
	return def != nullptr && isAct1Mode(def->mode);
}

bool LevelManager::isCurrentLevelAct2() const
{
	const LevelDefinition* def = getCurrentLevelDef();
	return def != nullptr && isAct2Mode(def->mode);
}

BinaryTree* LevelManager::getBinaryTree()
{
	return activeBinaryTree;
}

const BinaryTree* LevelManager::getBinaryTree() const
{
	return activeBinaryTree;
}

BST* LevelManager::getBST()
{
	return activeBST;
}

const BST* LevelManager::getBST() const
{
	return activeBST;
}

EventLog& LevelManager::getActiveTreeLog()
{
	if (isCurrentLevelAct1()) return activeBinaryTree->getEventLog();
	if (isCurrentLevelAct2()) return activeBST->getEventLog();
	return activeTree->getEventLog();
}

const EventLog& LevelManager::getActiveTreeLog() const
{
	if (isCurrentLevelAct1()) return activeBinaryTree->getEventLog();
	if (isCurrentLevelAct2()) return activeBST->getEventLog();
	return activeTree->getEventLog();
}

void LevelManager::buildAct1TreeFromKeys(BinaryTree* bt, const int* keys, int count)
{
	bt->clear();
	if (count <= 0 || keys == nullptr) return;
	TreeNode* nodes[MAX_STAGE_KEYS];
	int n = (count > MAX_STAGE_KEYS) ? MAX_STAGE_KEYS : count;
	for (int i = 0; i < n; i++)
	{
		nodes[i] = new TreeNode(bt->getNextId(), keys[i]);
	}
	for (int i = 0; i < n; i++)
	{
		int l = 2 * i + 1;
		int r = 2 * i + 2;
		if (l < n) { nodes[i]->left = nodes[l]; nodes[l]->parent = nodes[i]; }
		if (r < n) { nodes[i]->right = nodes[r]; nodes[r]->parent = nodes[i]; }
	}
	bt->setRoot(nodes[0]);
}

void LevelManager::collectSubtreeIds(TreeNode* node, int* outIds, int& outCount, int maxCount) const
{
	if (node == nullptr || outCount >= maxCount) return;
	outIds[outCount++] = node->id;
	collectSubtreeIds(node->left, outIds, outCount, maxCount);
	collectSubtreeIds(node->right, outIds, outCount, maxCount);
}

void LevelManager::computeAct2RangeInfo(TreeNode* node)
{
	if (node == nullptr) return;
	if (node->key > act2RangeLo)
	{
		computeAct2RangeInfo(node->left);
	}
	else if (node->left != nullptr)
	{
		collectSubtreeIds(node->left, act2SkippedIds, act2SkippedCount, MAX_BADGE_TARGETS);
	}

	if (node->key >= act2RangeLo && node->key <= act2RangeHi)
	{
		if (act1TotalSteps < MAX_BADGE_TARGETS)
		{
			act1ExpectedIds[act1TotalSteps] = node->id;
			act1Tagged[act1TotalSteps] = false;
			act1TotalSteps++;
		}
	}

	if (node->key < act2RangeHi)
	{
		computeAct2RangeInfo(node->right);
	}
	else if (node->right != nullptr)
	{
		collectSubtreeIds(node->right, act2SkippedIds, act2SkippedCount, MAX_BADGE_TARGETS);
	}
}

void LevelManager::setupAct1Stage(int stageIdx)
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr) return;

	int s = stageIdx;
	if (s < 0 || s >= def->stageCount) s = 0;

	act1TotalSteps = 0;
	act1Step = 0;
	act1TraversalType = 0;
	act1TargetA = 0;
	act1TargetB = 0;
	act1ExpectedLCAId = 0;
	act1LCAFound = false;
	act1UsingReversePath = false;
	act1HeightsDone = false;
	act1ExpectedDiameter = 0;
	act1SeqLine1 = "";
	act1SeqLine2 = "";
	act1OriginalKeyCount = 0;
	act1TokenCount = 0;
	for (int i = 0; i < MAX_BADGE_TARGETS; i++)
	{
		act1ExpectedIds[i] = 0;
		act1ReverseIds[i] = 0;
		act1Tagged[i] = false;
	}
	for (int i = 0; i < MAX_STAGE_KEYS; i++)
	{
		act1OriginalKeys[i] = 0;
		act1TokenKeys[i] = 0;
		act1TokenPlaced[i] = false;
	}

	int origN = def->stageKeyCounts[s];
	if (origN > MAX_STAGE_KEYS) origN = MAX_STAGE_KEYS;
	for (int i = 0; i < origN; i++)
	{
		act1OriginalKeys[i] = def->stageKeys[s][i];
	}
	act1OriginalKeyCount = origN;

	activeBinaryTree->clear();
	expectedBinaryTree->clear();
	activeBinaryTree->setEventRecording(false);
	expectedBinaryTree->setEventRecording(false);

	if (def->mode == LEVEL_MODE_TRAVERSAL)
	{
		buildAct1TreeFromKeys(activeBinaryTree, def->stageKeys[s], def->stageKeyCounts[s]);
		act1TraversalType = s % 4; // 0=Pre, 1=In, 2=Post, 3=Level
		Nodearray seq;
		if (act1TraversalType == 0) activeBinaryTree->getPreorder(seq, true);
		else if (act1TraversalType == 1) activeBinaryTree->getInorder(seq, true);
		else if (act1TraversalType == 2) activeBinaryTree->getPostorder(seq, true);
		else activeBinaryTree->getLevelorder(seq, false);

		act1TotalSteps = (seq.getsize() < MAX_BADGE_TARGETS) ? seq.getsize() : MAX_BADGE_TARGETS;
		for (int i = 0; i < act1TotalSteps; i++) act1ExpectedIds[i] = seq.getid(i);

		const char* tName = (act1TraversalType == 0) ? "PREORDER"
			: ((act1TraversalType == 1) ? "INORDER"
			: ((act1TraversalType == 2) ? "POSTORDER" : "LEVEL-ORDER"));
		statusMessage = "Stage " + to_string(s + 1) + "/" + to_string(def->stageCount) +
			" [" + string(tName) + "]: Click all " + to_string(act1TotalSteps) + " rooms in exact patrol order!";
	}
	else if (def->mode == LEVEL_MODE_RECONSTRUCT)
	{
		buildAct1TreeFromKeys(expectedBinaryTree, def->stageKeys[s], def->stageKeyCounts[s]);
		Nodearray preIds, inIds, postIds;
		expectedBinaryTree->getPreorder(preIds, true);
		expectedBinaryTree->getInorder(inIds, true);
		expectedBinaryTree->getPostorder(postIds, true);

		bool stageNeedsPre = (s % 2 == 0);
		const Nodearray& tokenSrc = stageNeedsPre ? preIds : postIds;
		act1TokenCount = (tokenSrc.getsize() < MAX_STAGE_KEYS) ? tokenSrc.getsize() : MAX_STAGE_KEYS;
		for (int i = 0; i < act1TokenCount; i++)
		{
			TreeNode* tn = expectedBinaryTree->findNodeById(tokenSrc.getid(i));
			act1TokenKeys[i] = (tn != nullptr) ? tn->key : 0;
			act1TokenPlaced[i] = false;
		}

		if (stageNeedsPre)
		{
			act1SeqLine1 = "PRE: " + formatKeyListFromIds(expectedBinaryTree, preIds);
			act1SeqLine2 = "IN:  " + formatKeyListFromIds(expectedBinaryTree, inIds);
			statusMessage = "Stage " + to_string(s + 1) + "/" + to_string(def->stageCount) +
				": Drag room tokens into tree slots or click [Build Pre+In]!";
		}
		else
		{
			act1SeqLine1 = "POST: " + formatKeyListFromIds(expectedBinaryTree, postIds);
			act1SeqLine2 = "IN:   " + formatKeyListFromIds(expectedBinaryTree, inIds);
			statusMessage = "Stage " + to_string(s + 1) + "/" + to_string(def->stageCount) +
				": Drag room tokens into tree slots or click [Build Post+In]!";
		}
	}
	else if (def->mode == LEVEL_MODE_HEIGHT_DIAMETER)
	{
		buildAct1TreeFromKeys(activeBinaryTree, def->stageKeys[s], def->stageKeyCounts[s]);
		Nodearray postSeq;
		activeBinaryTree->getPostorder(postSeq, true);
		act1TotalSteps = (postSeq.getsize() < MAX_BADGE_TARGETS) ? postSeq.getsize() : MAX_BADGE_TARGETS;
		for (int i = 0; i < act1TotalSteps; i++) act1ExpectedIds[i] = postSeq.getid(i);
		act1ExpectedDiameter = activeBinaryTree->getDiameter();
		statusMessage = "Click rooms bottom-up (leaves first!) to compute heights, then click [Report Diameter]!";
	}
	else if (def->mode == LEVEL_MODE_LCA_PATH)
	{
		buildAct1TreeFromKeys(activeBinaryTree, def->stageKeys[s], def->stageKeyCounts[s]);
		int keyA = (def->queryCount >= 2) ? def->queryK[0] : 20;
		int keyB = (def->queryCount >= 2) ? def->queryK[1] : 40;
		TreeNode* nodeA = findAnyKeyNoLog(activeBinaryTree->getRoot(), keyA);
		TreeNode* nodeB = findAnyKeyNoLog(activeBinaryTree->getRoot(), keyB);
		if (nodeA == nullptr && activeBinaryTree->getRoot() != nullptr)
		{
			nodeA = activeBinaryTree->getRoot();
			while (nodeA->left != nullptr) nodeA = nodeA->left;
		}
		if (nodeB == nullptr && activeBinaryTree->getRoot() != nullptr)
		{
			nodeB = activeBinaryTree->getRoot();
			while (nodeB->right != nullptr) nodeB = nodeB->right;
		}
		if (nodeA != nullptr && nodeB != nullptr)
		{
			keyA = nodeA->key;
			keyB = nodeB->key;
			act1TargetA = nodeA->id;
			act1TargetB = nodeB->id;
			TreeNode* lcaNode = activeBinaryTree->findLCAById(nodeA->id, nodeB->id);
			act1ExpectedLCAId = (lcaNode != nullptr) ? lcaNode->id : 0;

			// Build path from A -> LCA -> B and reverse B -> LCA -> A
			Nodearray pathA = activeBinaryTree->getPathTo(nodeA->id);
			Nodearray pathB = activeBinaryTree->getPathTo(nodeB->id);
			int lcaIdxA = 0;
			int lcaIdxB = 0;
			for (int i = 0; i < pathA.getsize(); i++) if (pathA.getid(i) == act1ExpectedLCAId) lcaIdxA = i;
			for (int i = 0; i < pathB.getsize(); i++) if (pathB.getid(i) == act1ExpectedLCAId) lcaIdxB = i;

			act1TotalSteps = 0;
			for (int i = pathA.getsize() - 1; i >= lcaIdxA && act1TotalSteps < MAX_BADGE_TARGETS; i--)
				act1ExpectedIds[act1TotalSteps++] = pathA.getid(i);
			for (int i = lcaIdxB + 1; i < pathB.getsize() && act1TotalSteps < MAX_BADGE_TARGETS; i++)
				act1ExpectedIds[act1TotalSteps++] = pathB.getid(i);

			for (int i = 0; i < act1TotalSteps; i++)
			{
				act1ReverseIds[i] = act1ExpectedIds[act1TotalSteps - 1 - i];
			}
		}
		statusMessage = "Step 1: Click the Lowest Common Ancestor (meeting room) of [" +
			to_string(keyA) + "] and [" + to_string(keyB) + "]!";
	}
	else if (def->mode == LEVEL_MODE_MIRROR)
	{
		buildAct1TreeFromKeys(activeBinaryTree, def->stageKeys[s], def->stageKeyCounts[s]);
		buildAct1TreeFromKeys(expectedBinaryTree, def->stageKeys[s], def->stageKeyCounts[s]);
		expectedBinaryTree->mirrorTree();
		statusMessage = "Click internal rooms to swap their left & right children until mirrored (or click Auto Mirror)!";
	}

	activeBinaryTree->setEventRecording(true);
	activeBinaryTree->getEventLog().clear();
	activeBinaryTree->resetStepCount();
}

void LevelManager::setupAct2Stage(int stageIdx)
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr) return;

	int s = stageIdx;
	if (s < 0 || s >= def->stageCount) s = 0;

	activeBST->clear();
	activeBST->setEventRecording(false);
	for (int i = 0; i < def->stageKeyCounts[s]; i++)
	{
		activeBST->insert(def->stageKeys[s][i]);
	}
	activeBST->setEventRecording(true);
	activeBST->getEventLog().clear();
	activeBST->resetStepCount();

	act2QueryIndex = 0;
	act1TotalSteps = 0;
	act1Step = 0;
	act2SkippedCount = 0;
	act2RangeRevealed = false;
	for (int i = 0; i < MAX_BADGE_TARGETS; i++)
	{
		act1ExpectedIds[i] = 0;
		act1ReverseIds[i] = 0;
		act1Tagged[i] = false;
		act2PathNodeIds[i] = 0;
		act2SkippedIds[i] = 0;
	}

	setupAct2Wave(0);
}

void LevelManager::setupAct2Wave(int queryIdx)
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr) return;

	act2PathLength = 0;
	act2PathStep = 0;

	if (def->mode == LEVEL_MODE_BST_SEARCH || def->mode == LEVEL_MODE_BST_BOSS)
	{
		act2TargetKey = (queryIdx < def->queryCount) ? def->queryK[queryIdx] : 70;
		TreeNode* cur = activeBST->getRoot();
		while (cur != nullptr && act2PathLength < MAX_BADGE_TARGETS)
		{
			act2PathNodeIds[act2PathLength++] = cur->id;
			if (cur->key == act2TargetKey) break;
			cur = (act2TargetKey < cur->key) ? cur->left : cur->right;
		}
		if (def->mode == LEVEL_MODE_BST_BOSS)
		{
			statusMessage = "BOSS CORRIDOR (height=" + to_string(activeBST->getHeight()) +
				"): Search down the degenerate chain for [" + to_string(act2TargetKey) + "]!";
		}
		else
		{
			statusMessage = "Wave " + to_string(queryIdx + 1) + "/" + to_string(def->queryCount) +
				": Search BST for key [" + to_string(act2TargetKey) + "] starting from the root!";
		}
	}
	else if (def->mode == LEVEL_MODE_BST_INSERT)
	{
		act2TargetKey = (queryIdx < def->queryCount) ? def->queryK[queryIdx] : 15;
		TreeNode* cur = activeBST->getRoot();
		while (cur != nullptr && act2PathLength < MAX_BADGE_TARGETS)
		{
			act2PathNodeIds[act2PathLength++] = cur->id;
			if (cur->key == act2TargetKey) break;
			cur = (act2TargetKey < cur->key) ? cur->left : cur->right;
		}
		statusMessage = "Stash " + to_string(queryIdx + 1) + "/" + to_string(def->queryCount) +
			": Incoming key [" + to_string(act2TargetKey) + "] — follow path to leaf slot (or Reject Duplicate)!";
	}
	else if (def->mode == LEVEL_MODE_BST_DELETE)
	{
		act2TargetKey = (queryIdx < def->queryCount) ? def->queryK[queryIdx] : 20;
		statusMessage = "Delete " + to_string(queryIdx + 1) + "/" + to_string(def->queryCount) +
			": Target [" + to_string(act2TargetKey) + "] — pick case (Leaf / 1 Child / 2 Children) in panel!";
	}
	else if (def->mode == LEVEL_MODE_BST_RANGE)
	{
		act2RangeLo = (def->queryCount >= 2) ? def->queryK[0] : 20;
		act2RangeHi = (def->queryCount >= 2) ? def->queryK[1] : 65;
		act1TotalSteps = 0;
		act1Step = 0;
		act2SkippedCount = 0;
		act2RangeRevealed = true;
		computeAct2RangeInfo(activeBST->getRoot());
		statusMessage = "Range Raid [" + to_string(act2RangeLo) + ", " + to_string(act2RangeHi) +
			"]: Click all " + to_string(act1TotalSteps) + " valid rooms; avoid " + to_string(act2SkippedCount) + " grey pruned rooms!";
	}
}

bool LevelManager::handleAct1AutoStep()
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelAct1()) return false;
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr) return false;

	if (def->mode == LEVEL_MODE_TRAVERSAL && act1Step < act1TotalSteps)
	{
		return handleNodeClick(act1ExpectedIds[act1Step]);
	}
	else if (def->mode == LEVEL_MODE_HEIGHT_DIAMETER)
	{
		if (act1HeightsDone) return handleAct1ReportDiameter();
		for (int i = 0; i < act1TotalSteps; i++)
		{
			if (!act1Tagged[i]) return handleNodeClick(act1ExpectedIds[i]);
		}
	}
	else if (def->mode == LEVEL_MODE_LCA_PATH)
	{
		if (!act1LCAFound) return handleNodeClick(act1ExpectedLCAId);
		if (act1Step < act1TotalSteps)
		{
			int nextId = act1UsingReversePath ? act1ReverseIds[act1Step] : act1ExpectedIds[act1Step];
			return handleNodeClick(nextId);
		}
	}
	else if (def->mode == LEVEL_MODE_MIRROR)
	{
		return handleAct1AutoMirror();
	}
	else if (def->mode == LEVEL_MODE_RECONSTRUCT)
	{
		return handleAct1Reconstruct((currentStage % 2) == 0);
	}
	return false;
}

bool LevelManager::handleAct1PreviewTraversal()
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelAct1()) return false;
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || def->mode != LEVEL_MODE_TRAVERSAL) return false;
	notifyTreeWillMutate();
	Nodearray seq;
	if (act1TraversalType == 0) activeBinaryTree->getPreorder(seq, true);
	else if (act1TraversalType == 1) activeBinaryTree->getInorder(seq, true);
	else if (act1TraversalType == 2) activeBinaryTree->getPostorder(seq, true);
	else activeBinaryTree->getLevelorder(seq, false);
	statusMessage = "Replaying traversal animation in Event Log (" + to_string(seq.getsize()) + " rooms).";
	notifyTreeMutated();
	return true;
}

bool LevelManager::handleAct1Reconstruct(bool usePreIn)
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelAct1()) return false;
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || def->mode != LEVEL_MODE_RECONSTRUCT) return false;

	bool stageNeedsPre = ((currentStage % 2) == 0);
	if (usePreIn != stageNeedsPre)
	{
		scoreSystem.applyWrongClickPenalty();
		statusMessage = stageNeedsPre
			? "Wrong blueprint (+1 Alarm)! This stage gives Preorder + Inorder — click [Build Pre+In]."
			: "Wrong blueprint (+1 Alarm)! This stage gives Postorder + Inorder — click [Build Post+In].";
		if (scoreSystem.isAlarmFull())
		{
			levelFailed = true;
			statusMessage = "ALARM FULL! Failed blueprint reconstruction.";
		}
		return false;
	}

	// Build key arrays from expectedBinaryTree
	Nodearray preIds, inIds, postIds;
	expectedBinaryTree->getPreorder(preIds, true);
	expectedBinaryTree->getInorder(inIds, true);
	expectedBinaryTree->getPostorder(postIds, true);

	Nodearray seq1Keys, inKeys;
	const Nodearray& src1 = usePreIn ? preIds : postIds;
	for (int i = 0; i < src1.getsize(); i++)
	{
		TreeNode* n = expectedBinaryTree->findNodeById(src1.getid(i));
		if (n != nullptr) seq1Keys.checksize(n->key);
	}
	for (int i = 0; i < inIds.getsize(); i++)
	{
		TreeNode* n = expectedBinaryTree->findNodeById(inIds.getid(i));
		if (n != nullptr) inKeys.checksize(n->key);
	}

	pushUndoState();
	notifyTreeWillMutate();
	bool ok = usePreIn
		? activeBinaryTree->buildFromPreIn(seq1Keys, inKeys)
		: activeBinaryTree->buildFromPostIn(seq1Keys, inKeys);
	scoreSystem.addSteps(2);

	if (ok)
	{
		for (int i = 0; i < act1TokenCount; i++) act1TokenPlaced[i] = true;
	}

	if (scoreSystem.isAlarmFull())
	{
		levelFailed = true;
		statusMessage = "ALARM FULL! Blueprint reconstruction exceeded alarm threshold.";
	}
	else if (ok && TreeNode::isSameTree(activeBinaryTree->getRoot(), expectedBinaryTree->getRoot()))
	{
		scoreSystem.addBonus(40);
		if (currentStage + 1 < def->stageCount)
		{
			stageWaitingAdvance = true;
			stageAdvanceTimer = 1.65f;
			statusMessage = "Blueprint decoded! Built tree matches hidden vault! Next stage in 1.5s...";
		}
		else
		{
			levelWon = true;
			statusMessage = "Both Pre+In and Post+In blueprints decoded! Level 1.2 cleared!";
		}
	}
	notifyTreeMutated();
	return ok;
}

bool LevelManager::handleAct1PlaceToken(int tokenKey, int parentNodeId, bool asLeft)
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelAct1()) return false;
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || def->mode != LEVEL_MODE_RECONSTRUCT) return false;

	int tokenIdx = -1;
	for (int i = 0; i < act1TokenCount; i++)
	{
		if (!act1TokenPlaced[i] && act1TokenKeys[i] == tokenKey)
		{
			tokenIdx = i;
			break;
		}
	}
	if (tokenIdx < 0) return false;

	TreeNode* expRoot = expectedBinaryTree->getRoot();
	if (expRoot == nullptr) return false;

	if (activeBinaryTree->getRoot() == nullptr)
	{
		if (tokenKey != expRoot->key)
		{
			scoreSystem.applyWrongClickPenalty();
			statusMessage = "Wrong root token [" + to_string(tokenKey) + "] (+1 Alarm)! Root is first in Preorder / last in Postorder.";
			if (scoreSystem.isAlarmFull())
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! Blueprint placement failed.";
			}
			return false;
		}
		pushUndoState();
		notifyTreeWillMutate();
		TreeNode* newRoot = new TreeNode(activeBinaryTree->getNextId(), tokenKey);
		activeBinaryTree->setRoot(newRoot);
		activeBinaryTree->getEventLog().clear();
		activeBinaryTree->logEvent(EVENT_INSERT, newRoot->id, 0, 0, EVENT_SIDE_ROOT, tokenKey);
		activeBinaryTree->logEvent(EVENT_DONE, newRoot->id, 0, 0, EVENT_SIDE_ROOT, tokenKey, 1, 0, activeBinaryTree->countNodes());
		act1TokenPlaced[tokenIdx] = true;
		scoreSystem.addSteps(1);
		scoreSystem.addBonus(15);
	}
	else
	{
		TreeNode* parent = activeBinaryTree->findNodeById(parentNodeId);
		if (parent == nullptr) return false;
		if ((asLeft && parent->left != nullptr) || (!asLeft && parent->right != nullptr))
		{
			statusMessage = "That child slot on room [" + to_string(parent->key) + "] is already occupied!";
			return false;
		}
		TreeNode* expParent = findAnyKeyNoLog(expRoot, parent->key);
		TreeNode* expChild = (expParent != nullptr) ? (asLeft ? expParent->left : expParent->right) : nullptr;
		if (expChild == nullptr || expChild->key != tokenKey)
		{
			scoreSystem.applyWrongClickPenalty();
			statusMessage = "Wrong placement (+1 Alarm)! Room [" + to_string(tokenKey) + "] does not belong as " +
				string(asLeft ? "LEFT" : "RIGHT") + " child of [" + to_string(parent->key) + "].";
			if (scoreSystem.isAlarmFull())
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! Blueprint placement failed.";
			}
			return false;
		}
		pushUndoState();
		notifyTreeWillMutate();
		TreeNode* child = new TreeNode(activeBinaryTree->getNextId(), tokenKey);
		child->parent = parent;
		if (asLeft) parent->left = child;
		else parent->right = child;
		activeBinaryTree->getEventLog().clear();
		activeBinaryTree->logEvent(EVENT_INSERT, child->id, 0, parent->id, asLeft ? EVENT_SIDE_LEFT : EVENT_SIDE_RIGHT, tokenKey);
		activeBinaryTree->logEvent(EVENT_DONE, child->id, 0, parent->id, asLeft ? EVENT_SIDE_LEFT : EVENT_SIDE_RIGHT, tokenKey, 1, 0, activeBinaryTree->countNodes());
		act1TokenPlaced[tokenIdx] = true;
		scoreSystem.addSteps(1);
		scoreSystem.addBonus(15);
	}

	if (scoreSystem.isAlarmFull())
	{
		levelFailed = true;
		statusMessage = "ALARM FULL! Guards caught your blueprint assembly.";
	}
	else if (TreeNode::isSameTree(activeBinaryTree->getRoot(), expectedBinaryTree->getRoot()))
	{
		scoreSystem.addBonus(40);
		if (currentStage + 1 < def->stageCount)
		{
			stageWaitingAdvance = true;
			stageAdvanceTimer = 1.65f;
			statusMessage = "Blueprint assembled! Matches hidden vault! Next stage in 1.5s...";
		}
		else
		{
			levelWon = true;
			statusMessage = "Both blueprints reconstructed! Level 1.2 cleared!";
		}
	}
	else
	{
		statusMessage = "Placed room [" + to_string(tokenKey) + "]! Drag the next token into its slot.";
	}
	notifyTreeMutated();
	return true;
}

int LevelManager::getAct1TokenCount() const
{
	return act1TokenCount;
}

int LevelManager::getAct1TokenKey(int index) const
{
	if (index < 0 || index >= act1TokenCount) return 0;
	return act1TokenKeys[index];
}

bool LevelManager::isAct1TokenPlaced(int index) const
{
	if (index < 0 || index >= act1TokenCount) return true;
	return act1TokenPlaced[index];
}

bool LevelManager::handleAct1ReportDiameter()
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelAct1()) return false;
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || def->mode != LEVEL_MODE_HEIGHT_DIAMETER) return false;

	if (!act1HeightsDone)
	{
		scoreSystem.applyWrongClickPenalty();
		statusMessage = "Verify all room heights bottom-up first (+1 Alarm)! (" +
			to_string(act1Step) + "/" + to_string(act1TotalSteps) + " done).";
		if (scoreSystem.isAlarmFull())
		{
			levelFailed = true;
			statusMessage = "ALARM FULL! Failed diameter report.";
		}
		return false;
	}

	scoreSystem.addSteps(1);
	if (scoreSystem.isAlarmFull())
	{
		levelFailed = true;
		statusMessage = "ALARM FULL! Guards interrupted your diameter report.";
		return true;
	}
	scoreSystem.addBonus(50);
	levelWon = true;
	statusMessage = "Diameter reported = " + to_string(act1ExpectedDiameter) + " rooms! Level 1.3 cleared!";
	return true;
}

bool LevelManager::handleAct1AutoMirror()
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelAct1()) return false;
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || def->mode != LEVEL_MODE_MIRROR) return false;

	pushUndoState();
	notifyTreeWillMutate();
	activeBinaryTree->setEventRecording(false);
	buildAct1TreeFromKeys(activeBinaryTree, act1OriginalKeys, act1OriginalKeyCount);
	activeBinaryTree->setEventRecording(true);
	activeBinaryTree->mirrorTree();
	int n = activeBinaryTree->countNodes();
	scoreSystem.addSteps(n / 2 > 0 ? n / 2 : 1);
	if (scoreSystem.isAlarmFull())
	{
		levelFailed = true;
		statusMessage = "ALARM FULL! Mirror heist failed.";
	}
	else if (TreeNode::isSameTree(activeBinaryTree->getRoot(), expectedBinaryTree->getRoot()))
	{
		scoreSystem.addBonus(50);
		levelWon = true;
		statusMessage = "Vault mirrored recursively! Level 1.5 cleared!";
	}
	else
	{
		statusMessage = "Mirrored current tree; click rooms to match original mirror!";
	}
	notifyTreeMutated();
	return true;
}

bool LevelManager::handleAct2AutoStep()
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelAct2()) return false;
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr) return false;

	if (def->mode == LEVEL_MODE_BST_SEARCH || def->mode == LEVEL_MODE_BST_BOSS)
	{
		if (act2PathStep < act2PathLength) return handleNodeClick(act2PathNodeIds[act2PathStep]);
	}
	else if (def->mode == LEVEL_MODE_BST_INSERT)
	{
		if (findBstKeyNoLog(activeBST->getRoot(), act2TargetKey) != nullptr)
			return handleAct2RejectDuplicate();
		if (act2PathStep < act2PathLength) return handleNodeClick(act2PathNodeIds[act2PathStep]);
	}
	else if (def->mode == LEVEL_MODE_BST_DELETE)
	{
		TreeNode* target = findBstKeyNoLog(activeBST->getRoot(), act2TargetKey);
		if (target == nullptr) return false;
		int childCount = (target->left != nullptr ? 1 : 0) + (target->right != nullptr ? 1 : 0);
		return handleAct2DeleteCaseChoice(childCount);
	}
	else if (def->mode == LEVEL_MODE_BST_RANGE)
	{
		return handleAct2RunRangeQuery();
	}
	return false;
}

bool LevelManager::handleAct2RejectDuplicate()
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelAct2()) return false;
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || def->mode != LEVEL_MODE_BST_INSERT) return false;

	if (findBstKeyNoLog(activeBST->getRoot(), act2TargetKey) == nullptr)
	{
		scoreSystem.applyWrongClickPenalty();
		statusMessage = "Not a duplicate (+1 Alarm)! Key [" + to_string(act2TargetKey) + "] is NOT in the BST yet.";
		if (scoreSystem.isAlarmFull())
		{
			levelFailed = true;
			statusMessage = "ALARM FULL! False duplicate rejection.";
		}
		return false;
	}

	pushUndoState();
	notifyTreeWillMutate();
	activeBST->insert(act2TargetKey); 
	duplicateRejected = true;
	lastRejectedKey = act2TargetKey;
	scoreSystem.addSteps(1);
	scoreSystem.addBonus(30);
	act2QueryIndex++;
	if (scoreSystem.isAlarmFull())
	{
		levelFailed = true;
		statusMessage = "ALARM FULL! Guards locked down the stash vault.";
	}
	else if (act2QueryIndex >= def->queryCount)
	{
		levelWon = true;
		statusMessage = "DUPLICATE [" + to_string(lastRejectedKey) + "] REJECTED! All loot stashed — Level 2.2 cleared!";
	}
	else
	{
		setupAct2Wave(act2QueryIndex);
		statusMessage = "DUPLICATE [" + to_string(lastRejectedKey) + "] REJECTED! " + statusMessage;
	}
	notifyTreeMutated();
	return true;
}

bool LevelManager::handleAct2DeleteCaseChoice(int caseType)
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelAct2()) return false;
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || def->mode != LEVEL_MODE_BST_DELETE) return false;

	duplicateRejected = false;

	TreeNode* target = findBstKeyNoLog(activeBST->getRoot(), act2TargetKey);
	if (target == nullptr) return false;

	int childCount = 0;
	if (target->left != nullptr) childCount++;
	if (target->right != nullptr) childCount++;

	if (caseType != childCount)
	{
		scoreSystem.applyWrongClickPenalty();
		statusMessage = "Wrong delete case (+1 Alarm)! Inspect room [" + to_string(act2TargetKey) + "] children count.";
		if (scoreSystem.isAlarmFull())
		{
			levelFailed = true;
			statusMessage = "ALARM FULL! Wrong deletion case.";
		}
		return false;
	}

	pushUndoState();
	notifyTreeWillMutate();
	activeBST->remove(act2TargetKey);
	scoreSystem.addSteps(1);
	scoreSystem.addBonus(35);
	const char* caseLbl = (childCount == 0) ? "Leaf (Unlink)"
		: ((childCount == 1) ? "One Child (Bypass)" : "Two Children (Inorder Successor Swap)");

	act2QueryIndex++;
	if (scoreSystem.isAlarmFull())
	{
		levelFailed = true;
		statusMessage = "ALARM FULL! Guards caught the deletion sweep.";
	}
	else if (act2QueryIndex >= def->queryCount)
	{
		levelWon = true;
		statusMessage = string("Correct: ") + caseLbl + "! All BST delete cases mastered — Level 2.3 cleared!";
	}
	else
	{
		setupAct2Wave(act2QueryIndex);
		statusMessage = string("Correct: ") + caseLbl + "! Next target: [" + to_string(act2TargetKey) + "].";
	}
	notifyTreeMutated();
	return true;
}

bool LevelManager::handleAct2RunRangeQuery()
{
	if (levelWon || levelFailed || stageWaitingAdvance || !isCurrentLevelAct2()) return false;
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || def->mode != LEVEL_MODE_BST_RANGE) return false;

	duplicateRejected = false;
	notifyTreeWillMutate();
	Nodearray res;
	activeBST->rangeQuery(act2RangeLo, act2RangeHi, res);
	int remaining = act1TotalSteps - act1Step;
	for (int i = 0; i < act1TotalSteps; i++) act1Tagged[i] = true;
	act1Step = act1TotalSteps;
	scoreSystem.addSteps(remaining > 0 ? remaining : 1);
	if (scoreSystem.isAlarmFull())
	{
		levelFailed = true;
		statusMessage = "ALARM FULL! Range raid exceeded alarm limit.";
	}
	else
	{
		scoreSystem.addBonus(act2SkippedCount * 15);
		levelWon = true;
		statusMessage = "Range Query [" + to_string(act2RangeLo) + ", " + to_string(act2RangeHi) +
			"] found " + to_string(res.getsize()) + " rooms and pruned " + to_string(act2SkippedCount) + " skipped nodes!";
	}
	notifyTreeMutated();
	return true;
}

bool LevelManager::isAct12NodeTagged(int nodeId) const
{
	const int* ids = act1UsingReversePath ? act1ReverseIds : act1ExpectedIds;
	for (int i = 0; i < act1TotalSteps; i++)
	{
		if (ids[i] == nodeId && act1Tagged[i]) return true;
	}
	return false;
}

int LevelManager::getAct12NodeOrderTag(int nodeId) const
{
	const int* ids = act1UsingReversePath ? act1ReverseIds : act1ExpectedIds;
	for (int i = 0; i < act1TotalSteps; i++)
	{
		if (ids[i] == nodeId && act1Tagged[i]) return i + 1;
	}
	return 0;
}

bool LevelManager::isAct2NodeSkipped(int nodeId) const
{
	if (!act2RangeRevealed) return false;
	for (int i = 0; i < act2SkippedCount; i++)
	{
		if (act2SkippedIds[i] == nodeId) return true;
	}
	return false;
}

bool LevelManager::isAct12TargetNode(int nodeId) const
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr) return false;
	if (def->mode == LEVEL_MODE_LCA_PATH)
	{
		return (nodeId == act1TargetA || nodeId == act1TargetB);
	}
	if (def->mode == LEVEL_MODE_BST_DELETE && activeBST != nullptr)
	{
		TreeNode* t = findBstKeyNoLog(activeBST->getRoot(), act2TargetKey);
		return (t != nullptr && t->id == nodeId);
	}
	return false;
}

bool LevelManager::isAct1HeightsDone() const
{
	return act1HeightsDone;
}

bool LevelManager::isAct1LCAFound() const
{
	return act1LCAFound;
}

int LevelManager::getAct1TraversalType() const
{
	return act1TraversalType;
}

int LevelManager::getAct2TargetKey() const
{
	return act2TargetKey;
}

string LevelManager::getAct12PanelSummary() const
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr) return "";

	int dispWave = (act2QueryIndex < def->queryCount) ? (act2QueryIndex + 1) : def->queryCount;
	if (dispWave < 1 && def->queryCount > 0) dispWave = 1;

	if (def->mode == LEVEL_MODE_TRAVERSAL)
	{
		const char* tName = (act1TraversalType == 0) ? "PREORDER"
			: ((act1TraversalType == 1) ? "INORDER"
			: ((act1TraversalType == 2) ? "POSTORDER" : "LEVEL-ORDER"));
		return "Stage: " + to_string(currentStage + 1) + "/" + to_string(def->stageCount) +
			"\nOrder: " + string(tName) +
			"\nClicked: " + to_string(act1Step) + " / " + to_string(act1TotalSteps);
	}
	else if (def->mode == LEVEL_MODE_RECONSTRUCT)
	{
		int placedCount = 0;
		for (int i = 0; i < act1TokenCount; i++) if (act1TokenPlaced[i]) placedCount++;
		return "Stage: " + to_string(currentStage + 1) + "/" + to_string(def->stageCount) +
			" (" + to_string(placedCount) + "/" + to_string(act1TokenCount) + " placed)" +
			"\n" + act1SeqLine1 + "\n" + act1SeqLine2;
	}
	else if (def->mode == LEVEL_MODE_HEIGHT_DIAMETER)
	{
		return "Heights: " + to_string(act1Step) + " / " + to_string(act1TotalSteps) +
			"\nDiameter: " + (act1HeightsDone ? to_string(act1ExpectedDiameter) : "Locked") +
			"\nClick leaves -> root";
	}
	else if (def->mode == LEVEL_MODE_LCA_PATH)
	{
		TreeNode* a = activeBinaryTree->findNodeById(act1TargetA);
		TreeNode* b = activeBinaryTree->findNodeById(act1TargetB);
		return "Targets: [" + (a ? to_string(a->key) : "?") + "] & [" + (b ? to_string(b->key) : "?") + "]" +
			"\nPhase: " + string(act1LCAFound ? "2) Trace Path" : "1) Click LCA") +
			"\nPath: " + to_string(act1Step) + "/" + to_string(act1TotalSteps);
	}
	else if (def->mode == LEVEL_MODE_MIRROR)
	{
		return "Click internal rooms\nto swap children,\nor click Auto Mirror!";
	}
	else if (def->mode == LEVEL_MODE_BST_SEARCH)
	{
		return "Wave: " + to_string(dispWave) + "/" + to_string(def->queryCount) +
			"\nFind Key: [" + to_string(act2TargetKey) + "]" +
			"\nStep: " + to_string(act2PathStep) + "/" + to_string(act2PathLength);
	}
	else if (def->mode == LEVEL_MODE_BST_INSERT)
	{
		return "Stash: " + to_string(dispWave) + "/" + to_string(def->queryCount) +
			"\nIncoming: [" + to_string(act2TargetKey) + "]" +
			"\nReject duplicates!";
	}
	else if (def->mode == LEVEL_MODE_BST_DELETE)
	{
		return "Wave: " + to_string(dispWave) + "/" + to_string(def->queryCount) +
			"\nDelete Key: [" + to_string(act2TargetKey) + "]" +
			"\nChoose case below:";
	}
	else if (def->mode == LEVEL_MODE_BST_RANGE)
	{
		return "Range: [" + to_string(act2RangeLo) + ", " + to_string(act2RangeHi) + "]" +
			"\nFound: " + to_string(act1Step) + "/" + to_string(act1TotalSteps) +
			"\nPruned (grey): " + to_string(act2SkippedCount);
	}
	else if (def->mode == LEVEL_MODE_BST_BOSS)
	{
		return "CORRIDOR HEIGHT: " + to_string(activeBST->getHeight()) +
			"\nTarget: [" + to_string(act2TargetKey) + "]" +
			"\nStep: " + to_string(act2PathStep) + "/" + to_string(act2PathLength);
	}
	return "";
}
