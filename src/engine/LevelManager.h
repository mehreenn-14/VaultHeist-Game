#pragma once
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <string>
#include "core/avl.h"
#include "core/heap.h"
#include "core/binarytree.h"
#include "core/bst.h"
#include "engine/SaveManager.h"
#include "engine/ScoreSystem.h"

const int LEVEL_MODE_BADGES = 1;
const int LEVEL_MODE_SINGLE_ROT = 2;
const int LEVEL_MODE_DOUBLE_ROT = 3;
const int LEVEL_MODE_PREDICT = 4;
const int LEVEL_MODE_BOSS_OS = 5;
const int LEVEL_MODE_ENDLESS = 6;
const int LEVEL_MODE_HEAP_BUILD = 7;
const int LEVEL_MODE_HEAP_REPAIR = 8;
const int LEVEL_MODE_HEAP_EXTRACT = 9;
const int LEVEL_MODE_HEAP_RACE = 10;
const int LEVEL_MODE_HEAP_BOSS = 11;
const int LEVEL_MODE_TRAVERSAL = 12;
const int LEVEL_MODE_RECONSTRUCT = 13;
const int LEVEL_MODE_HEIGHT_DIAMETER = 14;
const int LEVEL_MODE_LCA_PATH = 15;
const int LEVEL_MODE_MIRROR = 16;
const int LEVEL_MODE_BST_SEARCH = 17;
const int LEVEL_MODE_BST_INSERT = 18;
const int LEVEL_MODE_BST_DELETE = 19;
const int LEVEL_MODE_BST_RANGE = 20;
const int LEVEL_MODE_BST_BOSS = 21;

const int ACT_1 = 1;
const int ACT_2 = 2;
const int ACT_3 = 3;
const int ACT_4 = 4;

struct CampaignNode
{
	int act;
	int levelId;        // matches LevelDefinition::levelId, or -1 if not implemented
	const char* label;  // display label e.g. "3.1 - Read the Badges"
	bool implemented;
};

static const CampaignNode CAMPAIGN[] = {
	{ ACT_1, 1,  "1.1 - The Patrol Route",          true  },
	{ ACT_1, 2,  "1.2 - Decode the Blueprint",      true  },
	{ ACT_1, 3,  "1.3 - Upward Alarm",              true  },
	{ ACT_1, 4,  "1.4 - Escape Route Junction",     true  },
	{ ACT_1, 5,  "1.5 - Mirror the Vault",          true  },
	{ ACT_2, 6,  "2.1 - Search Heist",              true  },
	{ ACT_2, 7,  "2.2 - Stash Loot",                true  },
	{ ACT_2, 8,  "2.3 - Steal and Collapse",        true  },
	{ ACT_2, 9,  "2.4 - Range Raid",                true  },
	{ ACT_2, 17, "2.5 - Boss: The Lazy Architect",  true  },
	{ ACT_3, 10, "3.1 - Read the Badges",           true  },
	{ ACT_3, 11, "3.2 - Single Rotations",          true  },
	{ ACT_3, 12, "3.3 - Double Rotations",          true  },
	{ ACT_3, 13, "3.4 - Auto + Prediction",         true  },
	{ ACT_3, 14, "3.4B - Architect's Gauntlet",     true  },
	{ ACT_3, 15, "3.5 - Boss: Order-Statistic",     true  },
	{ ACT_3, 99, "Endless Survival",                true  },
	{ ACT_4, 20, "4.1 - Activate the Vault",        true  },
	{ ACT_4, 21, "4.2 - Repair the Security Locks", true  },
	{ ACT_4, 22, "4.3 - Extract Greatest Treasure", true  },
	{ ACT_4, 23, "4.4 - Race Against the Guards",   true  },
	{ ACT_4, 24, "4.5 - Final Vault Boss",          true  },
};
static const int CAMPAIGN_COUNT = sizeof(CAMPAIGN) / sizeof(CAMPAIGN[0]);

typedef void (*TreeMutationCallback)(void* userData);

