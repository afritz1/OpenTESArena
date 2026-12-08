#pragma once

#include "../Assets/ArenaTypes.h"

struct Clock;

// Represents an exact time point since character start.
struct ArenaDateTime
{
	ArenaDateMinutes minutes; // Total game minutes.
	double seconds; // Applied to minutes every 60 seconds.

	bool isDayChanged;
	bool isHourChanged;
	bool isMinuteChanged;
	bool isSecondChanged;

	constexpr ArenaDateTime(ArenaDateMinutes minutes)
	{
		this->minutes = minutes;
		this->seconds = 0.0;
		this->isDayChanged = false;
		this->isHourChanged = false;
		this->isMinuteChanged = false;
		this->isSecondChanged = false;
	}

	constexpr ArenaDateTime()
	{
		this->minutes = 0;
		this->seconds = 0.0;
		this->isDayChanged = false;
		this->isHourChanged = false;
		this->isMinuteChanged = false;
		this->isSecondChanged = false;
	}

	void init(ArenaDateMinutes minutes, double seconds);
	void init(ArenaDateMinutes minutes);

	void clear();

	// Gets hours in 24-hour format.
	int getClockHours24() const;

	// Gets hours in 12-hour format for AM/PM time.
	int getClockHours12() const;

	// Gets minutes between 0-59.
	int getClockMinutes() const;

	int getYear() const;
	int getMonth() const;
	int getDay() const;
	Clock toClock() const; // For compatibility with existing engine code.

	// Gets exact instant in time as seconds.
	double getTimePoint() const;

	// Gets how far through a day it is (0.0 = 12am, 0.50 = 12pm).
	double getDayPercent() const;

	bool isAM() const;
	bool isBefore(const ArenaDateTime &other) const;
	bool isAfter(const ArenaDateTime &other) const;

	void incrementDay();
	void incrementHour();
	void incrementMinute();
	void update(double dt);
};
