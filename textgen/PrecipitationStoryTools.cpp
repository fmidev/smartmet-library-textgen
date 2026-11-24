// ======================================================================
/*!
 * \file
 * \brief Implementation for namespace TextGen::PrecipitationStoryTools
 */
// ======================================================================
/*!
 * \namespace TextGen::PrecipitationStoryTools
 *
 * \brief Tools for TextGen::PrecipitationStory and similar classes
 *
 * This namespace contains utility functions which are not
 * exclusive for handling precipitation alone. For example,
 * TextGen::WeatherStory most likely has use for these
 * functions.
 */
// ======================================================================

#include "PrecipitationStoryTools.h"
#include "MessageLogger.h"
#include "PositiveRange.h"
#include "Sentence.h"
#include "UnitFactory.h"
#include "ValueAcceptor.h"
#include <calculator/DefaultAcceptor.h>
#include <calculator/GridForecaster.h>
#include <calculator/RangeAcceptor.h>
#include <calculator/Settings.h>
#include <calculator/WeatherFunction.h>
#include <calculator/WeatherParameter.h>
#include <calculator/WeatherResult.h>
#include <calculator/WeatherResultTools.h>
#include <macgyver/Exception.h>
#include <macgyver/StringConversion.h>
#include <newbase/NFmiGlobals.h>
#include <cmath>
#include <memory>
#include <ostream>

using namespace TextGen;
using namespace std;

