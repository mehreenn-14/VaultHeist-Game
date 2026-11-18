#pragma once
#include "avl.h"

const int MAX_CAMPAIGN_LEVELS = 20;

struct GameSaveData
{
	int unlockedLevels;
	int stars[MAX_CAMPAIGN_LEVELS];
	int bestScores[MAX_CAMPAIGN_LEVELS];
	int randomSeed;
	int endlessBestScore;

	GameSaveData();
};

class SaveManager
{
public:
	bool saveTree(const char* fileName, AVLTree& tree);
	bool loadTree(const char* fileName, AVLTree& tree);
	bool captureSnapshot(AVLTree& tree, char* buffer, int capacity, int& length);
	bool restoreSnapshot(AVLTree& tree, const char* buffer);
	bool saveGame(const char* fileName, const GameSaveData& data, AVLTree& endlessTree);
	bool loadGame(const char* fileName, GameSaveData& data, AVLTree& endlessTree);
};
