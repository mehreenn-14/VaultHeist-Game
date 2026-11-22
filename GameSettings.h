#pragma once
#include <fstream>
#include <string>

struct GameSettings
{
	int musicVolume;
	bool musicEnabled;
	bool sfxEnabled;
	float defaultAnimSpeed;
	bool colorblindBadges;
	bool showTooltips;
	bool unlockAllLevels;
	bool saveResetPending;

	GameSettings()
	{
		musicVolume = 65;
		musicEnabled = true;
		sfxEnabled = true;
		defaultAnimSpeed = 1.0f;
		colorblindBadges = false;
		showTooltips = true;
		unlockAllLevels = false;
		saveResetPending = false;
		load();
	}

	static GameSettings& get()
	{
		static GameSettings instance;
		return instance;
	}

	void clampValues()
	{
		if (musicVolume < 0) musicVolume = 0;
		if (musicVolume > 100) musicVolume = 100;
		if (defaultAnimSpeed < 0.25f) defaultAnimSpeed = 0.25f;
		if (defaultAnimSpeed > 3.0f) defaultAnimSpeed = 3.0f;
	}

	void load(const char* fileName = "settings.dat")
	{
		std::ifstream in(fileName);
		if (!in.is_open()) return;
		std::string key;
		while (in >> key)
		{
			if (key == "musicVolume") in >> musicVolume;
			else if (key == "musicEnabled") { int v = 1; in >> v; musicEnabled = (v != 0); }
			else if (key == "sfxEnabled") { int v = 1; in >> v; sfxEnabled = (v != 0); }
			else if (key == "defaultAnimSpeed") in >> defaultAnimSpeed;
			else if (key == "colorblindBadges") { int v = 0; in >> v; colorblindBadges = (v != 0); }
			else if (key == "showTooltips") { int v = 1; in >> v; showTooltips = (v != 0); }
			else if (key == "unlockAllLevels") { int v = 0; in >> v; unlockAllLevels = (v != 0); }
		}
		clampValues();
	}

	void save(const char* fileName = "settings.dat")
	{
		clampValues();
		std::ofstream out(fileName);
		if (!out.is_open()) return;
		out << "musicVolume " << musicVolume << "\n";
		out << "musicEnabled " << (musicEnabled ? 1 : 0) << "\n";
		out << "sfxEnabled " << (sfxEnabled ? 1 : 0) << "\n";
		out << "defaultAnimSpeed " << defaultAnimSpeed << "\n";
		out << "colorblindBadges " << (colorblindBadges ? 1 : 0) << "\n";
		out << "showTooltips " << (showTooltips ? 1 : 0) << "\n";
		out << "unlockAllLevels " << (unlockAllLevels ? 1 : 0) << "\n";
	}
};