namespace TextGen
{
namespace
{
// ----------------------------------------------------------------------
/*!
 * \brief Possible combinations of rain types
 */
// ----------------------------------------------------------------------

enum RainType
{
  NONE,
  WATER,
  SLEET,
  WATER_SLEET,
  SNOW,
  SNOW_WATER,
  SNOW_SLEET,
  SNOW_SLEET_WATER
};

// ----------------------------------------------------------------------
/*!
 * \brief Convert booleans to rain type
 */
// ----------------------------------------------------------------------

RainType raintype(bool water, bool sleet, bool snow)
{
  return RainType(snow << 2 | sleet << 1 | water);
}

// Build WATER rain phrase based on strength and shower flag
Sentence water_rain_phrase(bool has_showers, double strength, double weak_limit, double hard_limit)
{
  try
  {
    Sentence s;
    if (has_showers)
    {
      if (strength < weak_limit)
        s << "vahaisia kuuroja";
      else if (strength >= hard_limit)
        s << "voimakkaita kuuroja";
      else
        s << "sadetta";  // "sadekuuroja" prompti puuttuu!
    }
    else
    {
      if (strength < weak_limit)
        s << "heikkoa sadetta";
      else if (strength >= hard_limit)
        s << "runsasta sadetta";
      else
        s << "sadetta";
    }
    return s;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("has_showers", Fmi::to_string(has_showers))
        .addParameter("strength", Fmi::to_string(strength))
        .addParameter("weak_limit", Fmi::to_string(weak_limit))
        .addParameter("hard_limit", Fmi::to_string(hard_limit));
  }
}

// Build SNOW rain phrase based on strength and shower flag
Sentence snow_rain_phrase(bool has_showers, double strength, double weak_limit, double hard_limit)
{
  try
  {
    Sentence s;
    if (has_showers)
    {
      if (strength >= hard_limit)
        s << "sakeita lumikuuroja";
      else
        s << "lumikuuroja";
    }
    else
    {
      if (strength < weak_limit)
        s << "vahaista lumisadetta";
      else if (strength >= hard_limit)
        s << "sakeaa lumisadetta";
      else
        s << "lumisadetta";
    }
    return s;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("has_showers", Fmi::to_string(has_showers))
        .addParameter("strength", Fmi::to_string(strength))
        .addParameter("weak_limit", Fmi::to_string(weak_limit))
        .addParameter("hard_limit", Fmi::to_string(hard_limit));
  }
}

// Build SNOW_WATER or SNOW_SLEET_WATER phrase
Sentence snow_water_rain_phrase(bool has_showers,
                                double strength,
                                double weak_limit,
                                double hard_limit,
                                double water_val,
                                double snow_val)
{
  try
  {
    Sentence s;
    if (has_showers)
    {
      if (strength >= hard_limit)
        s << "voimakkaita kuuroja" << "tai" << "sakeita lumikuuroja";
      else
        s << "vesi-" << "tai" << "lumikuuroja";
    }
    else
    {
      if (strength < weak_limit)
        s << "heikkoa";
      else if (strength >= hard_limit)
        s << "kovaa";
      if (water_val >= snow_val)
        s << "vesi-" << "tai" << "lumisadetta";
      else
        s << "lumi-" << "tai" << "vesisadetta";
    }
    return s;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("has_showers", Fmi::to_string(has_showers))
        .addParameter("strength", Fmi::to_string(strength))
        .addParameter("weak_limit", Fmi::to_string(weak_limit))
        .addParameter("hard_limit", Fmi::to_string(hard_limit))
        .addParameter("water_val", Fmi::to_string(water_val))
        .addParameter("snow_val", Fmi::to_string(snow_val));
  }
}

// Build SNOW_SLEET phrase
Sentence snow_sleet_rain_phrase(bool has_showers,
                                double strength,
                                double weak_limit,
                                double hard_limit,
                                double snow_val,
                                double sleet_val)
{
  try
  {
    Sentence s;
    if (has_showers)
    {
      if (strength >= hard_limit)
        s << "sakeita lumikuuroja" << "tai" << "rantasadetta";
      else
        s << "ranta-" << "tai" << "lumikuuroja";
    }
    else
    {
      if (strength < weak_limit)
        s << "vahaista lumisadetta" << "tai" << "rantasadetta";
      else if (strength >= hard_limit)
        s << "sakeaa lumisadetta" << "tai" << "rantasadetta";
      else
      {
        if (snow_val >= sleet_val)
          s << "lumi-" << "tai" << "rantasadetta";
        else
          s << "ranta-" << "tai" << "lumisadetta";
      }
    }
    return s;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("has_showers", Fmi::to_string(has_showers))
        .addParameter("strength", Fmi::to_string(strength))
        .addParameter("weak_limit", Fmi::to_string(weak_limit))
        .addParameter("hard_limit", Fmi::to_string(hard_limit))
        .addParameter("snow_val", Fmi::to_string(snow_val))
        .addParameter("sleet_val", Fmi::to_string(sleet_val));
  }
}
}  // namespace

namespace PrecipitationStoryTools
{
// ----------------------------------------------------------------------
/*!
 * \brief Generate the generic rain description story
 *
 * \param theSources The analysis sources
 * \param theArea The area to be analyzed
 * \param thePeriod The rainy period to be analyzed
 * \param theVar The control variable
 * \param theDay The day in question
 * \return The rain description story
 */
// ----------------------------------------------------------------------

Sentence rain_phrase(const TextGen::AnalysisSources& theSources,
                     const TextGen::WeatherArea& theArea,
                     const TextGen::WeatherPeriod& thePeriod,
                     const std::string& theVar,
                     int theDay)
{
  try
  {
    Sentence s;
    s << places_phrase(theSources, theArea, thePeriod, theVar, theDay)
      << type_phrase(theSources, theArea, thePeriod, theVar, theDay);
    return s;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("theVar", theVar)
        .addParameter("theDay", Fmi::to_string(theDay));
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Generate the "in some place places" story
 *
 * The used variables are
 * \code
 * ::minrain      = [0-X]    (=0.1)
 * ::places::many = [0-100]  (=90)
 * ::places::some = [0-100]  (=50)
 * \endcode
 *
 * That is,
 *  - If percentage >= 90, then use ""
 *  - If percentage >= 50, then use "in many places"
 *  - Else use "in some places"
 *
 * \param theSources The analysis sources
 * \param theArea The area to be analyzed
 * \param thePeriod The rainy period to be analyzed
 * \param theVar The control variable
 * \param theDay The day in question
 * \return The "in places" description
 */
// ----------------------------------------------------------------------

Sentence places_phrase(const AnalysisSources& theSources,
                       const WeatherArea& theArea,
                       const WeatherPeriod& thePeriod,
                       const string& theVar,
                       int theDay)
{
  try
  {
    MessageLogger log("PrecipitationStoryTools::places_phrase");

    using namespace Settings;

    const int many_places = optional_percentage(theVar + "::places::many", 90);
    const int some_places = optional_percentage(theVar + "::places::some", 50);
    const double minrain = optional_double(theVar + "::minrain", 0.1);

    GridForecaster forecaster;

    RangeAcceptor rainlimits;
    rainlimits.lowerLimit(minrain);

    const string day = std::to_string(theDay);
    WeatherResult result = forecaster.analyze(theVar + "::fake::day" + day + "::places",
                                              theSources,
                                              Precipitation,
                                              Percentage,
                                              Maximum,
                                              theArea,
                                              thePeriod,
                                              DefaultAcceptor(),
                                              DefaultAcceptor(),
                                              rainlimits);

    log << "Precipitation percentage: " << result.value() << '\n';

    WeatherResultTools::checkMissingValue("PrecipitationStoryTools", Precipitation, result);

    Sentence s;
    if (result.value() >= many_places)
      ;
    else if (result.value() >= some_places)
      s << "monin paikoin";
    else
      s << "paikoin";

    return s;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("theVar", theVar)
        .addParameter("theDay", Fmi::to_string(theDay));
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Generate the rain type phrase, including strength
 *
 * The variables used for determining the strength of the
 * precipitation are
 * \code
 * ::weak_limit = [0-X] (=0.3)
 * ::hard_limit = [0-X] (=3.0)
 * \endcode
 *
 * The variables used for determining the rain form are
 * \code
 * ::ignore_limit  = [0-100] (=5)
 * \endcode
 *
 * The variables used for determining the rain type are
 * \code
 * ::shower_limit = [0-100] (=80)
 * \endcode
 *
 * \todo "sadekuuroja" prompti pitaa lisata
 */
// ----------------------------------------------------------------------

Sentence type_phrase(const AnalysisSources& theSources,
                     const WeatherArea& theArea,
                     const WeatherPeriod& thePeriod,
                     const string& theVar,
                     int theDay)
{
  try
  {
    MessageLogger log("PrecipitationStoryTools::type_phrase");

    using namespace Settings;

    const double weak_limit = optional_double(theVar + "::weak_limit", 0.3);
    const double hard_limit = optional_double(theVar + "::hard_limit", 3.0);
    const int ignore_limit = optional_percentage(theVar + "::ignore_limit", 5);
    const int shower_limit = optional_percentage(theVar + "::shower_limit", 80);

    GridForecaster forecaster;
    Sentence sentence;

    const string day = std::to_string(theDay);

    RangeAcceptor waterfilter;
    waterfilter.lowerLimit(0);  // 0 = drizzle
    waterfilter.upperLimit(1);  // 1 = water

    WeatherResult water = forecaster.analyze(theVar + "::fake::day" + day + "::water",
                                             theSources,
                                             PrecipitationForm,
                                             Mean,
                                             Percentage,
                                             theArea,
                                             thePeriod,
                                             DefaultAcceptor(),
                                             DefaultAcceptor(),
                                             waterfilter);

    ValueAcceptor sleetfilter;
    sleetfilter.value(2);  // 2 = sleet
    WeatherResult sleet = forecaster.analyze(theVar + "::fake::day" + day + "::sleet",
                                             theSources,
                                             PrecipitationForm,
                                             Mean,
                                             Percentage,
                                             theArea,
                                             thePeriod,
                                             DefaultAcceptor(),
                                             DefaultAcceptor(),
                                             sleetfilter);

    ValueAcceptor snowfilter;
    snowfilter.value(3);  // 3 = snow
    WeatherResult snow = forecaster.analyze(theVar + "::fake::day" + day + "::snow",
                                            theSources,
                                            PrecipitationForm,
                                            Mean,
                                            Percentage,
                                            theArea,
                                            thePeriod,
                                            DefaultAcceptor(),
                                            DefaultAcceptor(),
                                            snowfilter);

    log << "Water percentage: " << water << '\n';
    log << "Sleet percentage: " << sleet << '\n';
    log << "Snow percentage:  " << snow << '\n';

    ValueAcceptor showerfilter;
    showerfilter.value(2);  // 1=large scale, 2=showers
    WeatherResult showers = forecaster.analyze(theVar + "::fake::day" + day + "::showers",
                                               theSources,
                                               PrecipitationType,
                                               Mean,
                                               Percentage,
                                               theArea,
                                               thePeriod,
                                               DefaultAcceptor(),
                                               DefaultAcceptor(),
                                               showerfilter);

    log << "Shower percentage: " << showers << '\n';

    WeatherResult strength = forecaster.analyze(theVar + "::fake::day" + day + "::strength",
                                                theSources,
                                                Precipitation,
                                                Maximum,
                                                Maximum,
                                                theArea,
                                                thePeriod);

    log << "Precipitation maximum: " << strength << '\n';

    // Safety against weird data. Note that we always assume
    // large scale rain, if for some reason we cannot obtain
    // the type from the data itself. That is, we never assume
    // rain showers.

    if (water.value() == kFloatMissing || sleet.value() == kFloatMissing ||
        snow.value() == kFloatMissing || strength.value() == kFloatMissing)
    {
      sentence << "sadetta";
      return sentence;
    }

    const bool has_water = (water.value() >= ignore_limit);
    const bool has_sleet = (sleet.value() >= ignore_limit);
    const bool has_snow = (snow.value() >= ignore_limit);

    const bool has_showers = (showers.value() != kFloatMissing && showers.value() >= shower_limit);

    const RainType rt = raintype(has_water, has_sleet, has_snow);
    switch (rt)
    {
      case NONE:
        log << "Rain type is NONE\n";
        sentence << "sadetta";
        break;
      case WATER:
        log << "Rain type is WATER\n";
        sentence << water_rain_phrase(has_showers, strength.value(), weak_limit, hard_limit);
        break;
      case SLEET:
        log << "Rain type is SLEET\n";
        sentence << "rantasadetta";
        break;
      case WATER_SLEET:
        log << "Rain type is WATER_SLEET\n";
        if (water.value() >= sleet.value())
          sentence << "vesi-" << "tai" << "rantasadetta";
        else
          sentence << "ranta-" << "tai" << "vesisadetta";
        break;
      case SNOW:
        log << "Rain type is SNOW\n";
        sentence << snow_rain_phrase(has_showers, strength.value(), weak_limit, hard_limit);
        break;
      case SNOW_WATER:
      case SNOW_SLEET_WATER:
        log << (rt == SNOW_WATER ? "Rain type is SNOW_WATER\n" : "Rain type is SNOW_SLEET_WATER\n");
        sentence << snow_water_rain_phrase(
            has_showers, strength.value(), weak_limit, hard_limit, water.value(), snow.value());
        break;
      case SNOW_SLEET:
        log << "Rain type is SNOW_SLEET\n";
        sentence << snow_sleet_rain_phrase(
            has_showers, strength.value(), weak_limit, hard_limit, snow.value(), sleet.value());
        break;
    }

    log << sentence;

    return sentence;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("theVar", theVar)
        .addParameter("theDay", Fmi::to_string(theDay));
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Generate a sum phrase from sum values
 *
 * \param theMinimum The minimum rain sum
 * \param theMaximum The maximum rain sum
 * \param theMean The mean rain sum
 * \param theMinInterval The minimum allowed interval
 * \param theRangeSeparator String separating the numbers
 * \return The sum phrase
 */
// ----------------------------------------------------------------------

Sentence sum_phrase(const WeatherResult& theMinimum,
                    const WeatherResult& theMaximum,
                    const WeatherResult& theMean,
                    int theMinInterval,
                    const string& theRangeSeparator)
{
  try
  {
    Sentence sentence;

    const int minimum = static_cast<int>(round(theMinimum.value()));
    const int maximum = static_cast<int>(round(theMaximum.value()));
    const int mean = static_cast<int>(round(theMean.value()));

    if (minimum == 0 && maximum == 0)
    {
      sentence << 0;
    }
    else if (maximum - minimum < theMinInterval && mean != 0)
    {
      sentence << "noin" << mean;
    }
    else
    {
      sentence << PositiveRange(minimum, maximum, theRangeSeparator);
    }

    sentence << *UnitFactory::create(Millimeters);

    return sentence;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed")
        .addParameter("theMinInterval", Fmi::to_string(theMinInterval))
        .addParameter("theRangeSeparator", theRangeSeparator);
  }
}

}  // namespace PrecipitationStoryTools
}  // namespace TextGen

// ======================================================================