const int MAX_LEVEL_DEFS = 32;
const int MAX_STAGE_COUNT = 6;
const int MAX_STAGE_KEYS = 24;
const int MAX_BOSS_QUERIES = 6;
const int MAX_BADGE_TARGETS = 32;
const int MAX_UNDO_HISTORY = 16;
const int SNAPSHOT_BUF_CAPACITY = 2048;

struct LevelDefinition
{
	int levelId;
	std::string code;
	int mode;
	int seed;
	std::string name;
	std::string objective;
	std::string hint;
	int stageCount;
	int stageKeyCounts[MAX_STAGE_COUNT];
	int stageKeys[MAX_STAGE_COUNT][MAX_STAGE_KEYS];
	int queryCount;
	int queryK[MAX_BOSS_QUERIES];

	LevelDefinition();
};

class LevelManager
{
	LevelDefinition levels[MAX_LEVEL_DEFS];
	int levelCount;
	int currentLevelIndex;

	AVLTree* activeTree;
	AVLTree* scratchTree;
	MaxHeap* activeHeap;
	MaxHeap* scratchHeap;
	BinaryTree* activeBinaryTree;
	BinaryTree* expectedBinaryTree;
	BST* activeBST;
	SaveManager saveManager;
	ScoreSystem scoreSystem;

	// Act 1 & Act 2 runtime state
	int act1ExpectedIds[MAX_BADGE_TARGETS];
	int act1ReverseIds[MAX_BADGE_TARGETS];
	bool act1UsingReversePath;
	bool act1Tagged[MAX_BADGE_TARGETS];
	int act1TotalSteps;
	int act1Step;
	int act1TraversalType; // 0=Pre, 1=In, 2=Post, 3=Level
	int act1TargetA;
	int act1TargetB;
	int act1ExpectedLCAId;
	bool act1LCAFound;
	bool act1HeightsDone;
	int act1ExpectedDiameter;
	std::string act1SeqLine1;
	std::string act1SeqLine2;
	int act1OriginalKeys[MAX_STAGE_KEYS];
	int act1OriginalKeyCount;
	int act1TokenKeys[MAX_STAGE_KEYS];
	bool act1TokenPlaced[MAX_STAGE_KEYS];
	int act1TokenCount;

	int act2QueryIndex;
	int act2TargetKey;
	int act2PathNodeIds[MAX_BADGE_TARGETS];
	int act2PathLength;
	int act2PathStep;
	int act2RangeLo;
	int act2RangeHi;
	int act2SkippedIds[MAX_BADGE_TARGETS];
	int act2SkippedCount;
	bool act2RangeRevealed;

	// Undo ring/stack of tree/heap snapshots + state
	char undoBuffers[MAX_UNDO_HISTORY][SNAPSHOT_BUF_CAPACITY];
	int undoSubIndex[MAX_UNDO_HISTORY];
	int undoStageIndex[MAX_UNDO_HISTORY];
	int undoDoubleStep[MAX_UNDO_HISTORY];
	int undoIdentifiedCase[MAX_UNDO_HISTORY];
	int undoHeapExtractedCount[MAX_UNDO_HISTORY];
	int undoCount;

	// Act 4 Heap gameplay state
	int heapSelectedIndex;
	int heapExtractedCount;
	int heapTargetExtractions;
	bool heapSortCompletedBadge;

	// Level runtime state
	int currentStage;
	int currentSubIndex;
	bool levelWon;
	bool levelFailed;
	bool duplicateRejected;
	int lastRejectedKey;
	std::string statusMessage;
	bool stageWaitingAdvance;
	float stageAdvanceTimer;

	// 3.1 Badges state
	int unbalancedNodeIds[MAX_BADGE_TARGETS];
	bool unbalancedFound[MAX_BADGE_TARGETS];
	int unbalancedTotal;
	int unbalancedFoundCount;

	// 3.3 Double rotation state (0 = identify LR/RL, 1 = first child rotation, 2 = second pivot rotation)
	int doubleRotStep;
	int expectedDoubleCase;
	int firstRotPivotId;
	bool firstRotLeft;
	int secondRotPivotId;
	bool secondRotLeft;

