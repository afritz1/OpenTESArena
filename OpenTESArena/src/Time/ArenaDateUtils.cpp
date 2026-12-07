#include "ArenaDateUtils.h"
#include "../Assets/ExeData.h"

#include "components/debug/Debug.h"
#include "components/utilities/Span.h"

int ArenaDateUtils::getMonthFromDate(ArenaDateMinutes date, int *outMinutesIntoMonth, const ExeData &exeData)
{
	Span<const uint32_t> minutesPerMonth = exeData.calendar.minutesPerMonth;
	int minutesPassedInYear = date % ArenaDateUtils::MINUTES_PER_YEAR;

	int monthIndex = 0;
	while (minutesPassedInYear >= minutesPerMonth[monthIndex])
	{
		minutesPassedInYear -= minutesPerMonth[monthIndex];
		monthIndex++;
	}

	if (outMinutesIntoMonth != nullptr)
	{
		*outMinutesIntoMonth = minutesPassedInYear;
	}

	return monthIndex;
}

int ArenaDateUtils::getYear(ArenaDateMinutes date)
{
	const int year = date / ArenaDateUtils::MINUTES_PER_YEAR;
	return ArenaDateUtils::INITIAL_YEAR + year;
}

int ArenaDateUtils::getMonth(ArenaDateMinutes date, const ExeData &exeData)
{
	return ArenaDateUtils::getMonthFromDate(date, nullptr, exeData);
}

int ArenaDateUtils::getDay(ArenaDateMinutes date, const ExeData &exeData)
{	
	int minutesPassedInMonth;
	ArenaDateUtils::getMonthFromDate(date, &minutesPassedInMonth, exeData);
	return minutesPassedInMonth / ArenaDateUtils::MINUTES_PER_DAY;
}

int ArenaDateUtils::getSeason(ArenaDateMinutes date, const ExeData &exeData)
{
	const int month = ArenaDateUtils::getMonthFromDate(date, nullptr, exeData);
	return ((month + 10) % ArenaDateUtils::MONTHS_PER_YEAR) / 3;
}

ArenaDateMinutes ArenaDateUtils::getDateFromModern(int year, int month, int day, const ExeData &exeData)
{
	const ArenaDateMinutes yearMinutes = (year - ArenaDateUtils::INITIAL_YEAR) * ArenaDateUtils::MINUTES_PER_YEAR;
	const ArenaDateMinutes monthMinutes = ArenaDateUtils::getMonthStartDate(month, exeData);
	const ArenaDateMinutes dayMinutes = day * ArenaDateUtils::MINUTES_PER_DAY;
	return yearMinutes + monthMinutes + dayMinutes;
}

ArenaDateMinutes ArenaDateUtils::getMonthStartDate(int monthIndex, const ExeData &exeData)
{
	Span<const uint32_t> minutesPerMonth = exeData.calendar.minutesPerMonth;

	ArenaDateMinutes date = 0;
	for (int i = 0; i < monthIndex; i++)
	{
		date += minutesPerMonth[i];
	}

	return date;
}

std::string ArenaDateUtils::getDaySuffix(int presentedDay, const ExeData &exeData)
{
	Span<const std::string> suffixes = exeData.calendar.daySuffixes;
	if (presentedDay == 11 || presentedDay == 12 || presentedDay == 13)
	{
		return suffixes[3];
	}

	presentedDay %= 10;

	Span<const int> suffixIndices = exeData.calendar.daySuffixIndices;
	const int suffixIndex = suffixIndices[presentedDay];
	return suffixes[suffixIndex];
}

std::string ArenaDateUtils::makeDateString(ArenaDateMinutes date, const ExeData &exeData)
{
	const Span<const std::string> weekdayNames = exeData.calendar.weekdayNames;
	const Span<const std::string> monthNames = exeData.calendar.monthNames;

	const int day = ArenaDateUtils::getDay(date, exeData);
	const int presentedDay = day + 1;

	int weekday = presentedDay;
	while (weekday >= ArenaDateUtils::DAYS_PER_WEEK)
	{
		weekday -= ArenaDateUtils::DAYS_PER_WEEK;
	}

	const std::string &weekdayString = weekdayNames[weekday];
	const std::string dayString = std::to_string(presentedDay) + ArenaDateUtils::getDaySuffix(presentedDay, exeData);
	const int month = ArenaDateUtils::getMonth(date, exeData);
	const std::string &monthString = monthNames[month];
	const int year = ArenaDateUtils::getYear(date);

	std::string text = exeData.status.date;
	size_t index = text.find("%s");
	text.replace(index, 2, weekdayString);
	index = text.find("%u%s");
	text.replace(index, 4, dayString);
	index = text.find("%s");
	text.replace(index, 2, monthString);
	index = text.find("%d");
	text.replace(index, 2, std::to_string(year));

	return text;
}
