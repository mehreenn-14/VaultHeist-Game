#pragma once
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <string>
#include "avl.h"
#include "heap.h"
#include "SaveManager.h"
#include "ScoreSystem.h"
using namespace std;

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

const int ACT_1 = 1;
const int ACT_2 = 2;
const int ACT_3 = 3;
const int ACT_4 = 4;

struct CampaignNode
{
	int act;
	int levelId;        // matches LevelDefinition::levelId, or -1 if not implemented
	const char* label;  // display label e.g. "3.1 - Read the Badges"
	bool implemented;   // false for Act 1, 2 nodes
};

static const CampaignNode CAMPAIGN[] = {
	{ ACT_1, -1, "Act 1 - The Vault Door",           false },
	{ ACT_2, -1, "Act 2 - The Plain BST Wing",       false },
	{ ACT_3, 10, "3.1 - Read the Badges",            true  },
	{ ACT_3, 11, "3.2 - Single Rotations",           true  },
	{ ACT_3, 12, "3.3 - Double Rotations",           true  },
	{ ACT_3, 13, "3.4 - Auto + Prediction",          true  },
	{ ACT_3, 14, "3.4B - Architect's Gauntlet",      true  },
	{ ACT_3, 15, "3.5 - Boss: Order-Statistic",      true  },
	{ ACT_3, 99, "Endless Survival",                 true  },
	{ ACT_4, 20, "4.1 - Activate the Vault",         true  },
	{ ACT_4, 21, "4.2 - Repair the Security Locks",  true  },
	{ ACT_4, 22, "4.3 - Extract Greatest Treasure",  true  },
	{ ACT_4, 23, "4.4 - Race Against the Guards",    true  },
	{ ACT_4, 24, "4.5 - Final Vault Boss",           true  },
};
static const int CAMPAIGN_COUNT = sizeof(CAMPAIGN) / sizeof(CAMPAIGN[0]);

typedef void (*TreeMutationCallback)(void* userData);

const int MAX_LEVEL_DEFS = 20;
const int MAX_STAGE_COUNT = 6;
const int MAX_STAGE_KEYS = 24;
const int MAX_BOSS_QUERIES = 6;
const int MAX_BADGE_TARGETS = 32;
const int MAX_UNDO_HISTORY = 16;
const int SNAPSHOT_BUF_CAPACITY = 2048;

struct LevelDefinition
{
	int levelId;
	string code;
	int mode;
	int seed;
	string name;
	string objective;
	string hint;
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
	SaveManager saveManager;
	ScoreSystem scoreSystem;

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
	string statusMessage;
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
	string getSortedArrayString() const;
	ScoreSystem& getScoreSystem();
	const ScoreSystem& getScoreSystem() const;
	SaveManager& getSaveManager();

	bool isLevelWon() const;
	bool isLevelFailed() const;
	bool wasDuplicateRejected() const;
	void clearDuplicateFlag();
	int getLastRejectedKey() const;
	string getStatusMessage() const;
	void setStatusMessage(const string& msg);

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
};
