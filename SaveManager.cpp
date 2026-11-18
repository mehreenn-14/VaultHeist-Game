#include "SaveManager.h"
#include <fstream>
#include <string>
using namespace std;

GameSaveData::GameSaveData()
{
	unlockedLevels = 1;
	for (int i = 0; i < MAX_CAMPAIGN_LEVELS; i++)
	{
		stars[i] = 0;
		bestScores[i] = 0;
	}
	randomSeed = 10301;
	endlessBestScore = 0;
}

bool SaveManager::saveTree(const char* fileName, AVLTree& tree)
{
	fstream file;
	file.open(fileName, ios::out | ios::trunc);
	if (!file.is_open())
	{
		return false;
	}

	tree.writePreorder(file);
	bool saved = file.good();
	file.close();
	return saved;
}

bool SaveManager::loadTree(const char* fileName, AVLTree& tree)
{
	fstream file;
	file.open(fileName, ios::in);
	if (!file.is_open())
	{
		return false;
	}

	bool loaded = tree.readPreorder(file);
	file.close();
	return loaded;
}

bool SaveManager::captureSnapshot(AVLTree& tree, char* buffer, int capacity, int& length)
{
	return tree.serializeToBuffer(buffer, capacity, length);
}

bool SaveManager::restoreSnapshot(AVLTree& tree, const char* buffer)
{
	return tree.restoreFromBuffer(buffer);
}

bool SaveManager::saveGame(const char* fileName, const GameSaveData& data, AVLTree& endlessTree)
{
	fstream file;
	file.open(fileName, ios::out | ios::trunc);
	if (!file.is_open())
	{
		return false;
	}

	file << "VAULT_SAVE_V1" << endl;
	file << data.unlockedLevels << " " << data.randomSeed << " " << data.endlessBestScore << endl;
	for (int i = 0; i < MAX_CAMPAIGN_LEVELS; i++)
	{
		file << data.stars[i] << " ";
	}
	file << endl;
	for (int i = 0; i < MAX_CAMPAIGN_LEVELS; i++)
	{
		file << data.bestScores[i] << " ";
	}
	file << endl;
	endlessTree.writePreorder(file);
	file << endl;

	bool saved = file.good();
	file.close();
	return saved;
}

bool SaveManager::loadGame(const char* fileName, GameSaveData& data, AVLTree& endlessTree)
{
	fstream file;
	file.open(fileName, ios::in);
	if (!file.is_open())
	{
		return false;
	}

	string header;
	if (!(file >> header) || header != "VAULT_SAVE_V1")
	{
		file.close();
		return false;
	}

	GameSaveData parsed;
	if (!(file >> parsed.unlockedLevels >> parsed.randomSeed >> parsed.endlessBestScore))
	{
		file.close();
		return false;
	}
	if (parsed.unlockedLevels < 0 || parsed.unlockedLevels > MAX_CAMPAIGN_LEVELS)
	{
		file.close();
		return false;
	}

	for (int i = 0; i < MAX_CAMPAIGN_LEVELS; i++)
	{
		if (!(file >> parsed.stars[i]) || parsed.stars[i] < 0 || parsed.stars[i] > 3)
		{
			file.close();
			return false;
		}
	}
	for (int i = 0; i < MAX_CAMPAIGN_LEVELS; i++)
	{
		if (!(file >> parsed.bestScores[i]) || parsed.bestScores[i] < 0)
		{
			file.close();
			return false;
		}
	}

	if (!endlessTree.readPreorder(file))
	{
		file.close();
		return false;
	}

	file.close();
	data = parsed;
	return true;
}
