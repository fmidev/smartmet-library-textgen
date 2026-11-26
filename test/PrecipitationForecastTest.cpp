#include "AreaTools.h"
#include "Dictionary.h"
#include "DictionaryFactory.h"
#include "MessageLogger.h"
#include "PlainTextFormatter.h"
#include "PrecipitationForecast.h"
#include "Sentence.h"
#include "ThunderForecast.h"
#include "WeatherForecast.h"
#include <boost/locale.hpp>
#include <calculator/AnalysisSources.h>
#include <calculator/Settings.h>
#include <calculator/TextGenPosixTime.h>
#include <calculator/WeatherArea.h>
#include <calculator/WeatherPeriod.h>
#include <calculator/WeatherResult.h>
#include <newbase/NFmiSettings.h>
#include <regression/tframe.h>
#include <iostream>
#include <locale>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace std;

namespace PrecipitationForecastTest
{
std::shared_ptr<TextGen::Dictionary> dict;

// ----------------------------------------------------------------------
/*!
 * \brief The precipitation of one hour in one part of the area
 */
// ----------------------------------------------------------------------

struct Hour
{
  float intensity = 0;  // mm/h, both the mean and the maximum of the area
  float showers = 0;    // share of showers in percents
  float sleet = 0;      // share of sleet in percents, the rest is water
};

using Hours = vector<Hour>;

// ----------------------------------------------------------------------
/*!
 * \brief The hourly results of the story for one part of the area
 *
 * The hours start from 2.6.2003 06:00. It rains in the whole area when it rains.
 */
// ----------------------------------------------------------------------

const TextGenPosixTime starttime(2003, 6, 2, 6, 0);

std::shared_ptr<TextGen::weather_forecast_result_container> hourly_results(const Hours& theHours)
{
  using namespace TextGen;

  auto results = std::make_shared<weather_forecast_result_container>();

  auto add = [&results, &theHours](weather_result_data_id id, auto value)
  {
    auto data = std::make_shared<weather_result_data_item_vector>();
    for (size_t i = 0; i < theHours.size(); i++)
    {
      TextGenPosixTime t(starttime);
      t.ChangeByHours(i);
      data->push_back(std::make_shared<WeatherResultDataItem>(
          WeatherPeriod(t, t), WeatherResult(value(theHours[i]), 0), AAMU));
    }
    (*results)[id] = data;
  };

  auto zero = [](const Hour&) { return 0.0F; };
  auto rain = [](const Hour& h) { return h.intensity; };

  add(PRECIPITATION_MAX_DATA, rain);
  add(PRECIPITATION_MEAN_DATA, rain);
  add(PRECIPITATION_EXTENT_DATA, [](const Hour& h) { return h.intensity > 0 ? 100.0F : 0.0F; });
  add(PRECIPITATION_TYPE_DATA, [](const Hour& h) { return h.showers; });
  add(PRECIPITATION_FORM_WATER_DATA,
      [](const Hour& h) { return h.intensity > 0 ? 100 - h.sleet : 0.0F; });
  add(PRECIPITATION_FORM_SLEET_DATA,
      [](const Hour& h) { return h.intensity > 0 ? h.sleet : 0.0F; });
  for (const auto id : {PRECIPITATION_FORM_DRIZZLE_DATA,
                        PRECIPITATION_FORM_SNOW_DATA,
                        PRECIPITATION_FORM_FREEZING_DRIZZLE_DATA,
                        PRECIPITATION_FORM_FREEZING_RAIN_DATA,
                        PRECIPITATION_NORTHEAST_SHARE_DATA,
                        PRECIPITATION_SOUTHEAST_SHARE_DATA,
                        PRECIPITATION_SOUTHWEST_SHARE_DATA,
                        PRECIPITATION_NORTHWEST_SHARE_DATA,
                        PRECIPITATION_POINT_DATA,
                        THUNDER_PROBABILITY_DATA,
                        THUNDER_EXTENT_DATA})
    add(id, zero);

  return results;
}

// ----------------------------------------------------------------------
/*!
 * \brief The precipitation sentence and the additional sentences for the given hours
 *
 * Without coast hours the area has inland points only.
 */
// ----------------------------------------------------------------------

string precipitation_sentence(const Hours& theInlandHours,
                              const Hours& theCoastHours = Hours(),
                              const Hours& theFullHours = Hours())
{
  using namespace TextGen;

  const string var = "precipitationtest";
  const WeatherArea area("25,60");
  const AnalysisSources sources;
  MessageLogger log("PrecipitationForecastTest");

  TextGenPosixTime endtime(starttime);
  endtime.ChangeByHours(theInlandHours.size() - 1);
  const WeatherPeriod period(starttime, endtime);

  wf_story_params params(var, area, period, period, starttime, sources, log);

  params.theDryWeatherLimitWater = DRY_WEATHER_LIMIT_WATER;
  params.theDryWeatherLimitDrizzle = DRY_WEATHER_LIMIT_DRIZZLE;
  params.theDryWeatherLimitSleet = DRY_WEATHER_LIMIT_SLEET;
  params.theDryWeatherLimitSnow = DRY_WEATHER_LIMIT_SNOW;
  params.theWeakPrecipitationLimitWater = WEAK_PRECIPITATION_LIMIT_WATER;
  params.theWeakPrecipitationLimitSleet = WEAK_PRECIPITATION_LIMIT_SLEET;
  params.theWeakPrecipitationLimitSnow = WEAK_PRECIPITATION_LIMIT_SNOW;
  params.theHeavyPrecipitationLimitWater = HEAVY_PRECIPITATION_LIMIT_WATER;
  params.theHeavyPrecipitationLimitSleet = HEAVY_PRECIPITATION_LIMIT_SLEET;
  params.theHeavyPrecipitationLimitSnow = HEAVY_PRECIPITATION_LIMIT_SNOW;
  params.thePrecipitationStormLimit = RAINSTORM_LIMIT;
  params.theMostlyDryWeatherLimit = MOSTLY_DRY_WEATHER_LIMIT;
  params.theInSomePlacesLowerLimit = IN_SOME_PLACES_LOWER_LIMIT;
  params.theInSomePlacesUpperLimit = IN_SOME_PLACES_UPPER_LIMIT;
  params.theInManyPlacesLowerLimit = IN_MANY_PLACES_LOWER_LIMIT;
  params.theInManyPlacesUpperLimit = IN_MANY_PLACES_UPPER_LIMIT;
  params.theFreezingPrecipitationLimit = FREEZING_RAIN_LIMIT;
  params.theThuderNormalExtentMin = 10;
  params.theThuderNormalExtentMax = 40;
  params.theThunderProbabilityMin = 20;
  params.theThunderProbabilityThreshold = 50;

  params.theForecastArea = AreaTools::INLAND_AREA;
  params.theCompleteData[AreaTools::INLAND_AREA] = hourly_results(theInlandHours);
  if (!theCoastHours.empty())
  {
    params.theForecastArea |= AreaTools::COASTAL_AREA | AreaTools::FULL_AREA;
    params.theCompleteData[AreaTools::COASTAL_AREA] = hourly_results(theCoastHours);
    params.theCompleteData[AreaTools::FULL_AREA] = hourly_results(theFullHours);
  }

  ThunderForecast thunder(params);
  params.theThunderForecast = &thunder;
  PrecipitationForecast forecast(params);

  vector<pair<WeatherPeriod, Sentence>> additionalSentences;
  Sentence periodPhrase;
  Sentence sentence = forecast.precipitationSentence(period, periodPhrase, additionalSentences);

  dict->init("fi");
  PlainTextFormatter formatter;
  formatter.dictionary(dict);

  string ret = sentence.realize(formatter);
  for (const auto& additional : additionalSentences)
    ret += " + " + additional.second.realize(formatter);
  return ret;
}

// ----------------------------------------------------------------------
/*!
 * \brief Test the additional sentence on heavy precipitation
 */
// ----------------------------------------------------------------------

void heavyprecipitation()
{
  string result;
  string expected;

  // Continuous rain from 06 to 18, heavy from 12 on

  Hours hours(13, Hour{1, 0, 0});
  for (size_t i = 6; i < hours.size(); i++)
    hours[i].intensity = 5;

  expected = "Sadetta. + Iltapäivällä sade voi olla runsasta.";
  result = precipitation_sentence(hours);
  if (result != expected)
    TEST_FAILED("Heavy rain from noon: got '" + result + "', expected '" + expected + "'");

  // The same with one hour of heavy rain at 08

  hours[2].intensity = 5;

  result = precipitation_sentence(hours);
  if (result != expected)
    TEST_FAILED("Heavy rain at 08 and from noon: got '" + result + "', expected '" + expected +
                "'");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test the precipitation type when the coast and the inland are reported separately
 */
// ----------------------------------------------------------------------

void coastandinland()
{
  string result;
  string expected;

  // Sleet showers inland, continuous rain on the coast. In the whole area
  // 40% of the precipitation is showers and 40% sleet.

  const Hours inland(13, Hour{1, 100, 100});
  const Hours coast(13, Hour{1, 0, 0});
  const Hours full(13, Hour{1, 40, 40});

  expected = "Sisämaassa räntäkuuroja, rannikolla sadetta.";
  result = precipitation_sentence(inland, coast, full);
  if (result != expected)
    TEST_FAILED("Sleet showers inland, rain on the coast: got '" + result + "', expected '" +
                expected + "'");

  // And the other way round

  expected = "Sisämaassa sadetta, rannikolla räntäkuuroja.";
  result = precipitation_sentence(coast, inland, full);
  if (result != expected)
    TEST_FAILED("Rain inland, sleet showers on the coast: got '" + result + "', expected '" +
                expected + "'");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief The actual test driver
 */
// ----------------------------------------------------------------------

class tests : public tframe::tests
{
  //! Overridden message separator
  virtual const char* error_message_prefix() const { return "\n\t"; }
  //! Main test suite
  void test(void)
  {
    TEST(heavyprecipitation);
    TEST(coastandinland);
  }

};  // class tests

}  // namespace PrecipitationForecastTest

int main(void)
{
  boost::locale::generator generator;
  std::locale::global(generator(""));

  NFmiSettings::Init();
  Settings::set(NFmiSettings::ToString());
  Settings::set("textgen::podictionaries", "../po");

  using namespace PrecipitationForecastTest;

  cout << endl << "PrecipitationForecast tests" << endl << "===========================" << endl;

  dict.reset(TextGen::DictionaryFactory::create("multipo"));

  tests t;
  return t.run();
}
