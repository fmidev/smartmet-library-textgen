#include "ClimatologyTools.h"
#include <calculator/AnalysisSources.h>
#include <calculator/Settings.h>
#include <calculator/TextGenPosixTime.h>
#include <calculator/UserWeatherSource.h>
#include <calculator/WeatherPeriod.h>
#include <calculator/WeatherPeriodTools.h>
#include <newbase/NFmiQueryData.h>
#include <newbase/NFmiSettings.h>
#include <regression/tframe.h>
#include <iostream>
#include <memory>
#include <string>

using namespace std;

namespace ClimatologyToolsTest
{
// ----------------------------------------------------------------------
/*!
 * \brief Test ClimatologyTools::getClimatologyPeriod()
 *
 * The climatology data is for the year 2001, which is not a leap year
 */
// ----------------------------------------------------------------------

void getClimatologyPeriod()
{
  using namespace TextGen;
  using ClimatologyTools::getClimatologyPeriod;

  std::shared_ptr<NFmiQueryData> qd(new NFmiQueryData("data/tmax_textgen.sqd"));
  std::shared_ptr<UserWeatherSource> weathersource(new UserWeatherSource());
  weathersource->insert("climatology", qd);

  AnalysisSources sources;
  sources.setWeatherSource(weathersource);

  Settings::set("climatologytest_climatology", "climatology");
  const string name = "climatologytest";

  // An ordinary afternoon
  {
    WeatherPeriod period(TextGenPosixTime(2012, 6, 3, 12, 0), TextGenPosixTime(2012, 6, 3, 18, 0));
    WeatherPeriod result = getClimatologyPeriod(period, name, sources);
    if (result !=
        WeatherPeriod(TextGenPosixTime(2001, 6, 3, 12, 0), TextGenPosixTime(2001, 6, 3, 18, 0)))
      TEST_FAILED("Failed to get 3.6.2001 12-18 for 3.6.2012 12-18");
  }

  // A night over the New Year
  {
    WeatherPeriod period(TextGenPosixTime(2012, 12, 31, 18, 0), TextGenPosixTime(2013, 1, 1, 6, 0));
    WeatherPeriod result = getClimatologyPeriod(period, name, sources);
    if (result !=
        WeatherPeriod(TextGenPosixTime(2001, 12, 31, 18, 0), TextGenPosixTime(2002, 1, 1, 6, 0)))
      TEST_FAILED("Failed to get 31.12.2001 18:00 - 1.1.2002 06:00 for the New Year night");
  }

  // The leap day
  {
    WeatherPeriod period(TextGenPosixTime(2012, 2, 29, 12, 0),
                         TextGenPosixTime(2012, 2, 29, 18, 0));
    WeatherPeriod result = getClimatologyPeriod(period, name, sources);
    if (result !=
        WeatherPeriod(TextGenPosixTime(2001, 2, 28, 12, 0), TextGenPosixTime(2001, 2, 28, 18, 0)))
      TEST_FAILED("Failed to get 28.2.2001 12-18 for 29.2.2012 12-18");
  }

  // The night before the leap day
  {
    WeatherPeriod period(TextGenPosixTime(2012, 2, 28, 18, 0), TextGenPosixTime(2012, 2, 29, 6, 0));
    WeatherPeriod result = getClimatologyPeriod(period, name, sources);
    if (result.localStartTime() != TextGenPosixTime(2001, 2, 28, 18, 0))
      TEST_FAILED("The night before the leap day should start on 28.2.2001 18:00");
    if (WeatherPeriodTools::hours(result) != 12)
      TEST_FAILED("The night before the leap day should be 12 hours long");
  }

  // The night after the leap day
  {
    WeatherPeriod period(TextGenPosixTime(2012, 2, 29, 18, 0), TextGenPosixTime(2012, 3, 1, 6, 0));
    WeatherPeriod result = getClimatologyPeriod(period, name, sources);
    if (result !=
        WeatherPeriod(TextGenPosixTime(2001, 2, 28, 18, 0), TextGenPosixTime(2001, 3, 1, 6, 0)))
      TEST_FAILED(
          "Failed to get 28.2.2001 18:00 - 1.3.2001 06:00 for the night after the leap day");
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
  void test(void) { TEST(getClimatologyPeriod); }

};  // class tests

}  // namespace ClimatologyToolsTest

int main(void)
{
  NFmiSettings::Init();

  cout << endl << "ClimatologyTools tests" << endl << "======================" << endl;

  ClimatologyToolsTest::tests t;
  return t.run();
}
