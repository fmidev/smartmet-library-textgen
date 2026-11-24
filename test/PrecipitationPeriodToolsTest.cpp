#include "PrecipitationPeriodTools.h"
#include <boost/lexical_cast.hpp>
#include <calculator/AnalysisSources.h>
#include <calculator/RegularMaskSource.h>
#include <calculator/Settings.h>
#include <calculator/TextGenPosixTime.h>
#include <calculator/UserWeatherSource.h>
#include <calculator/WeatherArea.h>
#include <calculator/WeatherPeriod.h>
#include <newbase/NFmiFastQueryInfo.h>
#include <newbase/NFmiMetTime.h>
#include <newbase/NFmiQueryData.h>
#include <newbase/NFmiSettings.h>
#include <regression/tframe.h>
#include <iostream>
#include <memory>
#include <string>

namespace TextGen
{
class MaskSource;
}  // namespace TextGen

using namespace std;
using namespace boost;

namespace PrecipitationPeriodToolsTest
{
std::shared_ptr<NFmiQueryData> theQD;

void read_querydata(const std::string& theFilename)
{
  theQD.reset(new NFmiQueryData(theFilename));
}
// ----------------------------------------------------------------------
/*!
 * \brief Test PrecipitationPeriodTools::findRainTimes
 */
// ----------------------------------------------------------------------

void findRainTimes()
{
  using namespace TextGen;
  using namespace TextGen::PrecipitationPeriodTools;
  using TextGen::PrecipitationPeriodTools::findRainTimes;

  NFmiFastQueryInfo q = NFmiFastQueryInfo(theQD.get());
  q.First();

  TextGenPosixTime time1 = q.Time();
  TextGenPosixTime time2 = time1;
  time2.ChangeByHours(100);
  WeatherPeriod period(time1, time2);

  AnalysisSources sources;
  std::shared_ptr<UserWeatherSource> weathersource(new UserWeatherSource());
  weathersource->insert("data", theQD);

  Settings::set("textgen::precipitation_forecast", "data");

  std::shared_ptr<MaskSource> masksource(new RegularMaskSource());
  sources.setWeatherSource(weathersource);
  sources.setMaskSource(masksource);

  const string mappath = Settings::require_string("textgen::mappath");
  const string uusimaa = mappath + "/uusimaa.svg:10";
  const string ahvenanmaa = mappath + "/ahvenanmaa.svg:10";
  const string pohjoislappi = mappath + "/pohjois-lappi.svg:10";

  {
    RainTimes times = findRainTimes(sources, WeatherArea(uusimaa, "uusimaa"), period, "");
    if (times.size() != 60)
      TEST_FAILED("Must get 60 rainy moments out of 100 for Uusimaa, got " +
                  lexical_cast<string>(times.size()));
  }

  {
    RainTimes times = findRainTimes(sources, WeatherArea(ahvenanmaa, "ahvenanmaa"), period, "");
    if (times.size() != 55)
      TEST_FAILED("Must get 55 rainy moments out of 100 for Ahvenanmaa, got " +
                  lexical_cast<string>(times.size()));
  }

  {
    RainTimes times =
        findRainTimes(sources, WeatherArea(pohjoislappi, "pohjois-lappi"), period, "");
    if (times.size() != 4)
      TEST_FAILED("Must get 4 rainy moments out of 100 for Pohjois-Lappi, got " +
                  lexical_cast<string>(times.size()));
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test PrecipitationPeriodTools::findRainPeriods()
 */
// ----------------------------------------------------------------------

void findRainPeriods()
{
  using namespace TextGen;
  using namespace TextGen::PrecipitationPeriodTools;
  using TextGen::PrecipitationPeriodTools::findRainPeriods;
  using TextGen::PrecipitationPeriodTools::findRainTimes;

  NFmiFastQueryInfo q = NFmiFastQueryInfo(theQD.get());
  q.First();

  TextGenPosixTime time1 = q.Time();
  TextGenPosixTime time2 = time1;
  time2.ChangeByHours(100);
  WeatherPeriod period(time1, time2);

  AnalysisSources sources;
  std::shared_ptr<UserWeatherSource> weathersource(new UserWeatherSource());
  weathersource->insert("data", theQD);
  Settings::set("textgen::precipitation_forecast", "data");

  std::shared_ptr<MaskSource> masksource(new RegularMaskSource());
  sources.setWeatherSource(weathersource);
  sources.setMaskSource(masksource);

  Settings::set("a::rainyperiod::maximum_interval", "1");
  Settings::set("b::rainyperiod::maximum_interval", "3");

  const string mappath = Settings::require_string("textgen::mappath");
  const string uusimaa = mappath + "/uusimaa.svg:10";
  const string ahvenanmaa = mappath + "/ahvenanmaa.svg:10";
  const string pohjoislappi = mappath + "/pohjois-lappi.svg:10";

  {
    RainTimes times = findRainTimes(sources, WeatherArea(uusimaa, "uusimaa"), period, "");

    RainPeriods periods1 = findRainPeriods(times, "a");
    if (periods1.size() != 2)
      TEST_FAILED("Must find 2 rainy periods for Uusimaa with max separation 1, not " +
                  std::to_string(periods1.size()));
    RainPeriods periods3 = findRainPeriods(times, "b");
    if (periods3.size() != 1)
      TEST_FAILED("Must find 1 rainy period for Uusimaa with max separation 3, not " +
                  std::to_string(periods3.size()));
  }

  {
    RainTimes times = findRainTimes(sources, WeatherArea(ahvenanmaa, "ahvenanmaa"), period, "");

    RainPeriods periods1 = findRainPeriods(times, "a");
    if (periods1.size() != 6)
      TEST_FAILED("Must find 6 rainy periods for Ahvenanmaa with max separation 1");

    RainPeriods periods3 = findRainPeriods(times, "b");
    if (periods3.size() != 4)
      TEST_FAILED("Must find 4 rainy periods for Ahvenanmaa with max separation 3");
  }

  {
    RainTimes times =
        findRainTimes(sources, WeatherArea(pohjoislappi, "pohjois-lappi"), period, "");

    RainPeriods periods1 = findRainPeriods(times, "a");
    if (periods1.size() != 1)
      TEST_FAILED("Must find 1 rainy period for Pohjois-Lappi with max separation 1");

    RainPeriods periods3 = findRainPeriods(times, "b");
    if (periods3.size() != 1)
      TEST_FAILED("Must find 1 rainy period for Pohjois-Lappi with max separation 3");
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test PrecpitationPeriodTools::overlappingPeriods
 */
// ----------------------------------------------------------------------

void overlappingPeriods()
{
  using namespace TextGen;

  PrecipitationPeriodTools::RainPeriods periods;
  periods.push_back(
      WeatherPeriod(TextGenPosixTime(2003, 9, 1, 10), TextGenPosixTime(2003, 9, 1, 13)));
  periods.push_back(
      WeatherPeriod(TextGenPosixTime(2003, 9, 2, 10), TextGenPosixTime(2003, 9, 2, 13)));
  periods.push_back(
      WeatherPeriod(TextGenPosixTime(2003, 9, 2, 18), TextGenPosixTime(2003, 9, 2, 19)));
  periods.push_back(
      WeatherPeriod(TextGenPosixTime(2003, 9, 3, 18), TextGenPosixTime(2003, 9, 3, 19)));
  periods.push_back(
      WeatherPeriod(TextGenPosixTime(2003, 9, 3, 18), TextGenPosixTime(2003, 9, 4, 04)));
  periods.push_back(
      WeatherPeriod(TextGenPosixTime(2003, 9, 4, 18), TextGenPosixTime(2003, 9, 6, 04)));

  WeatherPeriod day1(TextGenPosixTime(2003, 9, 1), TextGenPosixTime(2003, 9, 2));
  if (PrecipitationPeriodTools::overlappingPeriods(periods, day1).size() != 1)
    TEST_FAILED("Failed to get exactly one period for day 1");

  WeatherPeriod day2(TextGenPosixTime(2003, 9, 2), TextGenPosixTime(2003, 9, 3));
  if (PrecipitationPeriodTools::overlappingPeriods(periods, day2).size() != 2)
    TEST_FAILED("Failed to get exactly two periods for day 2");

  WeatherPeriod day3(TextGenPosixTime(2003, 9, 3), TextGenPosixTime(2003, 9, 4));
  if (PrecipitationPeriodTools::overlappingPeriods(periods, day3).size() != 2)
    TEST_FAILED("Failed to get exactly two periods for day 3");

  WeatherPeriod day4(TextGenPosixTime(2003, 9, 4), TextGenPosixTime(2003, 9, 5));
  if (PrecipitationPeriodTools::overlappingPeriods(periods, day4).size() != 2)
    TEST_FAILED("Failed to get exactly two periods for day 4");

  WeatherPeriod day5(TextGenPosixTime(2003, 9, 5), TextGenPosixTime(2003, 9, 6));
  if (PrecipitationPeriodTools::overlappingPeriods(periods, day5).size() != 1)
    TEST_FAILED("Failed to get exactly one period for day 5");

  WeatherPeriod day6(TextGenPosixTime(2003, 9, 6), TextGenPosixTime(2003, 9, 7));
  if (PrecipitationPeriodTools::overlappingPeriods(periods, day6).size() != 1)
    TEST_FAILED("Failed to get exactly one period for day 6");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test PrecpitationPeriodTools::inclusivePeriods
 */
// ----------------------------------------------------------------------

void inclusivePeriods()
{
  using namespace TextGen;

  PrecipitationPeriodTools::RainPeriods periods;
  periods.push_back(
      WeatherPeriod(TextGenPosixTime(2003, 9, 1, 10), TextGenPosixTime(2003, 9, 1, 13)));
  periods.push_back(
      WeatherPeriod(TextGenPosixTime(2003, 9, 2, 10), TextGenPosixTime(2003, 9, 2, 13)));
  periods.push_back(
      WeatherPeriod(TextGenPosixTime(2003, 9, 2, 18), TextGenPosixTime(2003, 9, 2, 19)));
  periods.push_back(
      WeatherPeriod(TextGenPosixTime(2003, 9, 3, 18), TextGenPosixTime(2003, 9, 3, 19)));
  periods.push_back(
      WeatherPeriod(TextGenPosixTime(2003, 9, 3, 18), TextGenPosixTime(2003, 9, 4, 04)));
  periods.push_back(
      WeatherPeriod(TextGenPosixTime(2003, 9, 4, 18), TextGenPosixTime(2003, 9, 6, 04)));

  WeatherPeriod day1(TextGenPosixTime(2003, 9, 1), TextGenPosixTime(2003, 9, 2));
  if (PrecipitationPeriodTools::inclusivePeriods(periods, day1).size() != 1)
    TEST_FAILED("Failed to get exactly one period for day 1");

  WeatherPeriod day2(TextGenPosixTime(2003, 9, 2), TextGenPosixTime(2003, 9, 3));
  if (PrecipitationPeriodTools::inclusivePeriods(periods, day2).size() != 2)
    TEST_FAILED("Failed to get exactly two periods for day 2");

  WeatherPeriod day3(TextGenPosixTime(2003, 9, 3), TextGenPosixTime(2003, 9, 4));
  if (PrecipitationPeriodTools::inclusivePeriods(periods, day3).size() != 1)
    TEST_FAILED("Failed to get exactly one period for day 3");

  WeatherPeriod day4(TextGenPosixTime(2003, 9, 4), TextGenPosixTime(2003, 9, 5));
  if (PrecipitationPeriodTools::inclusivePeriods(periods, day4).size() != 0)
    TEST_FAILED("Failed to get exactly zero periods for day 4");

  WeatherPeriod day5(TextGenPosixTime(2003, 9, 5), TextGenPosixTime(2003, 9, 6));
  if (PrecipitationPeriodTools::inclusivePeriods(periods, day5).size() != 0)
    TEST_FAILED("Failed to get exactly zero periods for day 5");

  WeatherPeriod day6(TextGenPosixTime(2003, 9, 6), TextGenPosixTime(2003, 9, 7));
  if (PrecipitationPeriodTools::inclusivePeriods(periods, day6).size() != 0)
    TEST_FAILED("Failed to get exactly zero periods for day 6");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test PrecipitationPeriodTools::mergeNigthlyRainPeriods
 */
// ----------------------------------------------------------------------

void mergeNightlyRainPeriods()
{
  using namespace TextGen;
  using namespace TextGen::PrecipitationPeriodTools;

  // Night is 21-09 by default
  Settings::set("nightly::rainyperiod::night::maximum_interval", "5");

  // A 3 hour gap within the night is merged
  {
    RainPeriods periods;
    periods.push_back(
        WeatherPeriod(TextGenPosixTime(2003, 6, 2, 20, 0), TextGenPosixTime(2003, 6, 2, 22, 0)));
    periods.push_back(
        WeatherPeriod(TextGenPosixTime(2003, 6, 3, 1, 0), TextGenPosixTime(2003, 6, 3, 3, 0)));

    RainPeriods merged = PrecipitationPeriodTools::mergeNightlyRainPeriods(periods, "nightly");
    if (merged.size() != 1)
      TEST_FAILED("A 3 hour nightly gap should be merged, got " + std::to_string(merged.size()) +
                  " periods");
    if (merged.front() !=
        WeatherPeriod(TextGenPosixTime(2003, 6, 2, 20, 0), TextGenPosixTime(2003, 6, 3, 3, 0)))
      TEST_FAILED("The merged period should be 2.6. 20:00 - 3.6. 03:00");

    // The default maximum interval of 1 hour does not merge it
    if (PrecipitationPeriodTools::mergeNightlyRainPeriods(periods, "nightlydefault").size() != 2)
      TEST_FAILED("A 3 hour nightly gap should not be merged with the default settings");
  }

  // A 3 hour gap after midnight is merged
  {
    RainPeriods periods;
    periods.push_back(
        WeatherPeriod(TextGenPosixTime(2003, 6, 3, 0, 0), TextGenPosixTime(2003, 6, 3, 2, 0)));
    periods.push_back(
        WeatherPeriod(TextGenPosixTime(2003, 6, 3, 5, 0), TextGenPosixTime(2003, 6, 3, 7, 0)));

    if (PrecipitationPeriodTools::mergeNightlyRainPeriods(periods, "nightly").size() != 1)
      TEST_FAILED("A 3 hour gap after midnight should be merged");
  }

  // A 3 hour gap during the day is not merged
  {
    RainPeriods periods;
    periods.push_back(
        WeatherPeriod(TextGenPosixTime(2003, 6, 2, 10, 0), TextGenPosixTime(2003, 6, 2, 12, 0)));
    periods.push_back(
        WeatherPeriod(TextGenPosixTime(2003, 6, 2, 15, 0), TextGenPosixTime(2003, 6, 2, 17, 0)));

    if (PrecipitationPeriodTools::mergeNightlyRainPeriods(periods, "nightly").size() != 2)
      TEST_FAILED("A 3 hour gap during the day should not be merged");
  }

  // A 3 hour gap which starts before the night is not merged
  {
    RainPeriods periods;
    periods.push_back(
        WeatherPeriod(TextGenPosixTime(2003, 6, 2, 18, 0), TextGenPosixTime(2003, 6, 2, 20, 0)));
    periods.push_back(
        WeatherPeriod(TextGenPosixTime(2003, 6, 2, 23, 0), TextGenPosixTime(2003, 6, 3, 1, 0)));

    if (PrecipitationPeriodTools::mergeNightlyRainPeriods(periods, "nightly").size() != 2)
      TEST_FAILED("A 3 hour gap which starts before the night should not be merged");
  }

  // A 6 hour gap within the night is too long
  {
    RainPeriods periods;
    periods.push_back(
        WeatherPeriod(TextGenPosixTime(2003, 6, 2, 20, 0), TextGenPosixTime(2003, 6, 2, 22, 0)));
    periods.push_back(
        WeatherPeriod(TextGenPosixTime(2003, 6, 3, 4, 0), TextGenPosixTime(2003, 6, 3, 6, 0)));

    if (PrecipitationPeriodTools::mergeNightlyRainPeriods(periods, "nightly").size() != 2)
      TEST_FAILED("A 6 hour nightly gap should not be merged when the maximum is 5 hours");
  }

  TEST_PASSED();
}
//! The actual test driver
class tests : public tframe::tests
{
  //! Overridden message separator
  virtual const char* error_message_prefix() const { return "\n\t"; }
  //! Main test suite
  void test(void)
  {
    TEST(findRainTimes);
    TEST(findRainPeriods);
    TEST(mergeNightlyRainPeriods);
    TEST(overlappingPeriods);
    TEST(inclusivePeriods);
  }

};  // class tests

}  // namespace PrecipitationPeriodToolsTest

int main(void)
{
  cout << endl
       << "PrecipitationPeriodTools tester" << endl
       << "===============================" << endl;

  NFmiSettings::Init();
  Settings::set(NFmiSettings::ToString());

  PrecipitationPeriodToolsTest::read_querydata("data/skandinavia_pinta.sqd");

  PrecipitationPeriodToolsTest::tests t;
  return t.run();
}