	// 3.4 Prediction state
	int expectedPredictionRot;

	// 3.5 Boss Order-Statistic state
	int bossPathNodeIds[MAX_BADGE_TARGETS];
	int bossPathLength;
	int bossPathStep;
	int currentKMostValuable;
	int currentTargetSmallestIndex;
	int currentTargetKey;
	bool bossSizeCheckPassed;
	int lastRankQueryResult;
	int lastRangeQueryResult;

	// Endless mode state
	float endlessElapsedSeconds;
	float endlessOpTimer;
	float endlessOpInterval;
	int endlessOpsCompleted;
	int endlessNextKey;
	bool endlessNextIsDelete;
	bool endlessWaitingPrediction;
	bool endlessRunSaved;

	// Mutation callbacks so GUI animates EVERY tree mutation (including Boss & Endless internal mutations)
	TreeMutationCallback onTreeWillMutate;
	TreeMutationCallback onTreeMutated;
	void* callbackUserData;

public:
	LevelManager();
	~LevelManager();
	LevelManager(const LevelManager&) = delete;
	LevelManager& operator=(const LevelManager&) = delete;

	void setTreeMutatedCallbacks(TreeMutationCallback willMutateCb, TreeMutationCallback didMutateCb, void* userData);

	bool loadLevelFile(const char* fileName, bool append = false);
	void loadDefaultAct1Levels();
	void loadDefaultAct2Levels();
	void loadDefaultLevels();
	void loadDefaultAct4Levels();

	int getLevelCount() const;
	const LevelDefinition* getLevelDef(int index) const;
	const LevelDefinition* getLevelDefById(int levelId) const;
	const LevelDefinition* getCurrentLevelDef() const;
	int getNextLevelId() const;

	bool startLevelById(int levelId);
	bool startLevelByIndex(int index);
	void resetCurrentLevel();

	// Undo support
	void pushUndoState();
	bool undoLastAction();
	bool canUndo() const;

	// Player actions per level mode
	bool handleNodeClick(int nodeId);
	bool handleManualRotation(int pivotId, bool rotateLeftDir);
	bool handleCaseIdentification(int rotationCaseCode);
	bool handleRotationPrediction(int predictedRotationCode);
	bool handleBossKthAutoStep();
	int executeBossRankQuery(int key);
	int executeBossRangeQuery(int low, int high);

	// Sandbox / direct model operations (with duplicate detection)
	bool sandboxInsert(int key);
	void sandboxRemove(int key);
	AVLNode* sandboxSearch(int key);
	AVLNode* sandboxKth(int k);
	int sandboxRank(int key);

	// Endless mode & stage transition update
	void updateEndless(float dt);
	bool updateStageTransition(float dt);
	int getRecommendedPivotId();
	int getExpectedPivotId() const;
	bool isStageWaitingAdvance() const;
	void saveEndlessRunToLeaderboard();

	// Act 1 & Act 2 mode queries & player actions
	bool isAct1Mode(int mode) const;
	bool isAct2Mode(int mode) const;
	bool isCurrentLevelAct1() const;
	bool isCurrentLevelAct2() const;

	BinaryTree* getBinaryTree();
	const BinaryTree* getBinaryTree() const;
	BST* getBST();
	const BST* getBST() const;
	EventLog& getActiveTreeLog();
	const EventLog& getActiveTreeLog() const;

	bool handleAct1AutoStep();
	bool handleAct1PreviewTraversal();
	bool handleAct1Reconstruct(bool usePreIn);
	bool handleAct1PlaceToken(int tokenKey, int parentNodeId, bool asLeft);
	int getAct1TokenCount() const;
	int getAct1TokenKey(int index) const;
	bool isAct1TokenPlaced(int index) const;
	bool handleAct1ReportDiameter();
	bool handleAct1AutoMirror();

