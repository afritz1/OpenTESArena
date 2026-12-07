#pragma once

#include <string>

#include "../Assets/ArenaTypes.h"

struct ExeData;

namespace ArenaDateUtils
{
	static constexpr int INITIAL_YEAR = 389;
	static constexpr int MONTHS_PER_YEAR = 12;
	static constexpr int DAYS_PER_MONTH = 30;
	static constexpr int DAYS_PER_WEEK = 7;
	static constexpr ArenaDateMinutes INITIAL_MINUTES = 346320;
	static constexpr int MINUTES_PER_YEAR = 518400;
	static constexpr int MINUTES_PER_DAY = 1440;
	static constexpr int SECONDS_PER_DAY = 86400;

	// Converts the date (in minutes) to the current month, with leftover minutes into the current month.
	int getMonthFromDate(ArenaDateMinutes date, int *outMinutesIntoMonth, const ExeData &exeData);

	// Current year based on total minutes plus initial year.
	int getYear(ArenaDateMinutes date);

	// Zero-based month of year.
	int getMonth(ArenaDateMinutes date, const ExeData &exeData);

	// Zero-based day of month.
	int getDay(ArenaDateMinutes date, const ExeData &exeData);

	// March is 0 (spring).
	int getSeason(ArenaDateMinutes date, const ExeData &exeData);

	ArenaDateMinutes getDateFromModern(int year, int month, int day, const ExeData &exeData);
	ArenaDateMinutes getMonthStartDate(int monthIndex, const ExeData &exeData);

	std::string getDaySuffix(int presentedDay, const ExeData &exeData);
	std::string makeDateString(ArenaDateMinutes date, const ExeData &exeData);
}
