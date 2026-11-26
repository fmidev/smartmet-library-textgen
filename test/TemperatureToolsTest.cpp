#include "TemperatureTools.h"
#include <calculator/AnalysisSources.h>
#include <calculator/Settings.h>
#include <calculator/TextGenPosixTime.h>
#include <calculator/UserWeatherSource.h>
#include <calculator/WeatherArea.h>
#include <calculator/WeatherPeriod.h>
#include <calculator/WeatherResult.h>
#include <newbase/NFmiFastQueryInfo.h>
#include <newbase/NFmiGrid.h>
#include <newbase/NFmiHPlaceDescriptor.h>
#include <newbase/NFmiLatLonArea.h>
#include <newbase/NFmiMetTime.h>
#include <newbase/NFmiParamBag.h>
#include <newbase/NFmiParamDescriptor.h>
#include <newbase/NFmiQueryData.h>
#include <newbase/NFmiQueryDataUtil.h>
#include <newbase/NFmiSettings.h>
#include <newbase/NFmiStringTools.h>
#include <newbase/NFmiTimeBag.h>
#include <newbase/NFmiTimeDescriptor.h>
#include <newbase/NFmiVPlaceDescriptor.h>
#include <regression/tframe.h>
#include <iostream>
#include <memory>
#include <string>

using namespace std;

namespace TemperatureToolsTest
{
// ----------------------------------------------------------------------
/*!
 * \brief Hourly temperature data whose value is the UTC hour
 */
// ----------------------------------------------------------------------

std::shared_ptr<NFmiQueryData> hourly_data(const NFmiMetTime& t1, const NFmiMetTime& t2)
{
  NFmiParamBag pbag;
  pbag.Add(NFmiDataIdent(NFmiParam(kFmiTemperature, "Temperature")));
  NFmiParamDescriptor pdesc(pbag);

  NFmiTimeDescriptor tdesc(t1, NFmiTimeBag(t1, t2, 60));

  NFmiLatLonArea latlonarea(NFmiPoint(20, 59), NFmiPoint(30, 61));
  NFmiGrid grid(&latlonarea, 11, 3);
  NFmiHPlaceDescriptor hdesc(grid);

  NFmiQueryInfo info(pdesc, tdesc, hdesc, NFmiVPlaceDescriptor());
  std::shared_ptr<NFmiQueryData> qd(NFmiQueryDataUtil::CreateEmptyData(info));

  NFmiFastQueryInfo qi(qd.get());
  qi.FirstParam();
  for (qi.ResetLocation(); qi.NextLocation();)
    for (qi.ResetTime(); qi.NextTime();)
      qi.FloatValue(qi.ValidTime().GetHour());

  return qd;
}

// ----------------------------------------------------------------------
/*!
 * \brief Test TemperatureTools::afternoon_temperature
 *
 * In winter the default afternoon temperature is that of 12 UTC,
 * which is 14 local time in Finland
 */
// ----------------------------------------------------------------------

void afternoon_temperature()
{
  using namespace TextGen;
  using NFmiStringTools::Convert;

  TextGenPosixTime::SetThreadTimeZone("Europe/Helsinki");

  std::shared_ptr<UserWeatherSource> weathersource(new UserWeatherSource());
  weathersource->insert("winterdata",
                        hourly_data(NFmiMetTime(2003, 1, 15, 0, 0, 0, 1),
                                    NFmiMetTime(2003, 1, 16, 0, 0, 0, 1)));

  AnalysisSources sources;
  sources.setWeatherSource(weathersource);

  Settings::set("textgen::temperature_forecast", "winterdata");

  WeatherArea area("25,60");
  WeatherPeriod period(TextGenPosixTime(2003, 1, 15, 6), TextGenPosixTime(2003, 1, 15, 18));

  WeatherResult tmin(kFloatMissing, 0);
  WeatherResult tmax(kFloatMissing, 0);
  WeatherResult tmean(kFloatMissing, 0);

  TemperatureTools::afternoon_temperature("afternoon", sources, area, period, tmin, tmax, tmean);

  TextGenPosixTime::ResetThreadTimeZone();

  if (tmin.value() != 12 || tmax.value() != 12 || tmean.value() != 12)
    TEST_FAILED("winter afternoon temperature should be that of 12 UTC, got that of " +
                Convert(tmin.value()) + "..." + Convert(tmax.value()) + " UTC, mean " +
                Convert(tmean.value()));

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
  void test(void) { TEST(afternoon_temperature); }
};  // class tests

}  // namespace TemperatureToolsTest

int main(void)
{
  NFmiSettings::Init();
  Settings::set(NFmiSettings::ToString());

  cout << endl << "TemperatureTools tests" << endl << "======================" << endl;

  TemperatureToolsTest::tests t;
  return t.run();
}
