#include "LevelManager.h"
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
		}
		outStr += content[pos];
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
	else if (content[pos] == '+')
	{
		pos++;
	}
	if (pos >= len || content[pos] < '0' || content[pos] > '9')
	{
		return false;
	}
	int val = 0;
	while (pos < len && content[pos] >= '0' && content[pos] <= '9')
	{
		val = val * 10 + (content[pos] - '0');
		pos++;
	}
	outVal = neg ? -val : val;
	return true;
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
	undoCount = 0;
	for (int i = 0; i < MAX_UNDO_HISTORY; i++)
	{
		undoHeapExtractedCount[i] = 0;
	}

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

	if (!loadLevelFile("levels_act3.json", false))
	{
		loadDefaultLevels();
	}
	if (!loadLevelFile("levels_act4.json", true))
	{
		loadDefaultAct4Levels();
	}
	scoreSystem.loadLeaderboard("leaderboard.dat");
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
}

bool LevelManager::loadLevelFile(const char* fileName, bool append)
{
	fstream file;
	file.open(fileName, ios::in);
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
			}

			if (hasId && levelCount < MAX_LEVEL_DEFS)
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

void LevelManager::loadDefaultLevels()
{
	levelCount = 0;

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
	l2.objective = "Select the gold-ringed unbalanced pivot room and click Rotate Right (LL) or Rotate Left (RR).";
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

	// Walk the CAMPAIGN[] order (3.1 -> ... -> 3.5 -> ENDLESS; 4.1 -> 4.2 -> 4.3 -> 4.4 -> 4.5 -> -1)
	for (int i = 0; i < CAMPAIGN_COUNT; i++)
	{
		if (CAMPAIGN[i].implemented && CAMPAIGN[i].levelId == def->levelId)
		{
			if (i + 1 < CAMPAIGN_COUNT && CAMPAIGN[i + 1].implemented)
			{
				return CAMPAIGN[i + 1].levelId;
			}
			return -1;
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
	return startLevelByIndex(0);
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
	scanUnbalancedNodes(node->left);
	scanUnbalancedNodes(node->right);
}

AVLNode* LevelManager::findLowestUnbalanced(AVLNode* node) const
{
	if (node == nullptr)
	{
		return nullptr;
	}
	AVLNode* leftUnb = findLowestUnbalanced(node->left);
	if (leftUnb != nullptr)
	{
		return leftUnb;
	}
	AVLNode* rightUnb = findLowestUnbalanced(node->right);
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
	if (bf > 1 && pivot->left != nullptr && activeTree->balanceFactor(pivot->left) < 0)
	{
		expectedDoubleCase = LR;
		firstRotPivotId = pivot->left->id;
		firstRotLeft = true;
		secondRotLeft = false;
	}
	else if (bf < -1 && pivot->right != nullptr && activeTree->balanceFactor(pivot->right) > 0)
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
		nextKey = def->stageKeys[0][currentSubIndex];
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
		int leftSize = activeTree->getSize(curr->left);
		if (remK == leftSize + 1)
		{
			currentTargetKey = curr->key;
			break;
		}
		else if (remK <= leftSize)
		{
			curr = curr->left;
		}
		else
		{
			remK = remK - leftSize - 1;
			curr = curr->right;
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
			if (n->left != nullptr && top < 63) stack[top++] = n->left;
			if (n->right != nullptr && top < 63) stack[top++] = n->right;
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
			int targetExt = (def.queryCount > 0 && def.queryK[0] > 0) ? def.queryK[0] : 3;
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
			int targetExt = (def.queryCount > 0 && def.queryK[0] > 0) ? def.queryK[0] : 4;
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
	bool captured = isCurrentLevelHeap()
		? saveManager.captureHeapSnapshot(*activeHeap, undoBuffers[undoCount], SNAPSHOT_BUF_CAPACITY, len)
		: saveManager.captureSnapshot(*activeTree, undoBuffers[undoCount], SNAPSHOT_BUF_CAPACITY, len);
	if (captured)
	{
		undoSubIndex[undoCount] = currentSubIndex;
		undoStageIndex[undoCount] = currentStage;
		undoDoubleStep[undoCount] = doubleRotStep;
		undoIdentifiedCase[undoCount] = expectedDoubleCase;
		undoHeapExtractedCount[undoCount] = heapExtractedCount;
		undoCount++;
	}
}

bool LevelManager::undoLastAction()
{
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
			heapSortCompletedBadge = false;
			statusMessage = "Undid last heap action via snapshot.";
			notifyTreeMutated();
			return true;
		}
		return false;
	}

	if (def != nullptr && (def->mode == LEVEL_MODE_SINGLE_ROT || def->mode == LEVEL_MODE_DOUBLE_ROT || def->mode == LEVEL_MODE_BADGES))
	{
		// In manual repair / unbalanced levels, re-setup the stage so unbalanced state is restored cleanly
		setupStage(undoStageIndex[undoCount]);
		statusMessage = "Undid last action; stage restored.";
		return true;
	}

	if (saveManager.restoreSnapshot(*activeTree, undoBuffers[undoCount]))
	{
		currentSubIndex = undoSubIndex[undoCount];
		currentStage = undoStageIndex[undoCount];
		doubleRotStep = undoDoubleStep[undoCount];
		expectedDoubleCase = undoIdentifiedCase[undoCount];
		if (def != nullptr && def->mode == LEVEL_MODE_PREDICT)
		{
			computePredictionForNextKey();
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
	if (levelWon || levelFailed)
	{
		return false;
	}

	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr)
	{
		return false;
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

				if (scoreSystem.isAlarmFull() && unbalancedFoundCount < unbalancedTotal)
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
			bossPathStep++;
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
					notifyTreeMutated();
				}
			}
			else
			{
				int nextNodeId = bossPathNodeIds[bossPathStep];
				AVLNode* nextNode = activeTree->findNodeById(nextNodeId);
				statusMessage = "Entered room " + to_string(clicked->key) + " (left size = " +
					to_string(activeTree->getSize(clicked->left)) + "). Next room on O(log n) path: " +
					(nextNode != nullptr ? to_string(nextNode->key) : "?");
			}
			if (scoreSystem.isAlarmFull() && !levelWon)
			{
				levelFailed = true;
				statusMessage = "ALARM FULL! The Boss caught you before you escaped.";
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

		if (activeTree->isBalanced() && activeTree->isValid())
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
		if (scoreSystem.isAlarmFull() && !levelWon)
		{
			levelFailed = true;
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
			if (scoreSystem.isAlarmFull()) levelFailed = true;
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
				if (scoreSystem.isAlarmFull()) levelFailed = true;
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
			if (scoreSystem.isAlarmFull()) levelFailed = true;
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
				if (scoreSystem.isAlarmFull()) levelFailed = true;
				return false;
			}

			pushUndoState();
			notifyTreeWillMutate();
			activeTree->rotateAtNode(secondRotPivotId, rotateLeftDir);
			scoreSystem.addSteps(1);
			scoreSystem.addBonus(40);

			if (activeTree->isBalanced() && activeTree->isValid())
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
			if (scoreSystem.isAlarmFull() && !levelWon)
			{
				levelFailed = true;
			}
			notifyTreeMutated();
			return true;
		}
	}

	// General manual rotation in Sandbox / Endless
	pushUndoState();
	notifyTreeWillMutate();
	bool ok = activeTree->rotateAtNode(pivotId, rotateLeftDir);
	if (ok)
	{
		statusMessage = "Rotated " + string(rotateLeftDir ? "Left" : "Right") + " at node " + to_string(pivot->key) + ".";
	}
	notifyTreeMutated();
	return ok;
}

