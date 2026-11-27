#include "WeatherForecast.h"
#include "AreaTools.h"
#include "DebugTextFormatter.h"
#include "GlyphContainer.h"
#include "MessageLogger.h"
#include "NightAndDayPeriodGenerator.h"
#include "PeriodPhraseFactory.h"
#include "SeasonTools.h"
#include "Sentence.h"
#include "SubMaskExtractor.h"
#include "TemperatureStoryTools.h"
#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>
#include <calculator/MathTools.h>
#include <calculator/RangeAcceptor.h>
#include <calculator/Settings.h>
#include <calculator/WeatherParameter.h>
#include <calculator/WeatherResult.h>
#include <macgyver/Exception.h>
#include <macgyver/StringConversion.h>
#include <newbase/NFmiIndexMask.h>
#include <newbase/NFmiStringTools.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <vector>

namespace TextGen
{
class AnalysisSources;
}  // namespace TextGen

using namespace std;

namespace TextGen
{
using namespace Settings;
using namespace TemperatureStoryTools;
using namespace AreaTools;

std::string as_string(const GlyphContainer& gc)
{
  DebugTextFormatter dtf;

  return gc.realize(dtf);
}

std::string as_string(const WeatherResult& wr)
{
  std::string ret;

  ret.append("(");
  ret.append(Fmi::to_string(wr.value()));
  ret.append(", ");
  ret.append(Fmi::to_string(wr.error()));
  ret.append(")");

  return ret;
}

std::string as_string(const WeatherPeriod& period)
{
  std::string ret;

  ret.append(period.localStartTime().ToIsoExtendedStr());
  ret.append("...");
  ret.append(period.localEndTime().ToIsoExtendedStr());

  return ret;
}

const char* weather_event_string(weather_event_id theWeatherEventId)
{
  switch (theWeatherEventId)
  {
    case PILVISTYY:
      return PILVISTYVAA_WORD;
    case SELKENEE:
      return SELKENEVAA_WORD;
    case POUTAANTUU:
      return SAA_POUTAANTUU_PHRASE;
    case POUTAANTUU_WHEN_EXTENT_SMALL:
      return "saa poutaantuu kattavuudeltaan suppean sateen jalkeen";
    case SADE_ALKAA:
      return SADE_ALKAA_PHRASE;
    default:
      return "missing weather event";
  }
}

const char* precipitation_form_string(precipitation_form_id thePrecipitationForm)
{
  switch (thePrecipitationForm)
  {
    case WATER_FORM:
      return "WATER";
    case DRIZZLE_FORM:
      return "DRIZZLE";
    case SLEET_FORM:
      return "SLEET";
    case SNOW_FORM:
      return "SNOW";
    case FREEZING_FORM:
      return "FREEZING";
    case WATER_DRIZZLE_FORM:
      return "WATER_DRIZZLE";
    case WATER_SLEET_FORM:
      return "WATER_SLEET";
    case WATER_SNOW_FORM:
      return "WATER_SNOW";
    case WATER_FREEZING_FORM:
      return "WATER_FREEZING";
    case WATER_DRIZZLE_SLEET_FORM:
      return "WATER_DRIZZLE_SLEET";
    case WATER_DRIZZLE_SNOW_FORM:
      return "WATER_DRIZZLE_SNOW";
    case WATER_DRIZZLE_FREEZING_FORM:
      return "WATER_DRIZZLE_FREEZING";
    case WATER_SLEET_SNOW_FORM:
      return "WATER_SLEET_SNOW";
    case WATER_SLEET_FREEZING_FORM:
      return "WATER_SLEET_FREEZING";
    case WATER_SNOW_FREEZING_FORM:
      return "WATER_SNOW_FREEZING";
    case DRIZZLE_SLEET_FORM:
      return "DRIZZLE_SLEET";
    case DRIZZLE_SNOW_FORM:
      return "DRIZZLE_SNOW";
    case DRIZZLE_FREEZING_FORM:
      return "DRIZZLE_FREEZING";
    case DRIZZLE_SLEET_SNOW_FORM:
      return "DRIZZLE_SLEET_SNOW";
    case DRIZZLE_SLEET_FREEZING_FORM:
      return "DRIZZLE_SLEET_FREEZING";
    case DRIZZLE_SNOW_FREEZING_FORM:
      return "DRIZZLE_SNOW_FREEZING";
    case SLEET_SNOW_FORM:
      return "SLEET_SNOW";
    case SLEET_FREEZING_FORM:
      return "SLEET_FREEZING";
    case SLEET_SNOW_FREEZING_FORM:
      return "SLEET_SNOW_FREEZING";
    case SNOW_FREEZING_FORM:
      return "SNOW_FREEZING";
    default:
      return "MISSING_VALUE";
  }
}

const char* precipitation_type_string(precipitation_type thePrecipitationType)
{
  switch (thePrecipitationType)
  {
    case CONTINUOUS:
      return "continuous";
    case SHOWERS:
      return "showers";
    case MISSING_PRECIPITATION_TYPE:
      return "MISSING_PRECIPITATION_TYPE";
    default:
      return "";
  }
}

const char* precipitation_traverse_string(precipitation_traverse_id thePrecipitationTraverseId)
{
  switch (thePrecipitationTraverseId)
  {
    case FROM_SOUTH_TO_NORTH:
      return "etelasta pohjoiseen";
    case FROM_NORTH_TO_SOUTH:
      return "pohjoiseta etelaan";
    case FROM_EAST_TO_WEST:
      return "idasta lanteen";
    case FROM_WEST_TO_EAST:
      return "lannesta itaan";
    case FROM_NORTHEAST_TO_SOUTHWEST:
      return "koillisesta lounaaseen";
    case FROM_SOUTHWEST_TO_NORTHEAST:
      return "lounaasta koilliseen";
    case FROM_NORTHWEST_TO_SOUTHEAST:
      return "luoteesta kaakkoon";
    case FROM_SOUTHEAST_TO_NORTHWEST:
      return "kaakosta luoteeseen";
    case MISSING_TRAVERSE_ID:
      return "ei minnekaan";
    // For some reason g++ wants this even though all enum values are handled above
    default:
      return "";
  }
}

const char* part_of_the_day_string(part_of_the_day_id thePartOfTheDayId)
{
  switch (thePartOfTheDayId)
  {
    case AAMU:
      return "aamu";
    case AAMUPAIVA:
      return "aamupaiva";
    case KESKIPAIVA:
      return "keskipaiva";
    case ILTAPAIVA:
      return "iltapaiva";
    case ILTA:
      return "ilta";
    case ILTAYO:
      return "iltayo";
    case KESKIYO:
      return "keskiyo";
    case AAMUYO:
      return "aamuyo";
    case PAIVA:
      return "paiva";
    case YO:
      return "yo";
    case AAMU_JA_AAMUPAIVA:
      return "aamu ja aamupaiva";
    case ILTAPAIVA_JA_ILTA:
      return "iltapaiva ja ilta";
    case ILTA_JA_ILTAYO:
      return "ilta ja iltayo";
    case ILTAYO_JA_KESKIYO:
      return "iltayo ja keskiyo";
    case KESKIYO_JA_AAMUYO:
      return "keskiyo ja aamu";
    case AAMUYO_JA_AAMU:
      return "aamuyo ja aamu";
    default:
      return "missing";
  }
}

const char* story_part_id_string(story_part_id theStoryPartId)
{
  switch (theStoryPartId)
  {
    case PRECIPITATION_STORY_PART:
      return "precipitation story part";
    case CLOUDINESS_STORY_PART:
      return "cloudiness story part";
    case GETTING_CLOUDY_STORY_PART:
      return "getting cloudy story part";
    case CLEARING_UP_STORY_PART:
      return "clearing up story part";
    case PRECIPITATION_TYPE_CHANGE_STORY_PART:
      return "precipitation type change story part";
    default:
      return "missing story part";
  }
}

part_of_the_day_id get_part_of_the_day_id(const TextGenPosixTime& theTimestamp,
                                          bool ignoreKeskiyo /*= false*/)
{
  // if keskiyö is ignored start aamuyö from midnight
  int aamuyoStart = (ignoreKeskiyo ? KESKIYO_START : AAMUYO_START);

  if (theTimestamp.GetHour() >= AAMU_START && theTimestamp.GetHour() <= AAMU_END)
    return AAMU;

  if (theTimestamp.GetHour() >= AAMUPAIVA_START && theTimestamp.GetHour() <= AAMUPAIVA_END)
    return AAMUPAIVA;

  if (theTimestamp.GetHour() >= ILTA_START && theTimestamp.GetHour() <= ILTA_END)
    return ILTA;

  if (theTimestamp.GetHour() >= ILTAPAIVA_START && theTimestamp.GetHour() <= ILTAPAIVA_END)
    return ILTAPAIVA;

  if (theTimestamp.GetHour() >= ILTAYO_START)
    return ILTAYO;

  if (!ignoreKeskiyo && theTimestamp.GetHour() <= KESKIYO_END)
    return KESKIYO;

  if (theTimestamp.GetHour() >= aamuyoStart && theTimestamp.GetHour() <= AAMUYO_END)
    return AAMUYO;

  return MISSING_PART_OF_THE_DAY_ID;
}

part_of_the_day_id get_part_of_the_day_id_large(const WeatherPeriod& thePeriod)
{
  try
  {
    if (thePeriod.localEndTime().DifferenceInHours(thePeriod.localStartTime()) > 10)
      return MISSING_PART_OF_THE_DAY_ID;

    bool insideSameDay =
        thePeriod.localStartTime().GetJulianDay() == thePeriod.localEndTime().GetJulianDay();
    bool successiveDays = false;
    if (thePeriod.localStartTime().GetYear() == thePeriod.localEndTime().GetYear() - 1)
    {
      successiveDays = thePeriod.localStartTime().GetMonth() == 12 &&
                       thePeriod.localStartTime().GetDay() == 31 &&
                       thePeriod.localEndTime().GetMonth() == 1 &&
                       thePeriod.localEndTime().GetDay() == 1;
    }
    else
    {
      successiveDays =
          thePeriod.localStartTime().GetJulianDay() == thePeriod.localEndTime().GetJulianDay() - 1;
    }

    part_of_the_day_id narrow_id = get_part_of_the_day_id_narrow(thePeriod);

    if (narrow_id != MISSING_PART_OF_THE_DAY_ID)
      return narrow_id;

    // Note that we prefer later periods, the individual periods may overlap

    if (thePeriod.localStartTime().GetHour() >= ILTAYO_START &&
        thePeriod.localStartTime().GetHour() <= ILTAYO_END &&
        thePeriod.localEndTime().GetHour() > KESKIYO_START &&
        thePeriod.localEndTime().GetHour() <= KESKIYO_END && successiveDays)
      return YO;  // ILTAYO_JA_KESKIYO;

    if (thePeriod.localStartTime().GetHour() >= KESKIYO_START &&
        thePeriod.localStartTime().GetHour() <= KESKIYO_END &&
        thePeriod.localEndTime().GetHour() >= AAMUYO_START &&
        thePeriod.localEndTime().GetHour() <= AAMUYO_END && insideSameDay)
      return YO;  // KESKIYO_JA_AAMUYO;

    if ((thePeriod.localStartTime().GetHour() >= ILTA_START &&
         thePeriod.localEndTime().GetHour() <= ILTAYO_END && insideSameDay))
      return ILTA_JA_ILTAYO;

    if (thePeriod.localStartTime().GetHour() >= ILTAPAIVA_START &&
        thePeriod.localEndTime().GetHour() <= ILTA_END && insideSameDay)
      return ILTAPAIVA_JA_ILTA;

    if (thePeriod.localStartTime().GetHour() >= PAIVA_START - 2 &&
        thePeriod.localEndTime().GetHour() <= PAIVA_END && insideSameDay)
      return PAIVA;

    if (thePeriod.localStartTime().GetHour() >= AAMU_START &&
        thePeriod.localEndTime().GetHour() <= AAMUPAIVA_END && insideSameDay)
      return AAMU_JA_AAMUPAIVA;

    if (thePeriod.localStartTime().GetHour() >= AAMUYO_START &&
        thePeriod.localEndTime().GetHour() <= AAMU_END && insideSameDay)
      return AAMUYO_JA_AAMU;

    if (thePeriod.localStartTime().GetHour() >= YO_START &&
        thePeriod.localEndTime().GetHour() <= YO_END && get_period_length(thePeriod) > 3 &&
        successiveDays)
      return YO;

    return MISSING_PART_OF_THE_DAY_ID;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

part_of_the_day_id get_part_of_the_day_id_narrow(const WeatherPeriod& thePeriod,
                                                 bool ignoreKeskiyo /*= false*/)
{
  try
  {
    if (thePeriod.localEndTime().DifferenceInHours(thePeriod.localStartTime()) > 10)
      return MISSING_PART_OF_THE_DAY_ID;

    bool insideSameDay =
        thePeriod.localStartTime().GetJulianDay() == thePeriod.localEndTime().GetJulianDay();
    int startHour = thePeriod.localStartTime().GetHour();
    int endHour = thePeriod.localEndTime().GetHour();
    // if keskiyö is ignored start aamuyö from midnight
    int aamuyoStart = (ignoreKeskiyo ? KESKIYO_START : AAMUYO_START);

    // Cross-midnight iltayö: starts in iltayö and ends at the start of the next period
    if (startHour >= ILTAYO_START && endHour == KESKIYO_START && !insideSameDay)
      return ILTAYO;

    if (!insideSameDay)
      return MISSING_PART_OF_THE_DAY_ID;

    // Same-day checks: more specific ranges are listed first so AAMUPAIVA is preferred
    // over AAMU and AAMUYO over KESKIYO when hour boundaries overlap
    if (startHour >= ILTAYO_START && endHour <= ILTAYO_END)
      return ILTAYO;
    if (startHour >= ILTA_START && endHour <= ILTA_END)
      return ILTA;
    if (startHour >= ILTAPAIVA_START && endHour <= ILTAPAIVA_END)
      return ILTAPAIVA;
    if (startHour >= AAMUPAIVA_START && endHour <= AAMUPAIVA_END)
      return AAMUPAIVA;
    if (startHour >= AAMU_START && endHour <= AAMU_END)
      return AAMU;
    if (startHour >= aamuyoStart && endHour <= AAMUYO_END)
      return AAMUYO;
    if (!ignoreKeskiyo && startHour >= KESKIYO_START && endHour <= KESKIYO_END)
      return KESKIYO;

    return MISSING_PART_OF_THE_DAY_ID;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("ignoreKeskiyo", Fmi::to_string(ignoreKeskiyo));
  }
}

bool is_same_part_of_day(const WeatherPeriod& thePeriod1, const WeatherPeriod& thePeriod2)
{
  try
  {
    part_of_the_day_id id1 = get_part_of_the_day_id_narrow(thePeriod1);
    part_of_the_day_id id2 = get_part_of_the_day_id_narrow(thePeriod2);
    int periodLength1 = get_period_length(thePeriod1);
    int periodLength2 = get_period_length(thePeriod2);
    int period1StartHour = thePeriod1.localStartTime().GetHour();
    int period2StartHour = thePeriod2.localStartTime().GetHour();

    if (id1 == KESKIYO)
      id1 = AAMUYO;
    if (id2 == KESKIYO)
      id2 = AAMUYO;

    if (id1 == id2)
      return true;

    // check spceial cases when previous period ends at the same time as next starts
    if ((id1 == AAMUYO && id2 == AAMU && periodLength1 == 0 && period1StartHour == 6) ||
        (id2 == AAMUYO && id1 == AAMU && periodLength2 == 0 && period2StartHour == 6) ||
        (id1 == AAMU && id2 == AAMUPAIVA && periodLength1 == 0 && period1StartHour == 9) ||
        (id2 == AAMU && id1 == AAMUPAIVA && periodLength2 == 0 && period2StartHour == 9) ||
        (id1 == AAMUPAIVA && id2 == ILTAPAIVA && periodLength1 == 0 && period1StartHour == 12) ||
        (id2 == AAMUPAIVA && id1 == ILTAPAIVA && periodLength2 == 0 && period2StartHour == 12))
      return true;

    return (get_part_of_the_day_id_narrow(thePeriod1) == get_part_of_the_day_id_narrow(thePeriod2));
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

void get_part_of_the_day(part_of_the_day_id thePartOfTheDayId, int& theStartHour, int& theEndHour)
{
  switch (thePartOfTheDayId)
  {
    case AAMU:
    {
      theStartHour = AAMU_START;
      theEndHour = AAMU_END;
      break;
    }
    case AAMUPAIVA:
    {
      theStartHour = AAMUPAIVA_START;
      theEndHour = AAMUPAIVA_END;
      break;
    }
    case ILTAPAIVA:
    {
      theStartHour = ILTAPAIVA_START;
      theEndHour = ILTAPAIVA_END;
      break;
    }
    case ILTA:
    {
      theStartHour = ILTA_START;
      theEndHour = ILTA_END;
      break;
    }
    case ILTAYO:
    {
      theStartHour = ILTAYO_START;
      theEndHour = ILTAYO_END;
      break;
    }
    case KESKIYO:
    {
      theStartHour = KESKIYO_START;
      theEndHour = KESKIYO_END;
      break;
    }
    case AAMUYO:
    {
      theStartHour = AAMUYO_START;
      theEndHour = AAMUYO_END;
      break;
    }
    case PAIVA:
    {
      theStartHour = PAIVA_START;
      theEndHour = PAIVA_END;
      break;
    }
    case YO:
    {
      theStartHour = YO_START;
      theEndHour = YO_END;
      break;
    }
    case AAMU_JA_AAMUPAIVA:
    {
      theStartHour = AAMU_START;
      theEndHour = AAMUPAIVA_END;
      break;
    }
    case ILTAPAIVA_JA_ILTA:
    {
      theStartHour = ILTAPAIVA_START;
      theEndHour = ILTA_END;
      break;
    }
    case ILTA_JA_ILTAYO:
    {
      theStartHour = ILTA_START;
      theEndHour = ILTAYO_END;
      break;
    }
    case ILTAYO_JA_KESKIYO:
    {
      theStartHour = ILTAYO_START;
      theEndHour = KESKIYO_END;
      break;
    }
    case KESKIYO_JA_AAMUYO:
    {
      theStartHour = KESKIYO_START;
      theEndHour = AAMUYO_END;
      break;
    }
    case AAMUYO_JA_AAMU:
    {
      theStartHour = AAMUYO_START;
      theEndHour = AAMU_END;
      break;
    }
    default:
    {
      theStartHour = -1;
      theEndHour = -1;
    }
  }
}

WeatherPeriod intersecting_period(const WeatherPeriod& theWeatherPeriod1,
                                  const WeatherPeriod& theWeatherPeriod2)
{
  try
  {
    if (theWeatherPeriod1.localEndTime() < theWeatherPeriod2.localStartTime() ||
        theWeatherPeriod1.localStartTime() > theWeatherPeriod2.localEndTime())
      return {TextGenPosixTime(1970, 1, 1), TextGenPosixTime(1970, 1, 1)};

    if (is_inside(theWeatherPeriod1.localStartTime(), theWeatherPeriod2) &&
        is_inside(theWeatherPeriod1.localEndTime(), theWeatherPeriod2))
      return theWeatherPeriod1;
    if (is_inside(theWeatherPeriod2.localStartTime(), theWeatherPeriod1) &&
        is_inside(theWeatherPeriod2.localEndTime(), theWeatherPeriod1))
      return theWeatherPeriod2;

    TextGenPosixTime startTime(theWeatherPeriod1.localStartTime() >=
                                       theWeatherPeriod2.localStartTime()
                                   ? theWeatherPeriod1.localStartTime()
                                   : theWeatherPeriod2.localStartTime());
    TextGenPosixTime endTime(theWeatherPeriod1.localEndTime() <= theWeatherPeriod2.localEndTime()
                                 ? theWeatherPeriod1.localEndTime()
                                 : theWeatherPeriod2.localEndTime());

    return {startTime, endTime};
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

namespace
{
WeatherPeriod get_period_for_id(part_of_the_day_id& id, const WeatherPeriod& thePeriod)
{
  try
  {
    TextGenPosixTime startTime = thePeriod.localStartTime();
    TextGenPosixTime endTime = thePeriod.localStartTime();

    switch (id)
    {
      case AAMU:
      {
        startTime.SetHour(6);
        endTime.SetHour(9);
        break;
      }
      case AAMUPAIVA:
      {
        startTime.SetHour(9);
        endTime.SetHour(12);
        break;
      }
      case KESKIPAIVA:
      {
        startTime.SetHour(11);
        endTime.SetHour(13);
        break;
      }
      case ILTAPAIVA:
      {
        startTime.SetHour(12);
        endTime.SetHour(18);
        break;
      }
      case ILTA:
      {
        startTime.SetHour(17);
        endTime.SetHour(22);
        break;
      }
      case ILTAYO:
      {
        startTime.SetHour(21);
        endTime.SetHour(23);
        break;
      }
      case AAMUYO:
      {
        startTime.SetHour(2);
        endTime.SetHour(6);
        break;
      }
      case KESKIYO:
      {
        startTime.SetHour(23);
        endTime.ChangeByDays(1);
        endTime.SetHour(1);
        break;
      }
      default:
        break;
    }

    WeatherPeriod comparePeriod(startTime, endTime);

    return intersecting_period(thePeriod, comparePeriod);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

bool is_keskiyo_phrase(const std::string& phrase)
{
  return (phrase == KESKIYOSTA_ALKAEN_PHRASE || phrase == KESKIYOLLA_WORD);
}
}  // namespace

part_of_the_day_id get_most_relevant_part_of_the_day_id_narrow(const WeatherPeriod& thePeriod)
{
  try
  {
    part_of_the_day_id idLarge = get_part_of_the_day_id_large(thePeriod);

    if (idLarge < PAIVA)
      return idLarge;

    // if long period return id from start
    if (get_period_length(thePeriod) > 6)
    {
      int firstHour = thePeriod.localStartTime().GetHour();
      if (firstHour == 12)
        return ILTAPAIVA;
      if (firstHour == 0)
        return AAMUYO;
      if (firstHour == 17 || firstHour == 18)
        return ILTA;
      if (firstHour == 6)
        return AAMU;

      return get_part_of_the_day_id_narrow(
          WeatherPeriod(thePeriod.localStartTime(), thePeriod.localStartTime()));
    }

    std::vector<int> intersectingHours;
    for (unsigned int i = 0; i <= AAMUYO; i++)
    {
      auto id = static_cast<part_of_the_day_id>(i);
      intersectingHours.push_back(get_period_length(get_period_for_id(id, thePeriod)));
    }

    part_of_the_day_id ret = MISSING_PART_OF_THE_DAY_ID;
    unsigned int maxHoursIndex = 0;
    for (unsigned int i = 0; i <= AAMUYO; i++)
    {
      if (i == 0)
      {
        ret = static_cast<part_of_the_day_id>(i);
        continue;
      }
      auto id = static_cast<part_of_the_day_id>(i);
      if (intersectingHours[id] > intersectingHours[maxHoursIndex])
      {
        ret = static_cast<part_of_the_day_id>(i);
        maxHoursIndex = i;
      }
    }

    return ret;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

std::vector<WeatherPeriod>& dry_gaps()
{
  static thread_local std::vector<WeatherPeriod> gaps;
  return gaps;
}

bool in_dry_gap(const TextGenPosixTime& theTime)
{
  for (const auto& gap : dry_gaps())
    if (theTime > gap.localStartTime() && theTime < gap.localEndTime())
      return true;
  return false;
}

bool is_inside(const WeatherPeriod& theWeatherPeriod1, const WeatherPeriod& theWeatherPeriod2)
{
  return (is_inside(theWeatherPeriod1.localStartTime(), theWeatherPeriod2) &&
          is_inside(theWeatherPeriod1.localEndTime(), theWeatherPeriod2));
}

bool is_inside(const TextGenPosixTime& theTimeStamp, const WeatherPeriod& theWeatherPeriod)
{
  return theTimeStamp >= theWeatherPeriod.localStartTime() &&
         theTimeStamp <= theWeatherPeriod.localEndTime();
}

bool same_period(const WeatherPeriod& theWeatherPeriod1, const WeatherPeriod& theWeatherPeriod2)
{
  return (theWeatherPeriod1.localStartTime() == theWeatherPeriod2.localStartTime() &&
          theWeatherPeriod1.localEndTime() == theWeatherPeriod2.localEndTime());
}

bool is_inside(const TextGenPosixTime& theTimeStamp, part_of_the_day_id thePartOfTheDayId)
{
  try
  {
    int startHour = 0;
    int endHour = 0;
    int timestampHour(theTimeStamp.GetHour());
    get_part_of_the_day(thePartOfTheDayId, startHour, endHour);

    if (endHour == 0)
      return timestampHour >= startHour || endHour == timestampHour;
    if (startHour == 0)
      return timestampHour <= endHour;

    if (thePartOfTheDayId == YO || thePartOfTheDayId == ILTAYO_JA_KESKIYO)
    {
      return timestampHour >= startHour || timestampHour <= endHour;
    }

    return (timestampHour >= startHour && timestampHour <= endHour);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

bool is_inside(const WeatherPeriod& theWeatherPeriod, part_of_the_day_id thePartOfTheDayId)
{
  try
  {
    int numberOfDays(theWeatherPeriod.localEndTime().GetJulianDay() -
                     theWeatherPeriod.localStartTime().GetJulianDay());
    if (theWeatherPeriod.localEndTime().DifferenceInHours(theWeatherPeriod.localStartTime()) > 10)
    {
      return false;
    }
    if (numberOfDays == 1)
    {
      if (thePartOfTheDayId != ILTAYO && thePartOfTheDayId != YO &&
          thePartOfTheDayId != ILTAYO_JA_KESKIYO && thePartOfTheDayId != ILTA_JA_ILTAYO)
        return false;
    }

    if (thePartOfTheDayId == YO && is_inside(theWeatherPeriod.localStartTime(), YO) &&
        is_inside(theWeatherPeriod.localEndTime(), YO))
      return true;
    if (thePartOfTheDayId == ILTAYO_JA_KESKIYO &&
        is_inside(theWeatherPeriod.localStartTime(), ILTAYO_JA_KESKIYO) &&
        is_inside(theWeatherPeriod.localEndTime(), ILTAYO_JA_KESKIYO))
      return true;

    int startHour = 0;
    int endHour = 0;
    get_part_of_the_day(thePartOfTheDayId, startHour, endHour);
    TextGenPosixTime startTimeCompare(theWeatherPeriod.localStartTime());
    TextGenPosixTime endTimeCompare(theWeatherPeriod.localStartTime());

    startTimeCompare.SetHour(startHour);
    startTimeCompare.SetMin(0);
    startTimeCompare.SetSec(0);
    endTimeCompare.SetHour(endHour);
    endTimeCompare.SetMin(0);
    endTimeCompare.SetSec(0);

    if (endHour == 0)
    {
      endTimeCompare.ChangeByDays(1);
    }

    return (theWeatherPeriod.localStartTime() >= startTimeCompare &&
            theWeatherPeriod.localStartTime() <= endTimeCompare &&
            theWeatherPeriod.localEndTime() >= startTimeCompare &&
            theWeatherPeriod.localEndTime() <= endTimeCompare);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

std::string get_time_phrase_from_id(part_of_the_day_id thePartOfTheDayId,
                                    const std::string& theVar,
                                    bool theAlkaenPhrase)
{
  if (!Settings::optional_bool(theVar + "::specify_part_of_the_day", true))
    return {};

  // Each entry: {from_phrase, at_phrase}
  using Pair = std::pair<const char*, const char*>;
  static const std::map<part_of_the_day_id, Pair> phrases = {
      {AAMU, {AAMUSTA_ALKAEN_PHRASE, AAMULLA_WORD}},
      {AAMUPAIVA, {AAMUPAIVASTA_ALKAEN_PHRASE, AAMUPAIVALLA_WORD}},
      {KESKIPAIVA, {KESKIPAIVASTA_ALKAEN_PHRASE, KESKIPAIVALLA_WORD}},
      {ILTA, {ILLASTA_ALKAEN_PHRASE, ILLALLA_WORD}},
      {ILTAPAIVA, {ILTAPAIVASTA_ALKAEN_PHRASE, ILTAPAIVALLA_WORD}},
      {ILTAYO, {ILTAYOSTA_ALKAEN_PHRASE, ILTAYOLLA_WORD}},
      {KESKIYO, {KESKIYOSTA_ALKAEN_PHRASE, KESKIYOLLA_WORD}},
      {AAMUYO, {AAMUYOSTA_ALKAEN_PHRASE, AAMUYOLLA_WORD}},
      {AAMU_JA_AAMUPAIVA, {AAMUSTA_ALKAEN_PHRASE, AAMULLA_JA_AAMUPAIVALLA_PHRASE}},
      {ILTAPAIVA_JA_ILTA, {ILTAPAIVASTA_ALKAEN_PHRASE, ILTAPAIVALLA_JA_ILLALLA_PHRASE}},
      {ILTA_JA_ILTAYO, {ILLASTA_ALKAEN_PHRASE, ILLALLA_JA_ILTAYOLLA_PHRASE}},
      {ILTAYO_JA_KESKIYO, {ILTAYOSTA_ALKAEN_PHRASE, ILTAYOLLA_JA_KESKIYOLLA_PHRASE}},
      {KESKIYO_JA_AAMUYO, {KESKIYOSTA_ALKAEN_PHRASE, KESKIYOLLA_JA_AAMUYOLLA_PHRASE}},
      {AAMUYO_JA_AAMU, {AAMUYOSTA_ALKAEN_PHRASE, AAMUYOLLA_JA_AAMULLA_PHRASE}},
  };

  auto it = phrases.find(thePartOfTheDayId);
  if (it == phrases.end())
    return {};
  return theAlkaenPhrase ? it->second.first : it->second.second;
}

std::string get_narrow_time_phrase(const WeatherPeriod& theWeatherPeriod,
                                   const std::string& theVar,
                                   part_of_the_day_id& thePartOfTheDay,
                                   bool theAlkaenPhrase /*= false*/)
{
  thePartOfTheDay = get_part_of_the_day_id_narrow(theWeatherPeriod);
  return get_time_phrase_from_id(thePartOfTheDay, theVar, theAlkaenPhrase);
}

namespace
{
// Build "day-weekday-words" or just "words" depending on specifyDay
std::string large_daytime_phrase(short weekday, bool specifyDay, const std::string& words)
{
  if (specifyDay)
    return std::to_string(weekday) + "-" + words;
  return words;
}

// Build "weekday-vastaisena yona" or just YOLLA depending on specifyDay
std::string large_night_phrase(short endWeekday, bool specifyDay)
{
  if (specifyDay)
    return std::to_string(endWeekday) + "-vastaisena yona";
  return YOLLA_WORD;
}
}  // namespace

Sentence get_large_time_phrase(const WeatherPeriod& theWeatherPeriod,
                               bool theSpecifyDayFlag,
                               std::string& thePhraseString,
                               part_of_the_day_id& thePartOfTheDay)
{
  try
  {
    Sentence sentence;

    short weekday = theWeatherPeriod.localStartTime().GetWeekday();
    short endWeekday = theWeatherPeriod.localEndTime().GetWeekday();

    if (is_inside(theWeatherPeriod, AAMU_JA_AAMUPAIVA))
    {
      thePhraseString = large_daytime_phrase(
          weekday,
          theSpecifyDayFlag,
          std::string(AAMULLA_WORD) + SPACE_STRING + JA_WORD + SPACE_STRING + AAMUPAIVALLA_WORD);
      thePartOfTheDay = AAMU_JA_AAMUPAIVA;
    }
    else if (is_inside(theWeatherPeriod, ILTAPAIVA_JA_ILTA))
    {
      thePhraseString = large_daytime_phrase(
          weekday,
          theSpecifyDayFlag,
          std::string(ILTAPAIVALLA_WORD) + SPACE_STRING + JA_WORD + SPACE_STRING + ILLALLA_WORD);
      thePartOfTheDay = ILTAPAIVA_JA_ILTA;
    }
    else if (is_inside(theWeatherPeriod, ILTA_JA_ILTAYO))
    {
      thePhraseString = large_daytime_phrase(
          weekday,
          theSpecifyDayFlag,
          std::string(ILLALLA_WORD) + SPACE_STRING + JA_WORD + SPACE_STRING + ILTAYOLLA_WORD);
      thePartOfTheDay = ILTA_JA_ILTAYO;
    }
    else if (is_inside(theWeatherPeriod, ILTAYO_JA_KESKIYO) ||
             is_inside(theWeatherPeriod, KESKIYO_JA_AAMUYO))
    {
      thePhraseString = large_night_phrase(endWeekday, theSpecifyDayFlag);
      thePartOfTheDay = YO;
    }
    else if (is_inside(theWeatherPeriod, AAMUYO_JA_AAMU))
    {
      thePhraseString = large_daytime_phrase(
          weekday,
          theSpecifyDayFlag,
          std::string(AAMUYOLLA_WORD) + SPACE_STRING + JA_WORD + SPACE_STRING + AAMULLA_WORD);
      thePartOfTheDay = AAMUYO_JA_AAMU;
    }
    else if (is_inside(theWeatherPeriod, YO))
    {
      thePhraseString = large_night_phrase(endWeekday, theSpecifyDayFlag);
      thePartOfTheDay = YO;
    }
    else if (is_inside(theWeatherPeriod, PAIVA))
    {
      thePhraseString = large_daytime_phrase(weekday, theSpecifyDayFlag, PAIVALLA_WORD);
      thePartOfTheDay = PAIVA;
    }

    if (!thePhraseString.empty())
      sentence << thePhraseString;

    return sentence;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("theSpecifyDayFlag", Fmi::to_string(theSpecifyDayFlag));
  }
}

std::string parse_time_phrase(short theWeekday,
                              bool theSpecifyDayFlag,
                              const std::string& theTimePhrase)
{
  std::ostringstream oss;

  if (!theTimePhrase.empty())
  {
    if (theWeekday > 0 && theSpecifyDayFlag && !is_keskiyo_phrase(theTimePhrase))
      oss << theWeekday << "-";
    oss << theTimePhrase;
  }

  return oss.str();
}

bool fit_into_narrow_day_part(const WeatherPeriod& thePeriod)
{
  return get_part_of_the_day_id_narrow(thePeriod) != MISSING_PART_OF_THE_DAY_ID;
}

bool fit_into_large_day_part(const WeatherPeriod& thePeriod)
{
  return get_part_of_the_day_id_large(thePeriod) != MISSING_PART_OF_THE_DAY_ID;
}

namespace
{
Sentence resolve_wide_period_phrase(const WeatherPeriod& theWeatherPeriod,
                                    short weekday,
                                    bool theSpecifyDayFlag,
                                    const std::string& theVar,
                                    bool theAlkaenPhrase,
                                    std::string& thePhraseString,
                                    part_of_the_day_id& thePartOfTheDay)
{
  try
  {
    Sentence sentence;

    // Try to shrink period by 1 hour on each end to fit a narrow day-part
    if (theWeatherPeriod.localEndTime().DifferenceInHours(theWeatherPeriod.localStartTime()) > 2)
    {
      TextGenPosixTime startTime(theWeatherPeriod.localStartTime());
      TextGenPosixTime endTime(theWeatherPeriod.localEndTime());
      startTime.ChangeByHours(1);
      endTime.ChangeByHours(-1);
      WeatherPeriod narrowerPeriod(startTime, endTime);

      if (endTime.DifferenceInHours(startTime) <= 4)
      {
        thePhraseString = parse_time_phrase(
            narrowerPeriod.localStartTime().GetWeekday(),
            theSpecifyDayFlag,
            get_narrow_time_phrase(narrowerPeriod, theVar, thePartOfTheDay, theAlkaenPhrase));
        sentence << thePhraseString;
      }

      if (sentence.empty())
      {
        thePartOfTheDay = get_most_relevant_part_of_the_day_id_narrow(theWeatherPeriod);
        thePhraseString = get_time_phrase_from_id(thePartOfTheDay, theVar, theAlkaenPhrase);

        if (!thePhraseString.empty())
        {
          std::stringstream sentence_ss;
          if (theSpecifyDayFlag && !is_keskiyo_phrase(thePhraseString))
            sentence_ss << weekday << "-";
          sentence_ss << thePhraseString;
          if (sentence_ss.str().size() > 2)
          {
            sentence << sentence_ss.str();
            thePhraseString = sentence_ss.str();
          }
        }
        else
        {
          sentence << get_large_time_phrase(
              theWeatherPeriod, theSpecifyDayFlag, thePhraseString, thePartOfTheDay);

          if (sentence.empty())
            sentence << get_large_time_phrase(
                narrowerPeriod, theSpecifyDayFlag, thePhraseString, thePartOfTheDay);
        }
      }
    }
    else
    {
      sentence << get_large_time_phrase(
          theWeatherPeriod, theSpecifyDayFlag, thePhraseString, thePartOfTheDay);
    }

    return sentence;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("theVar", theVar)
        .addParameter("theSpecifyDayFlag", Fmi::to_string(theSpecifyDayFlag))
        .addParameter("theAlkaenPhrase", Fmi::to_string(theAlkaenPhrase));
  }
}
}  // namespace

Sentence get_time_phrase_large(const WeatherPeriod& theWeatherPeriod,
                               bool theSpecifyDayFlag,
                               const std::string& theVar,
                               std::string& thePhraseString,
                               bool theAlkaenPhrase,
                               part_of_the_day_id& thePartOfTheDay)
{
  try
  {
    Sentence sentence;

    if (!Settings::optional_bool(theVar + "::specify_part_of_the_day", true))
      return sentence;

    short weekday = theWeatherPeriod.localStartTime().GetWeekday();

    // If period is within one day and same part of the day, use narrow phrase directly
    if (theWeatherPeriod.localStartTime().GetJulianDay() ==
            theWeatherPeriod.localEndTime().GetJulianDay() &&
        get_part_of_the_day_id(theWeatherPeriod.localStartTime()) ==
            get_part_of_the_day_id(theWeatherPeriod.localEndTime()))
    {
      thePhraseString = parse_time_phrase(
          weekday,
          theSpecifyDayFlag,
          get_narrow_time_phrase(theWeatherPeriod, theVar, thePartOfTheDay, theAlkaenPhrase));
      sentence << thePhraseString;
      return sentence;
    }

    // Try narrow part of the day first (e.g. narrow: iltapäivä; large: iltapäivä ja ilta)
    thePhraseString = parse_time_phrase(
        weekday,
        theSpecifyDayFlag,
        get_narrow_time_phrase(theWeatherPeriod, theVar, thePartOfTheDay, theAlkaenPhrase));
    sentence << thePhraseString;

    if (sentence.empty())
    {
      sentence << resolve_wide_period_phrase(theWeatherPeriod,
                                             weekday,
                                             theSpecifyDayFlag,
                                             theVar,
                                             theAlkaenPhrase,
                                             thePhraseString,
                                             thePartOfTheDay);

      if (sentence.empty() && theAlkaenPhrase)
      {
        thePhraseString = parse_time_phrase(
            weekday,
            theSpecifyDayFlag,
            get_time_phrase(theWeatherPeriod.localStartTime(), theVar, theAlkaenPhrase));
        sentence << thePhraseString;
      }
    }

    return sentence;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("theVar", theVar)
        .addParameter("theSpecifyDayFlag", Fmi::to_string(theSpecifyDayFlag))
        .addParameter("theAlkaenPhrase", Fmi::to_string(theAlkaenPhrase));
  }
}

std::string get_time_phrase(const TextGenPosixTime& theTimestamp,
                            const std::string& theVar,
                            bool theAlkaenPhrase /*= false*/)
{
  if (!Settings::optional_bool(theVar + "::specify_part_of_the_day", true))
    return {};

  // Check most specific range first when time periods overlap at boundaries:
  // ILTAPAIVA beats AAMUPAIVA, AAMUPAIVA beats AAMU, ILTAYO beats ILTA, AAMUYO beats KESKIYO
  if (is_inside(theTimestamp, ILTAPAIVA))
    return (theAlkaenPhrase ? ILTAPAIVASTA_ALKAEN_PHRASE : ILTAPAIVALLA_WORD);
  if (is_inside(theTimestamp, AAMUPAIVA))
    return (theAlkaenPhrase ? AAMUPAIVASTA_ALKAEN_PHRASE : AAMUPAIVALLA_WORD);
  if (is_inside(theTimestamp, AAMU))
    return (theAlkaenPhrase ? AAMUSTA_ALKAEN_PHRASE : AAMULLA_WORD);
  if (is_inside(theTimestamp, ILTAYO))
    return (theAlkaenPhrase ? ILTAYOSTA_ALKAEN_PHRASE : ILTAYOLLA_WORD);
  if (is_inside(theTimestamp, ILTA))
    return (theAlkaenPhrase ? ILLASTA_ALKAEN_PHRASE : ILLALLA_WORD);
  if (is_inside(theTimestamp, AAMUYO))
    return (theAlkaenPhrase ? AAMUYOSTA_ALKAEN_PHRASE : AAMUYOLLA_WORD);
  if (is_inside(theTimestamp, KESKIYO))
    return (theAlkaenPhrase ? KESKIYOSTA_ALKAEN_PHRASE : KESKIYOLLA_WORD);
  return {};
}

Sentence get_direction_phrase(direction_id theDirectionId, bool theAlkaenPhrase /*= false*/)
{
  try
  {
    Sentence sentence;

    switch (theDirectionId)
    {
      case NORTH:
        sentence << (theAlkaenPhrase ? POHJOISESTA_ALKAEN_PHRASE : POHJOISESTA_WORD);
        break;
      case SOUTH:
        sentence << (theAlkaenPhrase ? ETELASTA_ALKAEN_PHRASE : ETELASTA_WORD);
        break;
      case EAST:
        sentence << (theAlkaenPhrase ? IDASTA_ALKAEN_PHRASE : IDASTA_WORD);
        break;
      case WEST:
        sentence << (theAlkaenPhrase ? LANNESTA_ALKAEN_PHRASE : LANNESTA_WORD);
        break;
      case NORTHEAST:
        sentence << (theAlkaenPhrase ? KOILLISESTA_ALKAEN_PHRASE : KOILLISESTA_WORD);
        break;
      case SOUTHEAST:
        sentence << (theAlkaenPhrase ? KAAKOSTA_ALKAEN_PHRASE : KAAKOSTA_WORD);
        break;
      case SOUTHWEST:
        sentence << (theAlkaenPhrase ? LOUNAASTA_ALKAEN_PHRASE : LOUNAASTA_WORD);
        break;
      case NORTHWEST:
        sentence << (theAlkaenPhrase ? LUOTEESTA_ALKAEN_PHRASE : LUOTEESTA_WORD);
        break;
      case NO_DIRECTION:
        break;
    }

    return sentence;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("theAlkaenPhrase", Fmi::to_string(theAlkaenPhrase));
  }
}

int get_period_length(const WeatherPeriod& thePeriod)
{
  return thePeriod.localEndTime().DifferenceInHours(thePeriod.localStartTime());
}

// returns the julian day of the first day period
int get_today_vector(const string& theVariable,
                     const WeatherArea& theArea,
                     const WeatherPeriod& thePeriod,
                     const TextGenPosixTime& theForecastTime,
                     vector<Sentence*>& theTodayVector)
{
  try
  {
    int retval = -1;

    NightAndDayPeriodGenerator generator(thePeriod, theVariable);

    for (unsigned int i = 0; i < generator.size(); i++)
    {
      WeatherPeriod wp(generator.period(i + 1));
      if (i == 0 ||
          generator.period(i).localStartTime().GetJulianDay() != wp.localStartTime().GetJulianDay())
      {
        auto* sentence = new Sentence();
        *sentence << PeriodPhraseFactory::create(
            "today", theVariable, theForecastTime, generator.period(i + 1), theArea);
        theTodayVector.push_back(sentence);

        if (i == 0)
          retval = wp.localStartTime().GetJulianDay();
      }
    }
    return retval;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed").addParameter("theVariable", theVariable);
  }
}

Sentence get_today_phrase(const TextGenPosixTime& theEventTimestamp,
                          const string& theVariable,
                          const WeatherArea& theArea,
                          const WeatherPeriod& thePeriod,
                          const TextGenPosixTime& theForecastTime)
{
  try
  {
    Sentence sentence;

    part_of_the_day_id partOfTheDayId = get_part_of_the_day_id(theEventTimestamp);

    if (partOfTheDayId == KESKIYO && theEventTimestamp.DifferenceInHours(theForecastTime) <= 24)
    {
      return sentence;
    }

    if (partOfTheDayId == KESKIYO || partOfTheDayId == AAMUYO)
    {
      const char* which_day = nullptr;
      if (theEventTimestamp.GetJulianDay() == theForecastTime.GetJulianDay())
        which_day = "tonight";
      else
        which_day = "next_night";

      sentence << PeriodPhraseFactory::create(
          which_day, theVariable, theForecastTime, thePeriod, theArea);
    }
    else
    {
      const char* which_day = nullptr;
      if (theEventTimestamp.GetJulianDay() == theForecastTime.GetJulianDay())
        which_day = "today";
      else
        which_day = "next_day";

      sentence << PeriodPhraseFactory::create(
          which_day, theVariable, theForecastTime, thePeriod, theArea);
    }

    return sentence;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed").addParameter("theVariable", theVariable);
  }
}

void get_precipitation_limit_value(const wf_story_params& theParameters,
                                   unsigned int thePrecipitationForm,
                                   precipitation_intensity_id theIntensityId,
                                   float& theLowerLimit,
                                   float& theUpperLimit)
{
  try
  {
    switch (thePrecipitationForm)
    {
      case WATER_FREEZING_FORM:
      case FREEZING_FORM:
      case WATER_FORM:
      case WATER_DRIZZLE_FREEZING_FORM:
      case WATER_DRIZZLE_FORM:
      case WATER_DRIZZLE_SLEET_FORM:
      case WATER_SLEET_FREEZING_FORM:
      case WATER_SLEET_FORM:
      case WATER_SNOW_FREEZING_FORM:
      case WATER_SNOW_FORM:
      case WATER_DRIZZLE_SNOW_FORM:
      case WATER_SLEET_SNOW_FORM:
      {
        switch (theIntensityId)
        {
          case DRY_WEATHER:
          {
            theLowerLimit = 0;
            theUpperLimit = theParameters.theDryWeatherLimitWater;
            break;
          }
          case WEAK_PRECIPITATION:
          {
            theLowerLimit = theParameters.theDryWeatherLimitWater;
            theUpperLimit = theParameters.theWeakPrecipitationLimitWater;
            break;
          }
          case MODERATE_PRECIPITATION:
          {
            theLowerLimit = theParameters.theWeakPrecipitationLimitWater;
            theUpperLimit = theParameters.theHeavyPrecipitationLimitWater;
            break;
          }
          case HEAVY_PRECIPITATION:
          {
            theLowerLimit = theParameters.theHeavyPrecipitationLimitWater;
            theUpperLimit = 1000.0;
            break;
          }
          default:
            break;
        }
        break;
      }
      case SLEET_FREEZING_FORM:
      case SLEET_FORM:
      case SLEET_SNOW_FREEZING_FORM:
      case SLEET_SNOW_FORM:
      {
        switch (theIntensityId)
        {
          case DRY_WEATHER:
          {
            theLowerLimit = 0;
            theUpperLimit = theParameters.theDryWeatherLimitSleet;
            break;
          }
          case WEAK_PRECIPITATION:
          {
            theLowerLimit = theParameters.theDryWeatherLimitSleet;
            theUpperLimit = theParameters.theWeakPrecipitationLimitSleet;
            break;
          }
          case MODERATE_PRECIPITATION:
          {
            theLowerLimit = theParameters.theWeakPrecipitationLimitSleet;
            theUpperLimit = theParameters.theHeavyPrecipitationLimitSleet;
            break;
          }
          case HEAVY_PRECIPITATION:
          {
            theLowerLimit = theParameters.theHeavyPrecipitationLimitSleet;
            theUpperLimit = 1000.0;
            break;
          }
          default:
            break;
        }
        break;
      }
      case SNOW_FORM:
      case SNOW_FREEZING_FORM:
      {
        switch (theIntensityId)
        {
          case DRY_WEATHER:
          {
            theLowerLimit = 0;
            theUpperLimit = theParameters.theDryWeatherLimitSnow;
            break;
          }
          case WEAK_PRECIPITATION:
          {
            theLowerLimit = theParameters.theDryWeatherLimitSnow;
            theUpperLimit = theParameters.theWeakPrecipitationLimitSnow;
            break;
          }
          case MODERATE_PRECIPITATION:
          {
            theLowerLimit = theParameters.theWeakPrecipitationLimitSnow;
            theUpperLimit = theParameters.theHeavyPrecipitationLimitSnow;
            break;
          }
          case HEAVY_PRECIPITATION:
          {
            theLowerLimit = theParameters.theHeavyPrecipitationLimitSnow;
            theUpperLimit = 1000.0;
            break;
          }
          default:
            break;
        }
        break;
      }
      case DRIZZLE_FORM:
      case DRIZZLE_FREEZING_FORM:
      case DRIZZLE_SLEET_FORM:
      case DRIZZLE_SLEET_FREEZING_FORM:
      case DRIZZLE_SNOW_FREEZING_FORM:
      case DRIZZLE_SNOW_FORM:
      case DRIZZLE_SLEET_SNOW_FORM:
      {
        switch (theIntensityId)
        {
          case DRY_WEATHER:
          {
            theLowerLimit = 0;
            theUpperLimit = theParameters.theDryWeatherLimitDrizzle;
            break;
          }
          case WEAK_PRECIPITATION:
          {
            theLowerLimit = theParameters.theDryWeatherLimitWater;
            theUpperLimit = theParameters.theWeakPrecipitationLimitWater;
            break;
          }
          case MODERATE_PRECIPITATION:
          {
            theLowerLimit = theParameters.theWeakPrecipitationLimitWater;
            theUpperLimit = theParameters.theHeavyPrecipitationLimitWater;
            break;
          }
          case HEAVY_PRECIPITATION:
          {
            theLowerLimit = theParameters.theHeavyPrecipitationLimitWater;
            theUpperLimit = 1000.0;
            break;
          }
          default:
            break;
        }
        break;
      }
      case MISSING_PRECIPITATION_FORM:
      default:
        break;
    }
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("thePrecipitationForm", Fmi::to_string(thePrecipitationForm));
  }
}

void get_dry_and_weak_precipitation_limit(const wf_story_params& theParameters,
                                          unsigned int thePrecipitationForm,
                                          float& theDryWeatherLimit,
                                          float& theWeakPrecipitationLimit)
{
  try
  {
    switch (thePrecipitationForm)
    {
      case WATER_FREEZING_FORM:
      case FREEZING_FORM:
      case WATER_FORM:
      {
        theDryWeatherLimit = theParameters.theDryWeatherLimitWater;
        theWeakPrecipitationLimit = theParameters.theWeakPrecipitationLimitWater;
        break;
      }
      case SLEET_FREEZING_FORM:
      case SLEET_FORM:
      {
        theDryWeatherLimit = theParameters.theDryWeatherLimitSleet;
        theWeakPrecipitationLimit = theParameters.theWeakPrecipitationLimitSleet;
        break;
      }
      case SNOW_FORM:
      case SNOW_FREEZING_FORM:
      {
        theDryWeatherLimit = theParameters.theDryWeatherLimitSnow;
        theWeakPrecipitationLimit = theParameters.theWeakPrecipitationLimitSnow;
        break;
      }
      case DRIZZLE_FORM:
      case DRIZZLE_FREEZING_FORM:
      case WATER_DRIZZLE_FREEZING_FORM:
      case WATER_DRIZZLE_FORM:
      {
        theDryWeatherLimit = theParameters.theDryWeatherLimitDrizzle;
        theWeakPrecipitationLimit = theParameters.theWeakPrecipitationLimitWater;
        break;
      }
      case DRIZZLE_SLEET_FORM:
      case DRIZZLE_SLEET_FREEZING_FORM:
      case WATER_DRIZZLE_SLEET_FORM:
      case WATER_SLEET_FREEZING_FORM:
      case WATER_SLEET_FORM:
      {
        theDryWeatherLimit = theParameters.theDryWeatherLimitSleet;
        theWeakPrecipitationLimit = theParameters.theWeakPrecipitationLimitSleet;
        break;
      }
      case WATER_SNOW_FREEZING_FORM:
      case WATER_SNOW_FORM:
      case DRIZZLE_SNOW_FREEZING_FORM:
      case DRIZZLE_SNOW_FORM:
      case WATER_DRIZZLE_SNOW_FORM:
      case WATER_SLEET_SNOW_FORM:
      case DRIZZLE_SLEET_SNOW_FORM:
      case SLEET_SNOW_FREEZING_FORM:
      case SLEET_SNOW_FORM:
      {
        theDryWeatherLimit = theParameters.theDryWeatherLimitSnow;
        theWeakPrecipitationLimit = theParameters.theWeakPrecipitationLimitSnow;
        break;
      }
      case MISSING_PRECIPITATION_FORM:
      default:
        break;
    }
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("thePrecipitationForm", Fmi::to_string(thePrecipitationForm));
  }
}

namespace
{
precipitation_intensity_id intensity_from_thresholds(float intensity,
                                                    float dryLimit,
                                                    float weakLimit,
                                                    float heavyLimit)
{
  if (intensity < dryLimit)
    return DRY_WEATHER;
  if (intensity < weakLimit)
    return WEAK_PRECIPITATION;
  if (intensity < heavyLimit)
    return MODERATE_PRECIPITATION;
  return HEAVY_PRECIPITATION;
}
}  // namespace

precipitation_intensity_id get_precipitation_intensity_id(unsigned int thePrecipitationForm,
                                                         float thePrecipitationIntensity,
                                                         const wf_story_params& theParameters)
{
  try
  {
    if (thePrecipitationForm & SNOW_FORM)
      return intensity_from_thresholds(thePrecipitationIntensity,
                                       theParameters.theDryWeatherLimitSnow,
                                       theParameters.theWeakPrecipitationLimitSnow,
                                       theParameters.theHeavyPrecipitationLimitSnow);

    if (thePrecipitationForm & SLEET_FORM)
      return intensity_from_thresholds(thePrecipitationIntensity,
                                       theParameters.theDryWeatherLimitSleet,
                                       theParameters.theWeakPrecipitationLimitSleet,
                                       theParameters.theHeavyPrecipitationLimitSleet);

    if (thePrecipitationForm != WATER_DRIZZLE_FORM &&
        (thePrecipitationForm & DRIZZLE_FORM || thePrecipitationForm & FREEZING_FORM))
    {
      if (thePrecipitationIntensity < theParameters.theDryWeatherLimitDrizzle)
        return DRY_WEATHER;
      return MODERATE_PRECIPITATION;
    }

    // water
    return intensity_from_thresholds(thePrecipitationIntensity,
                                     theParameters.theDryWeatherLimitWater,
                                     theParameters.theWeakPrecipitationLimitWater,
                                     theParameters.theHeavyPrecipitationLimitWater);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("thePrecipitationForm", Fmi::to_string(thePrecipitationForm))
        .addParameter("thePrecipitationIntensity", Fmi::to_string(thePrecipitationIntensity));
  }
}

precipitation_form_id get_complete_precipitation_form(const string& /*theVariable*/,
                                                      float thePrecipitationFormWater,
                                                      float thePrecipitationFormDrizzle,
                                                      float thePrecipitationFormSleet,
                                                      float thePrecipitationFormSnow,
                                                      float thePrecipitationFormFreezingRain,
                                                      float thePrecipitationFormFreezingDrizzle)
{
  try
  {
    unsigned int precipitation_form = 0;

    using precipitation_form_type = std::pair<float, precipitation_form_id>;
    precipitation_form_type water(
        thePrecipitationFormWater,
        (thePrecipitationFormWater != kFloatMissing ? WATER_FORM : MISSING_PRECIPITATION_FORM));
    precipitation_form_type drizzle(
        thePrecipitationFormDrizzle,
        (thePrecipitationFormDrizzle != kFloatMissing ? DRIZZLE_FORM : MISSING_PRECIPITATION_FORM));
    precipitation_form_type sleet(
        thePrecipitationFormSleet,
        (thePrecipitationFormSleet != kFloatMissing ? SLEET_FORM : MISSING_PRECIPITATION_FORM));
    precipitation_form_type snow(
        thePrecipitationFormSnow,
        (thePrecipitationFormSnow != kFloatMissing ? SNOW_FORM : MISSING_PRECIPITATION_FORM));
    float freezing_from_value = 0;
    if (thePrecipitationFormFreezingRain != kFloatMissing)
      freezing_from_value += thePrecipitationFormFreezingRain;
    if (thePrecipitationFormFreezingDrizzle != kFloatMissing)
      freezing_from_value += thePrecipitationFormFreezingDrizzle;
    precipitation_form_type freezing(freezing_from_value,
                                     (thePrecipitationFormFreezingRain != kFloatMissing ||
                                              thePrecipitationFormFreezingDrizzle != kFloatMissing
                                          ? FREEZING_FORM
                                          : MISSING_PRECIPITATION_FORM));

    vector<precipitation_form_type> precipitation_forms;
    precipitation_forms.push_back(water);
    precipitation_forms.push_back(drizzle);
    precipitation_forms.push_back(sleet);
    precipitation_forms.push_back(snow);
    precipitation_forms.push_back(freezing);

    // Sort into ascending order
    sort(precipitation_forms.begin(), precipitation_forms.end());

    precipitation_form_id primaryPrecipitationForm =
        (precipitation_forms[4].first != kFloatMissing &&
         precipitation_forms[4].first > PRECIPITATION_FORM_REPORTING_LIMIT)
            ? precipitation_forms[4].second
            : MISSING_PRECIPITATION_FORM;
    precipitation_form_id secondaryPrecipitationForm =
        (precipitation_forms[3].first != kFloatMissing &&
         precipitation_forms[3].first > PRECIPITATION_FORM_REPORTING_LIMIT)
            ? precipitation_forms[3].second
            : MISSING_PRECIPITATION_FORM;
    precipitation_form_id tertiaryPrecipitationForm =
        (precipitation_forms[2].first != kFloatMissing &&
         precipitation_forms[2].first > PRECIPITATION_FORM_REPORTING_LIMIT)
            ? precipitation_forms[2].second
            : MISSING_PRECIPITATION_FORM;

    // TODO: merge drizzle and water in some cases, when sleet is involved ??

    precipitation_form |= primaryPrecipitationForm;
    precipitation_form |= secondaryPrecipitationForm;
    precipitation_form |= tertiaryPrecipitationForm;

    return static_cast<precipitation_form_id>(precipitation_form);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

void get_sub_time_series(const WeatherPeriod& thePeriod,
                         const weather_result_data_item_vector& theSourceVector,
                         weather_result_data_item_vector& theDestinationVector)
{
  try
  {
    for (const auto& item : theSourceVector)
    {
      if (item->thePeriod.localStartTime() >= thePeriod.localStartTime() &&
          item->thePeriod.localEndTime() <= thePeriod.localEndTime())
        theDestinationVector.push_back(item);
    }
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

void get_sub_time_series(const part_of_the_day_id& thePartOfTheDay,
                         const weather_result_data_item_vector& theSourceVector,
                         weather_result_data_item_vector& theDestinationVector)
{
  try
  {
    for (const auto& item : theSourceVector)
    {
      if (item->thePartOfTheDay == thePartOfTheDay)
        theDestinationVector.push_back(item);
    }
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

float get_mean(const weather_result_data_item_vector& theTimeSeries,
               int theStartIndex /*= 0*/,
               int theEndIndex /*= 0*/)
{
  try
  {
    float precipitation_sum = 0.0;
    int counter = 0;
    unsigned int startIndex = theStartIndex > 0 ? theStartIndex : 0;
    unsigned int endIndex = theEndIndex > 0 ? theEndIndex : theTimeSeries.size();

    if (startIndex == endIndex || endIndex < startIndex || endIndex > theTimeSeries.size())
      return kFloatMissing;

    for (unsigned int i = startIndex; i < endIndex; i++)
    {
      if (theTimeSeries[i]->theResult.value() == kFloatMissing)
        continue;
      precipitation_sum += theTimeSeries[i]->theResult.value();
      counter++;
    }

    if ((counter == 0 && !theTimeSeries.empty()) || theTimeSeries.empty())
      return kFloatMissing;
    return precipitation_sum / counter;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("theStartIndex", Fmi::to_string(theStartIndex))
        .addParameter("theEndIndex", Fmi::to_string(theEndIndex));
  }
}

float get_standard_deviation(const weather_result_data_item_vector& theTimeSeries)
{
  try
  {
    float deviation_sum_pow2 = 0.0;
    float mean = get_mean(theTimeSeries);
    int counter = 0;
    for (const auto& theTimeSerie : theTimeSeries)
    {
      if (theTimeSerie->theResult.value() == kFloatMissing)
        continue;
      deviation_sum_pow2 += std::pow(mean - theTimeSerie->theResult.value(), 2);
      counter++;
    }

    return std::sqrt(deviation_sum_pow2 / counter);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

void get_min_max(const weather_result_data_item_vector& theTimeSeries, float& theMin, float& theMax)
{
  try
  {
    theMin = theMax = kFloatMissing;

    for (unsigned int i = 0; i < theTimeSeries.size(); i++)
    {
      if (theTimeSeries[i]->theResult.value() == kFloatMissing)
        continue;
      if (theMin == kFloatMissing)  // first non-missing value
      {
        theMin = theTimeSeries[i]->theResult.value();
        theMax = theTimeSeries[i]->theResult.value();
      }
      else
      {
        if (theMin > theTimeSeries[i]->theResult.value())
          theMin = theTimeSeries[i]->theResult.value();
        else if (theMax < theTimeSeries[i]->theResult.value())
          theMax = theTimeSeries[i]->theResult.value();
      }
    }
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

double get_pearson_coefficient(const weather_result_data_item_vector& theTimeSeries,
                               unsigned int theStartIndex,
                               unsigned int theEndIndex,
                               bool theUseErrorValueFlag /*= false*/)
{
  try
  {
    vector<double> precipitation;

    for (unsigned int i = theStartIndex; i <= theEndIndex; i++)
    {
      if (theUseErrorValueFlag)
        precipitation.push_back(theTimeSeries[i]->theResult.error());
      else
        precipitation.push_back(theTimeSeries[i]->theResult.value());
    }

    return MathTools::pearson_coefficient(precipitation);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("theStartIndex", Fmi::to_string(theStartIndex))
        .addParameter("theEndIndex", Fmi::to_string(theEndIndex))
        .addParameter("theUseErrorValueFlag", Fmi::to_string(theUseErrorValueFlag));
  }
}

Sentence area_specific_sentence(float north,
                                float south,
                                float east,
                                float west,
                                float northEast,
                                float southEast,
                                float southWest,
                                float northWest,
                                bool mostlyFlag /*= true*/)
{
  try
  {
    Sentence sentence;

    area_specific_sentence_id sentenceId = get_area_specific_sentence_id(
        north, south, east, west, northEast, southEast, southWest, northWest, mostlyFlag);

    switch (sentenceId)
    {
      case ALUEEN_POHJOISOSASSA:
      {
        sentence << ALUEEN_POHJOISOSASSA_PHRASE;
        break;
      }
      case ALUEEN_ETELAOSASSA:
      {
        sentence << ALUEEN_ETELAOSASSA_PHRASE;
        break;
      }
      case ALUEEN_ITAOSASSA:
      {
        sentence << ALUEEN_ITAOSASSA_PHRASE;
        break;
      }
      case ALUEEN_LANSIOSASSA:
      {
        sentence << ALUEEN_LANSIOSASSA_PHRASE;
        break;
      }
      case ENIMMAKSEEN_ALUEEN_POHJOISOSASSA:
      {
        sentence << ENIMMAKSEEN_WORD << ALUEEN_POHJOISOSASSA_PHRASE;
        break;
      }
      case ENIMMAKSEEN_ALUEEN_ETELAOSASSA:
      {
        sentence << ENIMMAKSEEN_WORD << ALUEEN_ETELAOSASSA_PHRASE;
        break;
      }
      case ENIMMAKSEEN_ALUEEN_ITAOSASSA:
      {
        sentence << ENIMMAKSEEN_WORD << ALUEEN_ITAOSASSA_PHRASE;
        break;
      }
      case ENIMMAKSEEN_ALUEEN_LANSIOSASSA:
      {
        sentence << ENIMMAKSEEN_WORD << ALUEEN_LANSIOSASSA_PHRASE;
        break;
      }
      default:
        break;
    }

    return sentence;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("mostlyFlag", Fmi::to_string(mostlyFlag));
  }
}

area_specific_sentence_id get_area_specific_sentence_id(float north,
                                                        float south,
                                                        float east,
                                                        float west,
                                                        float /*northEast*/,
                                                        float /*southEast*/,
                                                        float /*southWest*/,
                                                        float /*northWest*/,
                                                        bool mostlyFlag /*= true*/)
{
  if (north >= 98.0)
    return ALUEEN_POHJOISOSASSA;
  if (north >= 95.0 && mostlyFlag)
    return ENIMMAKSEEN_ALUEEN_POHJOISOSASSA;
  if (south >= 98.0)
    return ALUEEN_ETELAOSASSA;
  if (south >= 95.0 && mostlyFlag)
    return ENIMMAKSEEN_ALUEEN_ETELAOSASSA;
  if (east >= 98.0)
    return ALUEEN_ITAOSASSA;
  if (east >= 95.0 && mostlyFlag)
    return ENIMMAKSEEN_ALUEEN_ITAOSASSA;
  if (west >= 98.0)
    return ALUEEN_LANSIOSASSA;
  if (west >= 95.0 && mostlyFlag)
    return ENIMMAKSEEN_ALUEEN_LANSIOSASSA;

  return MISSING_AREA_SPECIFIC_SENTENCE_ID;
}

float get_area_percentage(const std::string& theVar,
                          const WeatherArea& theArea,
                          const TextGen::WeatherArea::Type& theType,
                          const AnalysisSources& theSources,
                          const WeatherPeriod& thePeriod)
{
  try
  {
    if (Settings::isset(theVar))
      return Settings::require_double(theVar);

    WeatherArea maskArea = theArea;
    maskArea.type(theType);
    const WeatherArea& comparisonArea = theArea;

    NFmiIndexMask indexMask;
    NFmiIndexMask comparisonIndexMask;
    RangeAcceptor precipitationlimits;
    precipitationlimits.lowerLimit(0);
    precipitationlimits.upperLimit(1000);
    ExtractMask(theSources, Precipitation, maskArea, thePeriod, precipitationlimits, indexMask);
    ExtractMask(theSources,
                Precipitation,
                comparisonArea,
                thePeriod,
                precipitationlimits,
                comparisonIndexMask);

    if (comparisonIndexMask.empty())
      return 0.0;

    // ARE 2.9.2011: take the intersection before comparing, because the comparison area can be
    // part (northern, southern, eastern, western) part of the full area
    indexMask &= comparisonIndexMask;

    return (static_cast<float>(indexMask.size()) / static_cast<float>(comparisonIndexMask.size())) *
           100.0;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed").addParameter("theVar", theVar);
  }
}

std::string parse_weekday_phrase(short weekday, const std::string& part_of_the_day)
{
  std::ostringstream oss;

  if (weekday > 0 && part_of_the_day != EMPTY_STRING && !part_of_the_day.empty())
    oss << weekday << "-" << part_of_the_day;
  else
    oss << (!part_of_the_day.empty() ? part_of_the_day : EMPTY_STRING);

  return oss.str();
}

Sentence parse_weekday_phrase(short weekday, const Sentence& part_of_the_day)
{
  try
  {
    Sentence sentence;
    Sentence partOfTheDay(part_of_the_day);
    std::ostringstream oss;
    oss << weekday;

    if (weekday > 0 && !(!part_of_the_day.empty()))
      sentence << oss.str() << "-" << partOfTheDay;
    else
    {
      if (part_of_the_day.empty())
        partOfTheDay << EMPTY_STRING;
      sentence << partOfTheDay;
    }

    return sentence;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

WeatherPeriod get_intersection_period(const WeatherPeriod& thePeriod1,
                                      const WeatherPeriod& thePeriod2,
                                      bool& theIntersectionPeriodFound)
{
  try
  {
    int start_year = 0;
    int start_month = 0;
    int start_day = 0;
    int start_hour = 0;
    int end_year = 0;
    int end_month = 0;
    int end_day = 0;
    int end_hour = 0;
    theIntersectionPeriodFound = false;

    if (is_inside(thePeriod1.localStartTime(), thePeriod2) &&
        !is_inside(thePeriod1.localEndTime(), thePeriod2))
    {
      start_year = thePeriod1.localStartTime().GetYear();
      start_month = thePeriod1.localStartTime().GetMonth();
      start_day = thePeriod1.localStartTime().GetDay();
      start_hour = thePeriod1.localStartTime().GetHour();
      end_year = thePeriod2.localEndTime().GetYear();
      end_month = thePeriod2.localEndTime().GetMonth();
      end_day = thePeriod2.localEndTime().GetDay();
      end_hour = thePeriod2.localEndTime().GetHour();
      theIntersectionPeriodFound = true;
    }
    else if (is_inside(thePeriod1.localEndTime(), thePeriod2) &&
             !is_inside(thePeriod1.localStartTime(), thePeriod2))
    {
      start_year = thePeriod2.localStartTime().GetYear();
      start_month = thePeriod2.localStartTime().GetMonth();
      start_day = thePeriod2.localStartTime().GetDay();
      start_hour = thePeriod2.localStartTime().GetHour();
      end_year = thePeriod1.localEndTime().GetYear();
      end_month = thePeriod1.localEndTime().GetMonth();
      end_day = thePeriod1.localEndTime().GetDay();
      end_hour = thePeriod1.localEndTime().GetHour();
      theIntersectionPeriodFound = true;
    }
    else if (is_inside(thePeriod1.localEndTime(), thePeriod2) &&
             is_inside(thePeriod1.localStartTime(), thePeriod2))
    {
      start_year = thePeriod1.localStartTime().GetYear();
      start_month = thePeriod1.localStartTime().GetMonth();
      start_day = thePeriod1.localStartTime().GetDay();
      start_hour = thePeriod1.localStartTime().GetHour();
      end_year = thePeriod1.localEndTime().GetYear();
      end_month = thePeriod1.localEndTime().GetMonth();
      end_day = thePeriod1.localEndTime().GetDay();
      end_hour = thePeriod1.localEndTime().GetHour();
      theIntersectionPeriodFound = true;
    }
    else if (thePeriod1.localStartTime() <= thePeriod2.localStartTime() &&
             thePeriod1.localEndTime() >= thePeriod2.localEndTime())
    {
      start_year = thePeriod2.localStartTime().GetYear();
      start_month = thePeriod2.localStartTime().GetMonth();
      start_day = thePeriod2.localStartTime().GetDay();
      start_hour = thePeriod2.localStartTime().GetHour();
      end_year = thePeriod2.localEndTime().GetYear();
      end_month = thePeriod2.localEndTime().GetMonth();
      end_day = thePeriod2.localEndTime().GetDay();
      end_hour = thePeriod2.localEndTime().GetHour();
      theIntersectionPeriodFound = true;
    }

    if (theIntersectionPeriodFound)
    {
      TextGenPosixTime startTime(start_year, start_month, start_day, start_hour);
      TextGenPosixTime endTime(end_year, end_month, end_day, end_hour);
      WeatherPeriod resultPeriod(startTime, endTime);

      return resultPeriod;
    }

    return thePeriod1;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

split_method split_the_area(const std::string& theVar,
                            const TextGen::WeatherArea& theArea,
                            const TextGen::WeatherPeriod& /*thePeriod*/,
                            const TextGen::AnalysisSources& /*theSources*/,
                            double& theDivisionLine,
                            MessageLogger& theLog)
{
  try
  {
    if (!Settings::isset(theVar + "::areas_to_split"))
      return NO_SPLITTING;

    std::string areasToSplit(require_string(theVar + "::areas_to_split"));
    vector<string> areas = NFmiStringTools::Split(areasToSplit, ",");

    if (std::find(areas.begin(), areas.end(), theArea.name()) == areas.end())
      return NO_SPLITTING;

    std::string split_method_str(
        optional_string("textgen::split_the_area::" + theArea.name() + "::method", EMPTY_STRING));
    boost::trim(split_method_str);

    split_method retval = NO_SPLITTING;
    if (split_method_str.compare(0, strlen(HORIZONTAL_SPLIT_KEY), HORIZONTAL_SPLIT_KEY) == 0)
      retval = HORIZONTAL;
    else if (split_method_str.compare(0, strlen(VERTICAL_SPLIT_KEY), VERTICAL_SPLIT_KEY) == 0)
      retval = VERTICAL;

    if (retval == NO_SPLITTING)
      return NO_SPLITTING;

    Rect areaRect(theArea);
    NFmiPoint centerPoint = areaRect.getCenter();
    size_t valuePos = split_method_str.find(':');
    std::string valueStr(valuePos != string::npos ? split_method_str.substr(valuePos + 1) : "");
    boost::trim(valueStr);

    if (valueStr.empty())
    {
      // no longitude or latitude given -> split in the middle
      theDivisionLine = (retval == HORIZONTAL ? centerPoint.Y() : centerPoint.X());
      return retval;
    }

    double divisionLine = std::stof(valueStr);
    bool validLine =
        (retval == HORIZONTAL ? areaRect.contains(NFmiPoint(centerPoint.X(), divisionLine))
                              : areaRect.contains(NFmiPoint(divisionLine, centerPoint.Y())));

    if (validLine)
    {
      theDivisionLine = divisionLine;
      return retval;
    }

    theLog << "The area " << theArea.name() << " is not split: the given "
           << (retval == HORIZONTAL ? "latitude " : "longitude ") << divisionLine
           << " is out of the area!\n";
    return NO_SPLITTING;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed").addParameter("theVar", theVar);
  }
}

bool test_temperature_split_criterion(const std::string& theVar,
                                      bool morningTemperature,
                                      const TextGen::WeatherArea& theAreaOne,
                                      const TextGen::WeatherArea& theAreaTwo,
                                      const TextGen::WeatherPeriod& thePeriod,
                                      const TextGen::AnalysisSources& theSources,
                                      MessageLogger& theLog)
{
  try
  {
    bool retval = false;

    WeatherResult minAreaOne(kFloatMissing, 0.0);
    WeatherResult maxAreaOne(kFloatMissing, 0.0);
    WeatherResult meanAreaOne(kFloatMissing, 0.0);
    WeatherResult minAreaTwo(kFloatMissing, 0.0);
    WeatherResult maxAreaTwo(kFloatMissing, 0.0);
    WeatherResult meanAreaTwo(kFloatMissing, 0.0);

    // both have same name
    const std::string& nimi(theAreaOne.name());

    std::string split_section_name("textgen::split_the_area::" + nimi);

    if (!Settings::isset(split_section_name + "::method"))
      return false;

    const std::string criterion =
        optional_string(split_section_name + "::criterion", "temperature_difference");
    float difference = 5.0;
    size_t index = criterion.find(':');
    if (index != string::npos)
      difference = std::stof(criterion.substr(index + 1));

    if (morningTemperature)
    {
      morning_temperature(
          theVar, theSources, theAreaOne, thePeriod, minAreaOne, maxAreaOne, meanAreaOne);

      morning_temperature(
          theVar, theSources, theAreaTwo, thePeriod, minAreaTwo, maxAreaTwo, meanAreaTwo);
    }
    else
    {
      afternoon_temperature(
          theVar, theSources, theAreaOne, thePeriod, minAreaOne, maxAreaOne, meanAreaOne);

      afternoon_temperature(
          theVar, theSources, theAreaTwo, thePeriod, minAreaTwo, maxAreaTwo, meanAreaTwo);
    }

    int theMinimumIntAreaOne = static_cast<int>(round(minAreaOne.value()));
    int theMeanIntAreaOne = static_cast<int>(round(meanAreaOne.value()));
    int theMaximumIntAreaOne = static_cast<int>(round(maxAreaOne.value()));
    int theMinimumIntAreaTwo = static_cast<int>(round(minAreaTwo.value()));
    int theMeanIntAreaTwo = static_cast<int>(round(meanAreaTwo.value()));
    int theMaximumIntAreaTwo = static_cast<int>(round(maxAreaTwo.value()));
    const int mininterval = optional_int(theVar + "::mininterval", 2);
    const bool interval_zero = optional_bool(theVar + "::always_interval_zero", false);
    int intervalStartAreaOne = 0;
    int intervalEndAreaOne = 0;
    int intervalStartAreaTwo = 0;
    int intervalEndAreaTwo = 0;

    clamp_temperature(
        theVar,
        SeasonTools::isWinterHalf(thePeriod.localStartTime(), theVar),
        true,
        theMinimumIntAreaOne < theMaximumIntAreaOne ? theMinimumIntAreaOne : theMaximumIntAreaOne,
        theMaximumIntAreaOne > theMinimumIntAreaOne ? theMaximumIntAreaOne : theMinimumIntAreaOne);
    clamp_temperature(
        theVar,
        SeasonTools::isWinterHalf(thePeriod.localStartTime(), theVar),
        true,
        theMinimumIntAreaTwo < theMaximumIntAreaTwo ? theMinimumIntAreaTwo : theMaximumIntAreaTwo,
        theMaximumIntAreaTwo > theMinimumIntAreaTwo ? theMaximumIntAreaTwo : theMinimumIntAreaTwo);

    sort_out_temperature_interval(theMinimumIntAreaOne,
                                  theMeanIntAreaOne,
                                  theMaximumIntAreaOne,
                                  mininterval,
                                  interval_zero,
                                  intervalStartAreaOne,
                                  intervalEndAreaOne,
                                  true);
    sort_out_temperature_interval(theMinimumIntAreaTwo,
                                  theMeanIntAreaTwo,
                                  theMaximumIntAreaTwo,
                                  mininterval,
                                  interval_zero,
                                  intervalStartAreaTwo,
                                  intervalEndAreaTwo,
                                  true);

    bool differentInterval =
        (intervalStartAreaOne != intervalStartAreaTwo || intervalEndAreaOne != intervalEndAreaTwo);
    bool differentMeanTemperature = (abs(meanAreaOne.value() - meanAreaTwo.value()) >= difference);

    retval = (differentInterval && differentMeanTemperature);

    if (morningTemperature)
      theLog << "Morning ";
    else
      theLog << "Afternoon ";
    theLog << "mean temperature in southern part: " << meanAreaOne.value() << '\n';

    if (morningTemperature)
      theLog << "Morning ";
    else
      theLog << "Afternoon ";
    theLog << "mean temperature in northern part: " << meanAreaTwo.value() << '\n';

    theLog << "Mean temperature difference: " << abs(meanAreaOne.value() - meanAreaTwo.value())
           << '\n';

    return retval;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("theVar", theVar)
        .addParameter("morningTemperature", Fmi::to_string(morningTemperature));
  }
}

split_method check_area_splitting(const std::string& theVar,
                                  const TextGen::WeatherArea& theArea,
                                  const TextGen::WeatherPeriod& thePeriod,
                                  const TextGen::AnalysisSources& theSources,
                                  TextGen::WeatherArea& theFirstArea,
                                  TextGen::WeatherArea& theSecondArea,
                                  MessageLogger& theLog)
{
  try
  {
    bool splitCriterionFulfilled = false;

    double divisionLine = 0.0;
    split_method splitMethod =
        split_the_area(theVar, theArea, thePeriod, theSources, divisionLine, theLog);
    if (HORIZONTAL == splitMethod)
    {
      theFirstArea.type(WeatherArea::Southern);
      theSecondArea.type(WeatherArea::Northern);
      theFirstArea.setLatitudeDivisionLine(divisionLine);
      theSecondArea.setLatitudeDivisionLine(divisionLine);
    }
    else if (VERTICAL == splitMethod)
    {
      theFirstArea.type(WeatherArea::Western);
      theSecondArea.type(WeatherArea::Eastern);
      theFirstArea.setLongitudeDivisionLine(divisionLine);
      theSecondArea.setLongitudeDivisionLine(divisionLine);
    }

    if (NO_SPLITTING != splitMethod)
    {
      // TODO: this is not good way of deciding if it is morning/afternoon
      splitCriterionFulfilled =
          test_temperature_split_criterion(theVar,
                                           theVar.find("morning") != string::npos,
                                           theFirstArea,
                                           theSecondArea,
                                           thePeriod,
                                           theSources,
                                           theLog);

      if (splitCriterionFulfilled)
      {
        if (HORIZONTAL == splitMethod)
        {
          theLog << "The area " << theArea.name() << " is split horizontally at "
                 << abs(divisionLine) << (divisionLine < 0.0 ? " S" : " N") << '\n';
        }
        else if (VERTICAL == splitMethod)
          theLog << "The area " << theArea.name() << " is split vertically at " << abs(divisionLine)
                 << (divisionLine < 0.0 ? " E" : " W") << '\n';
      }
      else
      {
        splitMethod = NO_SPLITTING;

        theLog << "The area " << theArea.name()
               << " is not split: temperature criterion not fulfilled!\n";
      }
    }

    return splitMethod;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed").addParameter("theVar", theVar);
  }
}

}  // namespace TextGen
