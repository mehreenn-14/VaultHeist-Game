#include "engine/ScoreSystem.h"
using namespace std;

ScoreSystem::ScoreSystem()
{
	optimalSteps = 1;
	alarmCapacity = 4;
	alarmSteps = 0;
	penaltyCount = 0;
	penaltyPoints = 0;
	bonusPoints = 0;
	hintUsed = false;
	leaderboardCount = 0;
}

void ScoreSystem::resetForLevel(int newOptimalSteps)
{
	if (newOptimalSteps < 1)
	{
		newOptimalSteps = 1;
	}
	optimalSteps = newOptimalSteps;
	double scaled = 1.5 * static_cast<double>(optimalSteps);
	alarmCapacity = static_cast<int>(ceil(scaled)) + 2;
	alarmSteps = 0;
	penaltyCount = 0;
	penaltyPoints = 0;
	bonusPoints = 0;
	hintUsed = false;
}

void ScoreSystem::setAlarmCapacity(int newCapacity)
{
	if (newCapacity < 1)
	{
		newCapacity = 1;
	}
	alarmCapacity = newCapacity;
}

void ScoreSystem::addSteps(int steps)
{
	if (steps > 0)
	{
		alarmSteps += steps;
	}
}

void ScoreSystem::applyWrongRotationPenalty()
{
	alarmSteps += 2;
	penaltyCount += 1;
	penaltyPoints += 50;
}

void ScoreSystem::applyWrongClickPenalty()
{
	alarmSteps += 1;
	penaltyCount += 1;
}

void ScoreSystem::addBonus(int bonus)
{
	if (bonus > 0)
	{
		bonusPoints += bonus;
	}
}

void ScoreSystem::markHintUsed()
{
	hintUsed = true;
}

int ScoreSystem::getOptimalSteps() const
{
	return optimalSteps;
}

int ScoreSystem::getAlarmCapacity() const
{
	return alarmCapacity;
}

int ScoreSystem::getAlarmSteps() const
{
	return alarmSteps;
}

int ScoreSystem::getPenaltyCount() const
{
	return penaltyCount;
}

int ScoreSystem::getPenaltyPoints() const
{
	return penaltyPoints;
}

int ScoreSystem::getBonusPoints() const
{
	return bonusPoints;
}

bool ScoreSystem::isHintUsed() const
{
	return hintUsed;
}

bool ScoreSystem::isAlarmFull() const
{
	return alarmSteps >= alarmCapacity;
}

int ScoreSystem::calculateStars() const
{
	if (isAlarmFull())
	{
		return 0;
	}

	int stars = 1;
	int twoStarLimit = static_cast<int>(1.25 * static_cast<double>(optimalSteps));
	if (twoStarLimit < optimalSteps)
	{
		twoStarLimit = optimalSteps;
	}

	if (alarmSteps <= optimalSteps && penaltyCount == 0)
	{
		stars = 3;
	}
	else if (alarmSteps <= twoStarLimit && penaltyCount <= 1)
	{
		stars = 2;
	}
	else
	{
		stars = 1;
	}

	if (hintUsed && stars > 2)
	{
		stars = 2;
	}

	return stars;
}

int ScoreSystem::calculateScore() const
{
	int rawScore = 1000 - 10 * alarmSteps - penaltyPoints + bonusPoints;
	if (rawScore < 0)
	{
		rawScore = 0;
	}
	return rawScore;
}

bool ScoreSystem::loadLeaderboard(const char* fileName)
{
	fstream file;
	file.open(fileName, ios::in);
	if (!file.is_open())
	{
		return false;
	}

	int countFromFile = 0;
	if (!(file >> countFromFile) || countFromFile < 0)
	{
		file.close();
		return false;
	}
	if (countFromFile > MAX_LEADERBOARD_ENTRIES)
	{
		countFromFile = MAX_LEADERBOARD_ENTRIES;
	}

	int loaded = 0;
	for (int i = 0; i < countFromFile; i++)
	{
		LeaderboardEntry entry;
		if (!(file >> entry.playerName >> entry.survivalSeconds >> entry.operationsCompleted >> entry.score >> entry.seed))
		{
			break;
		}
		if (entry.survivalSeconds < 0 || entry.operationsCompleted < 0 || entry.score < 0)
		{
			continue;
		}
		leaderboard[loaded] = entry;
		loaded++;
	}

	leaderboardCount = loaded;
	file.close();
	return true;
}

bool ScoreSystem::saveLeaderboard(const char* fileName) const
{
	fstream file;
	file.open(fileName, ios::out | ios::trunc);
	if (!file.is_open())
	{
		return false;
	}

	file << leaderboardCount << endl;
	for (int i = 0; i < leaderboardCount; i++)
	{
		file << leaderboard[i].playerName << " "
			<< leaderboard[i].survivalSeconds << " "
			<< leaderboard[i].operationsCompleted << " "
			<< leaderboard[i].score << " "
			<< leaderboard[i].seed << endl;
	}

	bool ok = file.good();
	file.close();
	return ok;
}

void ScoreSystem::addLeaderboardEntry(const string& playerName, int survivalSeconds, int operationsCompleted, int score, int seed)
{
	string cleanName = playerName;
	if (cleanName.empty())
	{
		cleanName = "THIEF";
	}
	for (int i = 0; i < static_cast<int>(cleanName.length()); i++)
	{
		if (cleanName[i] == ' ' || cleanName[i] == '\t' || cleanName[i] == '\r' || cleanName[i] == '\n')
		{
			cleanName[i] = '_';
		}
	}

	LeaderboardEntry newEntry(cleanName, survivalSeconds, operationsCompleted, score, seed);

	int insertPos = leaderboardCount;
	for (int i = 0; i < leaderboardCount; i++)
	{
		if (score > leaderboard[i].score ||
			(score == leaderboard[i].score && survivalSeconds > leaderboard[i].survivalSeconds))
		{
			insertPos = i;
			break;
		}
	}

	if (insertPos >= MAX_LEADERBOARD_ENTRIES)
	{
		return;
	}

	if (leaderboardCount < MAX_LEADERBOARD_ENTRIES)
	{
		leaderboardCount++;
	}

	for (int i = leaderboardCount - 1; i > insertPos; i--)
	{
		leaderboard[i] = leaderboard[i - 1];
	}
	leaderboard[insertPos] = newEntry;
}

int ScoreSystem::getLeaderboardCount() const
{
	return leaderboardCount;
}

const LeaderboardEntry* ScoreSystem::getLeaderboardEntry(int index) const
{
	if (index < 0 || index >= leaderboardCount)
	{
		return nullptr;
	}
	return &leaderboard[index];
}