bool LevelManager::handleCaseIdentification(int rotationCaseCode)
{
	if (levelWon || levelFailed)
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
		}
		return false;
	}
}

bool LevelManager::handleRotationPrediction(int predictedRotationCode)
{
	if (levelWon || levelFailed)
	{
		return false;
	}
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr)
	{
		return false;
	}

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
		if (scoreSystem.isAlarmFull() && currentSubIndex < def->stageKeyCounts[0])
		{
			levelFailed = true;
			statusMessage = "ALARM FULL! Prediction heist failed.";
			notifyTreeMutated();
			return false;
		}

		if (currentSubIndex >= def->stageKeyCounts[0])
		{
			if (!scoreSystem.isAlarmFull())
			{
				levelWon = true;
				statusMessage = "All vault insertions and rotations predicted! Level Complete!";
			}
			else
			{
				levelFailed = true;
			}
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
		int actualExpected = expectedPredictionRot;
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

		bool correct = (predictedRotationCode == actualExpected);
		if (endlessDeleteMissing)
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

		// Pick next endless operation
		int treeSz = activeTree->getSize(activeTree->getRoot());
		endlessNextIsDelete = (treeSz > 6 && (rand() % 100) < 35);
		if (endlessNextIsDelete)
		{
			int pickIdx = (rand() % treeSz) + 1;
			scratchTree->setEventRecording(false);
			char snap[SNAPSHOT_BUF_CAPACITY];
			int len = 0;
			if (saveManager.captureSnapshot(*activeTree, snap, SNAPSHOT_BUF_CAPACITY, len) &&
				saveManager.restoreSnapshot(*scratchTree, snap))
			{
				AVLNode* target = scratchTree->kth(pickIdx);
				endlessNextKey = (target != nullptr) ? target->key : 50;
			}
		}
		else
		{
			endlessNextKey = 5 + (rand() % 90);
		}
		computePredictionForNextKey();
		statusMessage += string("Next: ") + (endlessNextIsDelete ? "DELETE " : "INSERT ") + to_string(endlessNextKey);
		notifyTreeMutated();
		return correct;
	}

	return false;
}

