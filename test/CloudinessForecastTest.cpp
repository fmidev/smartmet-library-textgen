#include "AreaTools.h"
#include "CloudinessForecast.h"
#include "Dictionary.h"
#include "DictionaryFactory.h"
#include "MessageLogger.h"
#include "PlainTextFormatter.h"
#include "Sentence.h"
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

using namespace std;

namespace CloudinessForecastTest
{
std::shared_ptr<TextGen::Dictionary> dict;

// ----------------------------------------------------------------------
/*!
 * \brief Hourly data with a constant value for the hours of the period
 */
// ----------------------------------------------------------------------

std::shared_ptr<TextGen::weather_forecast_result_container> cloudiness_data(
    const TextGen::WeatherPeriod& thePeriod, float theCloudiness)
{
  using namespace TextGen;

  auto data = std::make_shared<weather_result_data_item_vector>();

  for (TextGenPosixTime t = thePeriod.localStartTime(); t.IsLessThan(thePeriod.localEndTime());)
  {
    t.ChangeByHours(1);
    data->push_back(std::make_shared<WeatherResultDataItem>(
        WeatherPeriod(t, t), WeatherResult(theCloudiness, 0), AAMU));
  }

  auto results = std::make_shared<weather_forecast_result_container>();
  (*results)[CLOUDINESS_DATA] = data;
  return results;
}

// ----------------------------------------------------------------------
/*!
 * \brief The cloudiness sentence for the given coast and inland cloudiness
 */
// ----------------------------------------------------------------------

string cloudiness_sentence(float theCoastCloudiness,
                           float theInlandCloudiness,
                           const string& thePeriodPhrase,
                           const string& theLanguage)
{
  using namespace TextGen;

  const string var = "cloudinesstest";
  const WeatherArea area("25,60");
  const AnalysisSources sources;
  MessageLogger log("CloudinessForecastTest");

  const TextGenPosixTime starttime(2003, 6, 2, 6, 0);
  const TextGenPosixTime endtime(2003, 6, 2, 18, 0);
  const WeatherPeriod period(starttime, endtime);

  wf_story_params params(var, area, period, period, starttime, sources, log);
  params.theForecastArea = AreaTools::INLAND_AREA | AreaTools::COASTAL_AREA | AreaTools::FULL_AREA;
  params.theCoastalAndInlandTogetherFlag = false;
  params.theClearSkyUpperLimit = SELKEA_UPPER_LIMIT;
  params.theAlmostClearSkyUpperLimit = MELKEIN_SELKEA_UPPER_LIMIT;
  params.thePartlyCloudySkyUpperLimit = PUOLIPILVISTA_UPPER_LIMIT;
  params.theMostlyCloudySkyUpperLimit = VERRATTAIN_PILVISTA_UPPER_LIMIT;

  params.theCompleteData[AreaTools::COASTAL_AREA] = cloudiness_data(period, theCoastCloudiness);
  params.theCompleteData[AreaTools::INLAND_AREA] = cloudiness_data(period, theInlandCloudiness);
  params.theCompleteData[AreaTools::FULL_AREA] =
      cloudiness_data(period, (theCoastCloudiness + theInlandCloudiness) / 2);

  CloudinessForecast forecast(params);

  Sentence periodPhrase;
  if (!thePeriodPhrase.empty())
    periodPhrase << thePeriodPhrase;

  Sentence sentence = forecast.cloudinessSentence(period, false, periodPhrase, false);

  dict->init(theLanguage);
  PlainTextFormatter formatter;
  formatter.dictionary(dict);
  return sentence.realize(formatter);
}

// ----------------------------------------------------------------------
/*!
 * \brief Test CloudinessForecast::cloudinessSentence when the coast and the inland differ
 */
// ----------------------------------------------------------------------

void cloudinesssentence()
{
  string result;
  string expected;

  // The same cloudiness everywhere

  result = cloudiness_sentence(100, 100, "huomenna", "fi");
  expected = "Huomenna sää on pilvinen.";
  if (result != expected)
    TEST_FAILED("Cloudy: got '" + result + "', expected '" + expected + "'");

  // Cloudy on the coast and clear inland: each area is named once

  result = cloudiness_sentence(100, 2, "huomenna", "fi");
  expected = "Huomenna rannikolla sää on pilvinen, sisämaassa selkeä.";
  if (result != expected)
    TEST_FAILED("Cloudy coast, clear inland: got '" + result + "', expected '" + expected + "'");

  result = cloudiness_sentence(100, 2, "", "fi");
  expected = "Rannikolla sää on pilvinen, sisämaassa sää on selkeä.";
  if (result != expected)
    TEST_FAILED("Cloudy coast, clear inland without a period phrase: got '" + result +
                "', expected '" + expected + "'");

  result = cloudiness_sentence(2, 100, "huomenna", "en");
  expected = "Tomorrow the weather is clear on the coastal area, inlands cloudy.";
  if (result != expected)
    TEST_FAILED("Clear coast, cloudy inland: got '" + result + "', expected '" + expected + "'");

  result = cloudiness_sentence(100, 2, "huomenna", "sv");
  expected = "I morgon är vädret molnigt vid kusten, i inlandet klart.";
  if (result != expected)
    TEST_FAILED("Cloudy coast, clear inland in Swedish: got '" + result + "', expected '" +
                expected + "'");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test CloudinessForecast with a period of two hours
 *
 * The weather event search must not index past the end of a short data vector
 */
// ----------------------------------------------------------------------

void shortperiod()
{
  using namespace TextGen;

  const string var = "cloudinesstest";
  const WeatherArea area("25,60");
  const AnalysisSources sources;
  MessageLogger log("CloudinessForecastTest");

  const TextGenPosixTime starttime(2003, 6, 2, 6, 0);
  const TextGenPosixTime endtime(2003, 6, 2, 8, 0);
  const WeatherPeriod period(starttime, endtime);

  wf_story_params params(var, area, period, period, starttime, sources, log);
  params.theForecastArea = AreaTools::INLAND_AREA;
  params.theCompleteData[AreaTools::INLAND_AREA] = cloudiness_data(period, 100);

  try
  {
    CloudinessForecast forecast(params);
  }
  catch (...)
  {
    TEST_FAILED("CloudinessForecast should accept a period of two hours");
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test CloudinessForecast::getCloudinessId for a period without data
 */
// ----------------------------------------------------------------------

void missingcloudiness()
{
  using namespace TextGen;

  const string var = "cloudinesstest";
  const WeatherArea area("25,60");
  const AnalysisSources sources;
  MessageLogger log("CloudinessForecastTest");

  const TextGenPosixTime starttime(2003, 6, 2, 6, 0);
  const TextGenPosixTime endtime(2003, 6, 2, 18, 0);
  const WeatherPeriod period(starttime, endtime);

  wf_story_params params(var, area, period, period, starttime, sources, log);
  params.theForecastArea = AreaTools::INLAND_AREA;
  params.theClearSkyUpperLimit = SELKEA_UPPER_LIMIT;
  params.theAlmostClearSkyUpperLimit = MELKEIN_SELKEA_UPPER_LIMIT;
  params.thePartlyCloudySkyUpperLimit = PUOLIPILVISTA_UPPER_LIMIT;
  params.theMostlyCloudySkyUpperLimit = VERRATTAIN_PILVISTA_UPPER_LIMIT;
  params.theCompleteData[AreaTools::INLAND_AREA] = cloudiness_data(period, 2);

  CloudinessForecast forecast(params);

  if (forecast.getCloudinessId(period) != SELKEA)
    TEST_FAILED("Clear sky should be SELKEA");

  const WeatherPeriod nodata(TextGenPosixTime(2003, 6, 3, 6, 0),
                             TextGenPosixTime(2003, 6, 3, 18, 0));
  const cloudiness_id id = forecast.getCloudinessId(nodata);
  if (id != MISSING_CLOUDINESS_ID)
    TEST_FAILED("A period without data should be MISSING_CLOUDINESS_ID, got " + std::to_string(id));

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test get_min_max with missing values
 */
// ----------------------------------------------------------------------

void minmax()
{
  using namespace TextGen;

  weather_result_data_item_vector data;
  TextGenPosixTime t(2003, 6, 2, 6, 0);
  for (float value : {kFloatMissing, 40.0F, 20.0F, 60.0F, kFloatMissing})
  {
    t.ChangeByHours(1);
    data.push_back(std::make_shared<WeatherResultDataItem>(
        WeatherPeriod(t, t), WeatherResult(value, 0), AAMU));
  }

  float min = 0;
  float max = 0;
  get_min_max(data, min, max);
  if (min != 20 || max != 60)
    TEST_FAILED("Expected 20...60, got " + std::to_string(min) + "..." + std::to_string(max));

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
    TEST(cloudinesssentence);
    TEST(shortperiod);
    TEST(missingcloudiness);
    TEST(minmax);
  }

};  // class tests

}  // namespace CloudinessForecastTest

int main(void)
{
  boost::locale::generator generator;
  std::locale::global(generator(""));

  NFmiSettings::Init();
  Settings::set(NFmiSettings::ToString());
  Settings::set("textgen::podictionaries", "../po");

  using namespace CloudinessForecastTest;

  cout << endl << "CloudinessForecast tests" << endl << "========================" << endl;

  dict.reset(TextGen::DictionaryFactory::create("multipo"));

  tests t;
  return t.run();
}
