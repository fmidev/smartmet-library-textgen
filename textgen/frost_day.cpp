// ======================================================================
/*!
 * \file
 * \brief Implementation of method TextGen::FrostStory::day
 */
// ======================================================================

#include "Delimiter.h"
#include "FrostStory.h"
#include "FrostStoryTools.h"
#include "Integer.h"
#include "MessageLogger.h"
#include "Paragraph.h"
#include "PeriodPhraseFactory.h"
#include "Sentence.h"
#include "UnitFactory.h"
#include <calculator/GridForecaster.h>
#include <calculator/HourPeriodGenerator.h>
#include <calculator/MathTools.h>
#include <calculator/Settings.h>
#include <calculator/WeatherArea.h>
#include <calculator/WeatherFunction.h>
#include <calculator/WeatherParameter.h>
#include <calculator/WeatherPeriod.h>
#include <calculator/WeatherResult.h>
#include <calculator/WeatherResultTools.h>
#include <macgyver/Exception.h>
#include <newbase/NFmiGlobals.h>
#include <cstdlib>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

class TextGenPosixTime;

using namespace std;
using namespace TextGen;

namespace TextGen
{
namespace
{
// ----------------------------------------------------------------------
/*!
 * \brief Return a plain frost sentence
 *
 * The sentence is of type "hallan todennakoisyys on yolla 10%".
 */
// ----------------------------------------------------------------------

Sentence plain_frost_sentence(bool isSevere,
                              int theValue,
                              const string& theVar,
                              const TextGenPosixTime& theForecastTime,
                              const WeatherPeriod& thePeriod)
{
  try
  {
    Sentence sentence;
    sentence << (isSevere ? "ankaran hallan todennakoisyys" : "hallan todennakoisyys") << "on"
             << PeriodPhraseFactory::create("tonight", theVar, theForecastTime, thePeriod)
             << Integer(theValue) << *UnitFactory::create(Percent);
    return sentence;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

}  // namespace

// ----------------------------------------------------------------------
/*!
 * \brief Generate story on one night frost
 *
 * \return The generated paragraph
 */
// ----------------------------------------------------------------------

Paragraph FrostStory::day() const
{
  try
  {
    MessageLogger log("FrostStory::day");

    Paragraph paragraph;

    if (!FrostStoryTools::is_frost_season())
    {
      log << "Frost season is not on";
      return paragraph;
    }

    using MathTools::to_precision;

    HourPeriodGenerator generator(itsPeriod, itsVar + "::night");

    // Too late for this night? Return empty story then

    if (generator.size() == 0)
      return paragraph;

    // Too many days is an error

    if (generator.size() != 1)
      throw Fmi::Exception(BCP, "Cannot use frost_day story for periods longer than 1 day");

    // Exactly one period is fine

    WeatherPeriod period = generator.period(1);

    // The options

    const int precision = Settings::optional_percentage(itsVar + "::precision", 10);
    const int severelimit = Settings::optional_percentage(itsVar + "::severe_frost_limit", 10);
    const int normallimit = Settings::optional_percentage(itsVar + "::frost_limit", 10);
    const int obvious_frost = Settings::optional_percentage(itsVar + "::obvious_frost_limit", 90);
    const int coastlimit = Settings::optional_percentage(itsVar + "::coastlimit", 20);

    // Calculate frost probability for the area

    GridForecaster forecaster;

    WeatherResult areafrost = forecaster.analyze(
        itsVar + "::fake::area::frost", itsSources, Frost, Mean, Maximum, itsArea, period);

    WeatherResult areasevere = forecaster.analyze(itsVar + "::fake::area::severe_frost",
                                                  itsSources,
                                                  SevereFrost,
                                                  Mean,
                                                  Maximum,
                                                  itsArea,
                                                  period);

    WeatherResultTools::checkMissingValue("frost_day", Frost, areafrost);
    WeatherResultTools::checkMissingValue("frost_day", SevereFrost, areasevere);

    log << "Frost Mean(Maximum) for area " << areafrost << '\n';
    log << "SevereFrost Mean(Maximum) for area " << areasevere << '\n';

    // Rounded values

    const int areaf = to_precision(areafrost.value(), precision);
    const int areasf = to_precision(areasevere.value(), precision);

    // Abort if the story is meaningless

    if (areaf < normallimit)
    {
      log << "Frost probability is below the required minimum - no story";
      return paragraph;
    }

    if (areasf >= obvious_frost)
    {
      log << "Severe frost probability is above the preset maximum - no story";
      return paragraph;
    }

    // Deduce frost type

    const bool issevere = (areasf >= severelimit);
    const WeatherParameter param = (issevere ? SevereFrost : Frost);

    if (issevere)
      log << "Forecast is severe frost";
    else
      log << "Forecast is not severe frost";

    // Calculate coastal values

    WeatherArea coast = itsArea;
    coast.type(WeatherArea::Coast);

    WeatherResult coastfrost = forecaster.analyze(
        itsVar + "::fake::coast::value", itsSources, param, Mean, Maximum, coast, period);

    // Done if there is no coast

    if (coastfrost.value() == kFloatMissing)
    {
      log << "There is no coastal area";

      paragraph << plain_frost_sentence(
          issevere, issevere ? areasf : areaf, itsVar, itsForecastTime, period);
      log << paragraph;
      return paragraph;
    }

    // Calculate inland values
    WeatherArea inland = itsArea;
    inland.type(WeatherArea::Inland);

    WeatherResult inlandfrost = forecaster.analyze(
        itsVar + "::fake::inland::value", itsSources, param, Mean, Maximum, inland, period);

    // Done if there is no inland

    if (inlandfrost.value() == kFloatMissing)
    {
      log << "There is no inland area";

      paragraph << plain_frost_sentence(
          issevere, issevere ? areasf : areaf, itsVar, itsForecastTime, period);
      log << paragraph;
      return paragraph;
    }

    // We have a coast and inland

    log << "Mean(Maximum) for coast " << coastfrost << '\n';
    log << "Mean(Maximum) for inland " << inlandfrost << '\n';

    // What's the difference between coast and inland?

    const int inlandvalue = to_precision(inlandfrost.value(), precision);
    const int coastvalue = to_precision(coastfrost.value(), precision);

    // No significant difference
    if (abs(inlandvalue - coastvalue) < coastlimit)
    {
      log << "Difference between coast and inland is small";

      paragraph << plain_frost_sentence(
          issevere, issevere ? areasf : areaf, itsVar, itsForecastTime, period);
      log << paragraph;
      return paragraph;
    }

    // Report probabilities separately

    log << "Difference between coast and inland is significant";

    Sentence sentence =
        plain_frost_sentence(issevere, inlandvalue, itsVar, itsForecastTime, period);
    sentence << Delimiter(",") << "rannikolla" << Integer(coastvalue)
             << *UnitFactory::create(Percent);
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