bool LevelManager::handleBossKthAutoStep()
{
	if (levelWon || levelFailed)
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
		// Timer expired without player prediction -> auto-execute with +1 alarm step
		endlessOpTimer = 0.0f;
		scoreSystem.addSteps(1);
		handleRotationPrediction(expectedPredictionRot);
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
	return 0;
}

bool LevelManager::isStageWaitingAdvance() const
{
	return stageWaitingAdvance;
}

void LevelManager::saveEndlessRunToLeaderboard()
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || def->mode != LEVEL_MODE_ENDLESS || endlessRunSaved)
	{
		return;
	}
	int sec = static_cast<int>(endlessElapsedSeconds);
	int finalScore = sec * 15 + endlessOpsCompleted * 25;
	if (sec > 0 || endlessOpsCompleted > 0)
	{
		scoreSystem.addLeaderboardEntry("AGENT_AVL", sec, endlessOpsCompleted, finalScore, def->seed);
		scoreSystem.saveLeaderboard("leaderboard.dat");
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

void LevelManager::checkAct4Completion()
{
	const LevelDefinition* def = getCurrentLevelDef();
	if (def == nullptr || !isHeapMode(def->mode) || levelWon || levelFailed)
	{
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
		// Auto-finalize the final remaining active element (index 0) when heapSize == 1 and sorted region is valid
		if (activeHeap->getHeapSize() == 1 && activeHeap->checkSortedRegion())
		{
			int lastVal = 0;
			activeHeap->extractMaxSwapOnly(lastVal);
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

	if (scoreSystem.isAlarmFull() && !levelWon)
	{
		levelFailed = true;
		statusMessage = "ALARM FULL! The Heap Fortress guards locked down the vault!";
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
		activeHeap->getEventLog().clear();
		activeHeap->siftUp(targetIdx);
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
		activeHeap->heapSortStep();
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
			while (activeHeap->getHeapSize() > 0)
			{
				activeHeap->heapSortStep();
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
