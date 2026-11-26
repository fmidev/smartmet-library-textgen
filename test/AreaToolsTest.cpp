#include "AreaTools.h"
#include <calculator/AnalysisSources.h>
#include <calculator/Settings.h>
#include <calculator/UserWeatherSource.h>
#include <calculator/WeatherParameter.h>
#include <newbase/NFmiGrid.h>
#include <newbase/NFmiHPlaceDescriptor.h>
#include <newbase/NFmiIndexMask.h>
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

namespace AreaToolsTest
{
// ----------------------------------------------------------------------
/*!
 * \brief Empty precipitation data on a latlon grid
 */
// ----------------------------------------------------------------------

std::shared_ptr<NFmiQueryData> grid_data(const NFmiPoint& theBottomLeft,
                                         const NFmiPoint& theTopRight)
{
  NFmiParamBag pbag;
  pbag.Add(NFmiDataIdent(NFmiParam(kFmiPrecipitation1h, "Precipitation1h")));
  NFmiParamDescriptor pdesc(pbag);

  NFmiMetTime t1(2003, 1, 15, 0, 0, 0, 1);
  NFmiMetTime t2(2003, 1, 15, 1, 0, 0, 1);
  NFmiTimeDescriptor tdesc(t1, NFmiTimeBag(t1, t2, 60));

  NFmiLatLonArea latlonarea(theBottomLeft, theTopRight);
  NFmiGrid grid(&latlonarea, 11, 3);
  NFmiHPlaceDescriptor hdesc(grid);

  NFmiQueryInfo info(pdesc, tdesc, hdesc, NFmiVPlaceDescriptor());
  return std::shared_ptr<NFmiQueryData>(NFmiQueryDataUtil::CreateEmptyData(info));
}

// ----------------------------------------------------------------------
/*!
 * \brief Test the bounding box of an index mask west of Greenwich and south of the equator
 */
// ----------------------------------------------------------------------

void rect_of_mask()
{
  using namespace TextGen;
  using namespace TextGen::AreaTools;
  using NFmiStringTools::Convert;

  std::shared_ptr<UserWeatherSource> weathersource(new UserWeatherSource());
  weathersource->insert("westdata", grid_data(NFmiPoint(-30, -61), NFmiPoint(-20, -59)));

  AnalysisSources sources;
  sources.setWeatherSource(weathersource);

  Settings::set("textgen::precipitation_forecast", "westdata");

  NFmiIndexMask mask;
  for (unsigned long i = 0; i < 33; i++)
    mask.insert(i);

  Rect rect(sources, Precipitation, mask);

  const NFmiPoint tl = rect.getTopLeft();
  const NFmiPoint br = rect.getBottomRight();
  if (tl.X() != -30 || tl.Y() != -59 || br.X() != -20 || br.Y() != -61)
    TEST_FAILED("bounding box should be -30 -59, -20 -61, got " + Convert(tl.X()) + " " +
                Convert(tl.Y()) + ", " + Convert(br.X()) + " " + Convert(br.Y()));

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
  void test(void) { TEST(rect_of_mask); }
};  // class tests

}  // namespace AreaToolsTest

int main(void)
{
  NFmiSettings::Init();
  Settings::set(NFmiSettings::ToString());

  cout << endl << "AreaTools tests" << endl << "===============" << endl;

  AreaToolsTest::tests t;
  return t.run();
}
