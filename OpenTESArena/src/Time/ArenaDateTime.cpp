#include <algorithm>

#include "ArenaDateTime.h"
#include "ArenaDateUtils.h"
#include "Clock.h"
#include "../Assets/BinaryAssetLibrary.h"

#include "components/debug/Debug.h"

namespace
{
	int GetMinutesIntoCurrentMonth(ArenaDateMinutes minutes)
	{
		const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
		int minutesIntoMonth;
		ArenaDateUtils::getMonthFromDate(minutes, &minutesIntoMonth, exeData);
		return minutesIntoMonth;
	}

	int GetMinutesIntoCurrentDay(ArenaDateMinutes minutes)
	{
		return GetMinutesIntoCurrentMonth(minutes) % ArenaDateUtils::MINUTES_PER_DAY;
	}

	int GetHoursIntoCurrentDay(ArenaDateMinutes minutes)
	{
		return GetMinutesIntoCurrentDay(minutes) / 60;
	}

	int GetMonthsIntoCurrentYear(ArenaDateMinutes minutes)
	{
		const ExeData &exeData = BinaryAssetLibrary::getInstance().getExeData();
		return ArenaDateUtils::getMonthFromDate(minutes, nullptr, exeData);
	}
}

void ArenaDateTime::init(ArenaDateMinutes minutes, double seconds)
{
	this->minutes = minutes;
	this->seconds = seconds;
	this->isDayChanged = false;
	this->isHourChanged = false;
	this->isMinuteChanged = false;
	this->isSecondChanged = false;
}

void ArenaDateTime::init(ArenaDateMinutes minutes)
{
	this->init(minutes, 0.0);
}

void ArenaDateTime::clear()
{
	this->minutes = 0;
	this->seconds = 0.0;
	this->isDayChanged = false;
	this->isHourChanged = false;
	this->isMinuteChanged = false;
	this->isSecondChanged = false;
}

int ArenaDateTime::getClockHours24() const
{
	return GetHoursIntoCurrentDay(this->minutes);
}

int ArenaDateTime::getClockHours12() const
{
	const int hours24 = this->getClockHours24();
	const int hoursMod = hours24 % 12;
	return (hoursMod == 0) ? 12 : hoursMod;
}

int ArenaDateTime::getClockMinutes() const
{
	return GetMinutesIntoCurrentDay(this->minutes) % 60;
}

int ArenaDateTime::getYear() const
{
	return ArenaDateUtils::INITIAL_YEAR + (this->minutes / ArenaDateUtils::MINUTES_PER_YEAR);
}

int ArenaDateTime::getMonth() const
{
	return GetMonthsIntoCurrentYear(this->minutes);
}

int ArenaDateTime::getDay() const
{
	return GetMinutesIntoCurrentMonth(this->minutes) / ArenaDateUtils::MINUTES_PER_DAY;
}

Clock ArenaDateTime::toClock() const
{
	const double wholeSecondsReal = std::floor(this->seconds);
	const int wholeSeconds = static_cast<int>(wholeSecondsReal);
	const double fractionalSecond = std::max(this->seconds - wholeSecondsReal, 0.0);

	Clock clock;
	clock.init(this->getClockHours24(), this->getClockMinutes(), wholeSeconds, fractionalSecond);
	return clock;
}

double ArenaDateTime::getTimePoint() const
{
	return static_cast<double>(this->minutes * 60) + this->seconds;
}

double ArenaDateTime::getDayPercent() const
{
	const int currentDayMinutes = GetMinutesIntoCurrentDay(this->minutes);
	const double currentDaySeconds = static_cast<double>(currentDayMinutes * 60) + this->seconds;
	return std::clamp(currentDaySeconds / static_cast<double>(ArenaDateUtils::SECONDS_PER_DAY), 0.0, 1.0);
}

bool ArenaDateTime::isAM() const
{
	constexpr int minutesAtNoon = ArenaDateUtils::MINUTES_PER_DAY / 2;
	return GetMinutesIntoCurrentDay(this->minutes) < minutesAtNoon;
}

bool ArenaDateTime::isBefore(const ArenaDateTime &other) const
{
	return this->getTimePoint() < other.getTimePoint();
}

bool ArenaDateTime::isAfter(const ArenaDateTime &other) const
{
	return this->getTimePoint() > other.getTimePoint();
}

void ArenaDateTime::incrementDay()
{
	this->minutes += ArenaDateUtils::MINUTES_PER_DAY;
	this->isMinuteChanged = true;
	this->isHourChanged = true;
	this->isDayChanged = true;
}

void ArenaDateTime::incrementHour()
{
	const int prevDay = this->minutes / ArenaDateUtils::MINUTES_PER_DAY;
	this->minutes += 60;
	const int currentDay = this->minutes / ArenaDateUtils::MINUTES_PER_DAY;

	this->isMinuteChanged = true;
	this->isHourChanged = true;
	this->isDayChanged |= currentDay != prevDay;
}

void ArenaDateTime::incrementMinute()
{
	this->minutes++;
	this->isMinuteChanged = true;
	this->isHourChanged |= (this->minutes % 60) == 0;
	this->isDayChanged |= (this->minutes % ArenaDateUtils::MINUTES_PER_DAY) == 0;
}

void ArenaDateTime::update(double dt)
{
	this->isDayChanged = false;
	this->isHourChanged = false;
	this->isMinuteChanged = false;
	this->isSecondChanged = false;

	const double prevWholeSecondsReal = std::floor(this->seconds);
	const int prevWholeSeconds = static_cast<int>(prevWholeSecondsReal);
	this->seconds += dt;

	const double currentWholeSecondsReal = std::floor(this->seconds);
	const int currentWholeSeconds = static_cast<int>(currentWholeSecondsReal);
	this->isSecondChanged = currentWholeSeconds > prevWholeSeconds;

	const int accumulatedMinutes = currentWholeSeconds / 60;
	if (accumulatedMinutes > 0)
	{
		for (int i = 0; i < accumulatedMinutes; i++)
		{
			this->incrementMinute();
		}

		this->seconds = std::max(this->seconds - prevWholeSecondsReal, 0.0);
	}
}
