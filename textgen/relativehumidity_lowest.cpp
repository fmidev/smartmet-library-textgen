// ======================================================================
/*!
 * \file
 * \brief Implementation of method TextGen::RelativeHumidityStory::lowest
 */
// ======================================================================

#include "Delimiter.h"
#include "Integer.h"
#include "MessageLogger.h"
#include "Paragraph.h"
#include "PeriodPhraseFactory.h"
#include "RelativeHumidityStory.h"
#include "Sentence.h"
#include "UnitFactory.h"
#include <calculator/GridForecaster.h>
#include <calculator/MathTools.h>
#include <calculator/Settings.h>
#include <calculator/WeatherFunction.h>
#include <calculator/WeatherParameter.h>
#include <calculator/WeatherPeriod.h>
#include <calculator/WeatherPeriodTools.h>
#include <calculator/WeatherResult.h>
#include <calculator/WeatherResultTools.h>
#include <macgyver/Exception.h>
#include <memory>
#include <ostream>
#include <string>

using namespace TextGen;

using namespace std;

namespace TextGen
{
// ----------------------------------------------------------------------
/*!
 * \brief Generate story on lowest relative humidity
 *
 * \return The generated paragraph
 */
// ----------------------------------------------------------------------

Paragraph RelativeHumidityStory::lowest() const
{
  try
  {
    MessageLogger log("RelativeHumidityStory::lowest");

    using MathTools::to_precision;

    Paragraph paragraph;

    const int starthour = Settings::optional_hour(itsVar + "::day::starthour", 0);
    const int endhour = Settings::optional_hour(itsVar + "::day::endhour", 0);

    const int maxstarthour = Settings::optional_hour(itsVar + "::day::maxstarthour", starthour);
    const int minendhour = Settings::optional_hour(itsVar + "::day::minendhour", endhour);

    const int precision = Settings::require_percentage(itsVar + "::precision");

    const int limit_significantly_greater =
        Settings::require_percentage(itsVar + "::comparison::significantly_greater");
    const int limit_significantly_smaller =
        Settings::require_percentage(itsVar + "::comparison::significantly_smaller");
    const int limit_greater = Settings::require_percentage(itsVar + "::comparison::greater");
    const int limit_smaller = Settings::require_percentage(itsVar + "::comparison::smaller");
    const int limit_somewhat_greater =
        Settings::require_percentage(itsVar + "::comparison::somewhat_greater");
    const int limit_somewhat_smaller =
        Settings::require_percentage(itsVar + "::comparison::somewhat_smaller");

    const int days =
        WeatherPeriodTools::countPeriods(itsPeriod, starthour, endhour, maxstarthour, minendhour);

    if (days <= 0)
    {
      log << paragraph;
      return paragraph;
    }

    WeatherPeriod firstperiod =
        WeatherPeriodTools::getPeriod(itsPeriod, 1, starthour, endhour, maxstarthour, minendhour);

    GridForecaster forecaster;

    WeatherResult result = forecaster.analyze(itsVar + "::fake::day1::minimum",
                                              itsSources,
                                              RelativeHumidity,
                                              Minimum,
                                              Minimum,
                                              itsArea,
                                              firstperiod);

    WeatherResultTools::checkMissingValue("relativehumidity_lowest", RelativeHumidity, result);

    log << "RelativeHumidity Minimum(Minimum) for day 1 " << result << '\n';

    const int humidity1 = to_precision(result.value(), precision);

    Sentence sentence;

    sentence << "alin suhteellinen kosteus"
             << "on" << PeriodPhraseFactory::create("today", itsVar, itsForecastTime, firstperiod)
             << Integer(humidity1) << *UnitFactory::create(Percent);

    if (days == 2)
    {
      WeatherPeriod secondperiod =
          WeatherPeriodTools::getPeriod(itsPeriod, 2, starthour, endhour, maxstarthour, minendhour);

      WeatherResult result2 = forecaster.analyze(itsVar + "::fake::day2::minimum",
                                                 itsSources,
                                                 RelativeHumidity,
                                                 Minimum,
                                                 Minimum,
                                                 itsArea,
                                                 secondperiod);

      WeatherResultTools::checkMissingValue("relativehumidity_day", RelativeHumidity, result2);

      log << "RelativeHumidity Minimum(Minimum) for day 2 " << result2 << '\n';

      const int humidity2 = to_precision(result2.value(), precision);

      sentence << Delimiter(",")
               << PeriodPhraseFactory::create("next_day", itsVar, itsForecastTime, secondperiod);
      if (humidity2 - humidity1 >= limit_significantly_greater)
        sentence << "huomattavasti korkeampi";
      else if (humidity2 - humidity1 >= limit_greater)
        sentence << "korkeampi";
      else if (humidity2 - humidity1 >= limit_somewhat_greater)
        sentence << "hieman korkeampi";
      else if (humidity1 - humidity2 >= limit_significantly_smaller)
        sentence << "huomattavasti alempi";
      else if (humidity1 - humidity2 >= limit_smaller)
        sentence << "alempi";
      else if (humidity1 - humidity2 >= limit_somewhat_smaller)
        sentence << "hieman alempi";
      else
        sentence << "sama";
    }

    paragraph << sentence;
    log << paragraph;
    return paragraph;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

}  // namespace TextGen

// ======================================================================
