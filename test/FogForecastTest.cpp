#include "AreaTools.h"
#include "FogForecast.h"
#include "MessageLogger.h"
#include "WeatherForecast.h"
#include <calculator/AnalysisSources.h>
#include <calculator/Settings.h>
#include <calculator/TextGenPosixTime.h>
#include <calculator/WeatherArea.h>
#include <calculator/WeatherPeriod.h>
#include <calculator/WeatherResult.h>
#include <newbase/NFmiSettings.h>
#include <regression/tframe.h>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

namespace FogForecastTest
{
// ----------------------------------------------------------------------
/*!
 * \brief The fog type periods of an inland area for the given hourly fog extents
 *
 * The extents are for the hours starting from 1.6.2003 18:00, the result is
 * the output of FogForecast::printOutFogTypePeriods() without the headers.
 */
// ----------------------------------------------------------------------

string fog_type_periods(const vector<float>& theModerateFog, const vector<float>& theDenseFog)
{
  using namespace TextGen;

  const string var = "fogtest";
  const WeatherArea area("25,60");
  const AnalysisSources sources;
  MessageLogger log("FogForecastTest");

  const TextGenPosixTime starttime(2003, 6, 1, 18, 0);
  TextGenPosixTime endtime(starttime);
  endtime.ChangeByHours(theModerateFog.size());
  const WeatherPeriod period(starttime, endtime);

  wf_story_params params(var, area, period, period, starttime, sources, log);
  params.theForecastArea = AreaTools::INLAND_AREA;

  auto moderate = std::make_shared<weather_result_data_item_vector>();
  auto dense = std::make_shared<weather_result_data_item_vector>();

  for (size_t i = 0; i < theModerateFog.size(); i++)
  {
    TextGenPosixTime t(starttime);
    t.ChangeByHours(i + 1);
    const WeatherPeriod hour(t, t);
    moderate->push_back(
        std::make_shared<WeatherResultDataItem>(hour, WeatherResult(theModerateFog[i], 0), AAMU));
    dense->push_back(
        std::make_shared<WeatherResultDataItem>(hour, WeatherResult(theDenseFog[i], 0), AAMU));
  }

  auto results = std::make_shared<weather_forecast_result_container>();
  (*results)[FOG_INTENSITY_MODERATE_DATA] = moderate;
  (*results)[FOG_INTENSITY_DENSE_DATA] = dense;
  params.theCompleteData[AreaTools::INLAND_AREA] = results;

  FogForecast forecast(params);

  ostringstream out;
  forecast.printOutFogTypePeriods(out);

  string ret = out.str();
  for (const string header : {"** FOG TYPE PERIODS **\n", "Inland fog types: \n"})
  {
    const auto pos = ret.find(header);
    if (pos != string::npos)
      ret.erase(pos, header.size());
  }
  return ret;
}

// ----------------------------------------------------------------------
/*!
 * \brief Test the fog type periods
 */
// ----------------------------------------------------------------------

void fogtypeperiods()
{
  // No fog at all
  {
    const vector<float> moderate(36, 0);
    const vector<float> dense(36, 0);
    const string result = fog_type_periods(moderate, dense);
    if (!result.empty())
      TEST_FAILED("No fog should give no fog type periods, got " + result);
  }

  // No fog during the first hour, then fog everywhere
  {
    vector<float> moderate(36, 100);
    moderate[0] = 0;
    const vector<float> dense(36, 0);
    const string result = fog_type_periods(moderate, dense);
    const string expected = "2003-06-01T20:00:00...2003-06-03T06:00:00: sumua\n";
    if (result != expected)
      TEST_FAILED("Fog after the first hour: got '" + result + "', expected '" + expected + "'");
  }

  // Fog everywhere all the time
  {
    const vector<float> moderate(36, 100);
    const vector<float> dense(36, 0);
    const string result = fog_type_periods(moderate, dense);
    const string expected = "2003-06-01T19:00:00...2003-06-03T06:00:00: sumua\n";
    if (result != expected)
      TEST_FAILED("Constant fog: got '" + result + "', expected '" + expected + "'");
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief The fog type for an area with constant fog in the given parts of the area
 */
// ----------------------------------------------------------------------

TextGen::fog_type_id fog_type(const string& theAreaName,
                              unsigned short theForecastArea,
                              unsigned short theFoggyArea = 0xFFFF)
{
  using namespace TextGen;

  const string var = "fogtest";
  const WeatherArea area("25,60", theAreaName);
  const AnalysisSources sources;
  MessageLogger log("FogForecastTest");

  const TextGenPosixTime starttime(2003, 6, 1, 18, 0);
  TextGenPosixTime endtime(starttime);
  endtime.ChangeByHours(36);
  const WeatherPeriod period(starttime, endtime);

  wf_story_params params(var, area, period, period, starttime, sources, log);
  params.theForecastArea = theForecastArea;

  for (const auto id : {AreaTools::INLAND_AREA, AreaTools::COASTAL_AREA, AreaTools::FULL_AREA})
  {
    if (!(theForecastArea & id))
      continue;

    auto moderate = std::make_shared<weather_result_data_item_vector>();
    auto dense = std::make_shared<weather_result_data_item_vector>();

    // No fog during the first hour, then fog everywhere in the foggy parts
    const bool foggy = (theFoggyArea & id) != 0;
    for (int i = 0; i < 36; i++)
    {
      TextGenPosixTime t(starttime);
      t.ChangeByHours(i + 1);
      const WeatherPeriod hour(t, t);
      moderate->push_back(std::make_shared<WeatherResultDataItem>(
          hour, WeatherResult(i == 0 || !foggy ? 0 : 100, 0), AAMU));
      dense->push_back(std::make_shared<WeatherResultDataItem>(hour, WeatherResult(0, 0), AAMU));
    }

    auto results = std::make_shared<weather_forecast_result_container>();
    (*results)[FOG_INTENSITY_MODERATE_DATA] = moderate;
    (*results)[FOG_INTENSITY_DENSE_DATA] = dense;
    params.theCompleteData[id] = results;
  }

  FogForecast forecast(params);

  TextGenPosixTime t1(starttime);
  t1.ChangeByHours(6);
  return forecast.fogInfo(WeatherPeriod(t1, endtime)).id;
}

// ----------------------------------------------------------------------
/*!
 * \brief Test that the fog of a sea area is found also when the area has coast points only
 */
// ----------------------------------------------------------------------

void marinefog()
{
  using namespace TextGen;

  Settings::set("qdtext::areas::marine::sea", "true");

  // A land area for reference

  if (fog_type("land", AreaTools::INLAND_AREA) != FOG)
    TEST_FAILED("Fog in an inland area should be reported");
  if (fog_type("land", AreaTools::COASTAL_AREA) != FOG)
    TEST_FAILED("Fog in a coastal area should be reported");

  // A sea area with open sea points only, and one with points of the coastal zone only

  if (fog_type("sea", AreaTools::INLAND_AREA) != FOG)
    TEST_FAILED("Fog in a sea area outside the coastal zone should be reported");
  if (fog_type("sea", AreaTools::COASTAL_AREA) != FOG)
    TEST_FAILED("Fog in a sea area inside the coastal zone should be reported");

  // A sea area with both: the foggier part counts

  const unsigned short both = AreaTools::INLAND_AREA | AreaTools::COASTAL_AREA;
  if (fog_type("sea", both, AreaTools::INLAND_AREA) != FOG)
    TEST_FAILED("Fog on the open sea of a sea area should be reported");
  if (fog_type("sea", both, AreaTools::COASTAL_AREA) != FOG)
    TEST_FAILED("Fog in the coastal zone of a sea area should be reported");
  if (fog_type("sea", both, 0) != NO_FOG)
    TEST_FAILED("A sea area without fog should have no fog");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief The fog of an inland area during 2.6.2003 06-18 for the given hourly fog extents
 *
 * The extents are for the hours 1.6.2003 19:00, 20:00, ..., the result is the fog type and
 * the period of FogForecast::fogInfo()
 */
// ----------------------------------------------------------------------

string fog_info(const vector<float>& theModerateFog, const vector<float>& theDenseFog)
{
  using namespace TextGen;

  const string var = "fogtest";
  const WeatherArea area("25,60");
  const AnalysisSources sources;
  MessageLogger log("FogForecastTest");

  const TextGenPosixTime starttime(2003, 6, 1, 18, 0);
  TextGenPosixTime endtime(starttime);
  endtime.ChangeByHours(theModerateFog.size());
  const WeatherPeriod period(starttime, endtime);

  wf_story_params params(var, area, period, period, starttime, sources, log);
  params.theForecastArea = AreaTools::INLAND_AREA;

  auto moderate = std::make_shared<weather_result_data_item_vector>();
  auto dense = std::make_shared<weather_result_data_item_vector>();

  for (size_t i = 0; i < theModerateFog.size(); i++)
  {
    TextGenPosixTime t(starttime);
    t.ChangeByHours(i + 1);
    const WeatherPeriod hour(t, t);
    moderate->push_back(
        std::make_shared<WeatherResultDataItem>(hour, WeatherResult(theModerateFog[i], 0), AAMU));
    dense->push_back(
        std::make_shared<WeatherResultDataItem>(hour, WeatherResult(theDenseFog[i], 0), AAMU));
  }

  auto results = std::make_shared<weather_forecast_result_container>();
  (*results)[FOG_INTENSITY_MODERATE_DATA] = moderate;
  (*results)[FOG_INTENSITY_DENSE_DATA] = dense;
  params.theCompleteData[AreaTools::INLAND_AREA] = results;

  FogForecast forecast(params);

  const FogInfo info = forecast.fogInfo(
      WeatherPeriod(TextGenPosixTime(2003, 6, 2, 6, 0), TextGenPosixTime(2003, 6, 2, 18, 0)));

  ostringstream out;
  out << info.id << ' ' << info.period.localStartTime() << "..." << info.period.localEndTime();
  return out.str();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test the choice of the longest fog period inside the forecast period
 */
// ----------------------------------------------------------------------

void longestfogperiod()
{
  using namespace TextGen;

  // Fog 1.6 20:00 - 2.6 07:00, no fog at 08, possibly dense fog 09-18. Only one hour of the
  // first fog is inside 06-18, the second one covers 9 of its 12 hours (over 70 %), and the
  // second one is reported.
  vector<float> moderate(36, 0);
  vector<float> dense(36, 0);
  for (int i = 1; i <= 12; i++)
    moderate[i] = 100;
  for (int i = 14; i <= 23; i++)
  {
    moderate[i] = 50;
    dense[i] = 50;
  }

  const string result = fog_info(moderate, dense);
  const string expected =
      std::to_string(FOG_POSSIBLY_DENSE) + " 2003-06-02T09:00:00...2003-06-02T18:00:00";
  if (result != expected)
    TEST_FAILED("Got '" + result + "', expected '" + expected + "'");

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
    TEST(fogtypeperiods);
    TEST(marinefog);
    TEST(longestfogperiod);
  }

};  // class tests

}  // namespace FogForecastTest

int main(void)
{
  NFmiSettings::Init();

  cout << endl << "FogForecast tests" << endl << "=================" << endl;

  FogForecastTest::tests t;
  return t.run();
}
