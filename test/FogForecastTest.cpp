#include "AreaTools.h"
#include "FogForecast.h"
#include "MessageLogger.h"
#include "WeatherForecast.h"
#include <calculator/AnalysisSources.h>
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
 * \brief The actual test driver
 */
// ----------------------------------------------------------------------

class tests : public tframe::tests
{
  //! Overridden message separator
  virtual const char* error_message_prefix() const { return "\n\t"; }
  //! Main test suite
  void test(void) { TEST(fogtypeperiods); }

};  // class tests

}  // namespace FogForecastTest

int main(void)
{
  NFmiSettings::Init();

  cout << endl << "FogForecast tests" << endl << "=================" << endl;

  FogForecastTest::tests t;
  return t.run();
}
