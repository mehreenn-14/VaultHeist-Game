#pragma once
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <cmath>
#include <string>

const int MAX_LEADERBOARD_ENTRIES = 10;

struct LeaderboardEntry
{
	std::string playerName;
	int survivalSeconds;
	int operationsCompleted;
	int score;
	int seed;

	LeaderboardEntry()
	{
		playerName = "AGENT";
		survivalSeconds = 0;
		operationsCompleted = 0;
		score = 0;
		seed = 0;
	}

	LeaderboardEntry(std::string newName, int newSeconds, int newOps, int newScore, int newSeed)
	{
		playerName = newName;
		survivalSeconds = newSeconds;
		operationsCompleted = newOps;
		score = newScore;
		seed = newSeed;
	}
};

class ScoreSystem
{
	int optimalSteps;
	int alarmCapacity;
	int alarmSteps;
	int penaltyCount;
	int penaltyPoints;
	int bonusPoints;
	bool hintUsed;

	LeaderboardEntry leaderboard[MAX_LEADERBOARD_ENTRIES];
	int leaderboardCount;

public:
	ScoreSystem();
	void resetForLevel(int newOptimalSteps);
	void setAlarmCapacity(int newCapacity);
	void addSteps(int steps);
	void applyWrongRotationPenalty();
	void applyWrongClickPenalty();
	void addBonus(int bonus);
	void markHintUsed();

	int getOptimalSteps() const;
	int getAlarmCapacity() const;
	int getAlarmSteps() const;
	int getPenaltyCount() const;
	int getPenaltyPoints() const;
	int getBonusPoints() const;
	bool isHintUsed() const;

	bool isAlarmFull() const;
	int calculateStars() const;
	int calculateScore() const;

	bool loadLeaderboard(const char* fileName);
	bool saveLeaderboard(const char* fileName) const;
	void addLeaderboardEntry(const std::string& playerName, int survivalSeconds, int operationsCompleted, int score, int seed);
	int getLeaderboardCount() const;
	const LeaderboardEntry* getLeaderboardEntry(int index) const;
};