	bool handleAct2AutoStep();
	bool handleAct2RejectDuplicate();
	bool handleAct2DeleteCaseChoice(int caseType); // 0=leaf, 1=one child, 2=two children
	bool handleAct2RunRangeQuery();

	bool isAct12NodeTagged(int nodeId) const;
	int getAct12NodeOrderTag(int nodeId) const;
	bool isAct2NodeSkipped(int nodeId) const;
	bool isAct12TargetNode(int nodeId) const;
	bool isAct1HeightsDone() const;
	bool isAct1LCAFound() const;
	int getAct1TraversalType() const;
	int getAct2TargetKey() const;
	std::string getAct12PanelSummary() const;

	// Act 4 Heap player actions
	bool isHeapMode(int mode) const;
	bool isCurrentLevelHeap() const;
	bool handleHeapIndexClick(int index);
	bool handleHeapBuildAction();
	bool handleHeapifyAction(int index);
	bool handleHeapExtractMaxAction();
	bool handleHeapSortAction();

	// Accessors
	AVLTree* getTree();
	const AVLTree* getTree() const;
	MaxHeap* getHeap();
	const MaxHeap* getHeap() const;
	int getHeapSelectedIndex() const;
	void setHeapSelectedIndex(int idx);
	int getHeapExtractedCount() const;
	int getHeapTargetExtractions() const;
	int getRecommendedHeapIndex() const;
	bool hasFinalVaultBadge() const;
	std::string getSortedArrayString() const;
	std::string getSortedSliceString() const;
	int calculateEndlessScore() const;
	ScoreSystem& getScoreSystem();
	const ScoreSystem& getScoreSystem() const;
	SaveManager& getSaveManager();

	bool isLevelWon() const;
	bool isLevelFailed() const;
	bool wasDuplicateRejected() const;
	void clearDuplicateFlag();
	int getLastRejectedKey() const;
	std::string getStatusMessage() const;
	void setStatusMessage(const std::string& msg);

	int getCurrentStage() const;
	int getTotalStages() const;
	int getCurrentSubIndex() const;
	int getDoubleRotStep() const;
	int getExpectedDoubleCase() const;
	int getNextPredictionKey() const;
	int getExpectedPredictionRot() const;

	// 3.1 accessors
	bool isUnbalancedNodeFound(int nodeId) const;
	int getUnbalancedFoundCount() const;
	int getUnbalancedTotal() const;

	// 3.5 Boss accessors
	int getCurrentKMostValuable() const;
	int getCurrentTargetSmallestIndex() const;
	int getCurrentTargetKey() const;
	int getBossTotalSize() const;
	int getBossNextExpectedNodeKey() const;
	bool isBossSizeCheckPassed() const;
	int getBossNextExpectedNodeId() const;
	int getLastRankQueryResult() const;
	int getLastRangeQueryResult() const;

	// Endless accessors
	float getEndlessElapsedSeconds() const;
	float getEndlessOpTimer() const;
	float getEndlessOpInterval() const;
	int getEndlessOpsCompleted() const;
	int getEndlessNextKey() const;
	bool isEndlessNextDelete() const;

private:
	bool executeEndlessOperation(int predictedRotationCode, bool timedOut);
	void notifyTreeWillMutate();
	void notifyTreeMutated();
	void setupStage(int stageIdx);
	int computeOptimalStepsForLevel(const LevelDefinition& def);
	void scanUnbalancedNodes(AVLNode* node);
	AVLNode* findLowestUnbalanced(AVLNode* node) const;
	void computeDoubleRotationPlan();
	void computePredictionForNextKey();
	void setupBossQuery(int queryIdx);
	void checkAct4Completion();
	void buildAct1TreeFromKeys(BinaryTree* bt, const int* keys, int count);
	void setupAct1Stage(int stageIdx);
	void setupAct2Stage(int stageIdx);
	void setupAct2Wave(int queryIdx);
	void collectSubtreeIds(TreeNode* node, int* outIds, int& outCount, int maxCount) const;
	void computeAct2RangeInfo(TreeNode* node);
};
