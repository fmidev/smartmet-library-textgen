// ======================================================================
/*!
 * \file
 * \brief Implementation of method TextGen::RoadStory::shortrange
 */
// ======================================================================

#include "Delimiter.h"
#include "MessageLogger.h"
#include "NightAndDayPeriodGenerator.h"
#include "Paragraph.h"
#include "PeriodPhraseFactory.h"
#include "RoadStory.h"
#include "Sentence.h"
#include "TemperatureStoryTools.h"
#include "WeatherForecast.h"
#include <calculator/GridForecaster.h>
#include <calculator/Settings.h>
#include <calculator/TextGenPosixTime.h>
#include <calculator/WeatherFunction.h>
#include <calculator/WeatherParameter.h>
#include <calculator/WeatherPeriod.h>
#include <calculator/WeatherResult.h>
#include <macgyver/Exception.h>
#include <newbase/NFmiGlobals.h>
#include <cmath>
#include <ostream>
#include <string>

using namespace TextGen;
using namespace std;

namespace TextGen
{
// ----------------------------------------------------------------------
/*!
 * \brief Generate story on road temperature variations
 *
 * \return The story
 *
 * \see page_roadtemperature_shortrange
 */
// ----------------------------------------------------------------------

Paragraph RoadStory::shortrange() const
{
  try
  {
    MessageLogger log("RoadStory::shortrange");

    using namespace Settings;

    const unsigned int maxperiods = optional_int(itsVar + "::maxperiods", 3);
    const unsigned int mininterval = optional_int(itsVar + "::mininterval", 2);
    const bool interval_zero = optional_bool(itsVar + "::always_interval_zero", false);
    const string rangeseparator = optional_string(itsVar + "::rangeseparator", "...");

    Paragraph paragraph;

    // the day and night periods as documented
    NightAndDayPeriodGenerator generator(itsPeriod, itsVar);

    GridForecaster forecaster;

    Sentence sentence;

    int day = 0;
    int night = 0;

    for (unsigned int p = 1; p <= maxperiods && p <= generator.size(); p++)
    {
      WeatherPeriod period = generator.period(p);

      const bool isday = (period.localEndTime().GetHour() >= period.localStartTime().GetHour());

      // Increase the day/night counters
      if (isday)
        day++;
      else
        night++;

      const string periodstr =
          (isday ? "day" + std::to_string(day) : "night" + std::to_string(night));

      const string fake = itsVar + "::fake::" + periodstr;

      WeatherResult minresult = forecaster.analyze(
          fake + "::minimum", itsSources, RoadTemperature, Minimum, Minimum, itsArea, period);

      WeatherResult meanresult = forecaster.analyze(
          fake + "::mean", itsSources, RoadTemperature, Mean, Mean, itsArea, period);

      WeatherResult maxresult = forecaster.analyze(
          fake + "::maximum", itsSources, RoadTemperature, Maximum, Maximum, itsArea, period);

      // abort generating further periods if the forecast runs out of data
      if (minresult.value() == kFloatMissing || maxresult.value() == kFloatMissing ||
          meanresult.value() == kFloatMissing)
      {
        Sentence s;
        s << "tieto puuttuu";
        paragraph << s;
        log << paragraph;
        return paragraph;
      }
      //	  break;

      log << "Troad Minimum(Minimum) " << periodstr << " = " << minresult << '\n';
      log << "Troad Mean(Minimum) " << periodstr << " = " << meanresult << '\n';
      log << "Troad Maximum(Minimum) " << periodstr << " = " << maxresult << '\n';

      const int tmin = static_cast<int>(round(minresult.value()));
      const int tmax = static_cast<int>(round(maxresult.value()));
      const int tmean = static_cast<int>(round(meanresult.value()));

      // "Tienpintalampotila on iltapaivalla -1...+1 astetta, yolla -3...-1 astetta,
      // huomenna paivalla ..."
      if (p == 1)
      {
        sentence << "tienpintalampotila"
                 << "on";
        std::string phrase =
            get_time_phrase_from_id(get_part_of_the_day_id_large(period), itsVar, false);
        if (phrase.empty())
          phrase = (isday ? PAIVALLA_WORD : YOLLA_WORD);
        sentence << phrase;
      }
      else
      {
        sentence << Delimiter(",");
        if (isday)
          sentence << PeriodPhraseFactory::create("today", itsVar, itsForecastTime, period)
                   << PAIVALLA_WORD;
        else
          sentence << YOLLA_WORD;
      }

      sentence << TemperatureStoryTools::temperature_sentence(
          tmin, tmean, tmax, mininterval, interval_zero, rangeseparator);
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
