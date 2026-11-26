#include "EasternMaskSource.h"
#include "NorthernMaskSource.h"
#include "SouthernMaskSource.h"
#include "WesternMaskSource.h"
#include <calculator/UserWeatherSource.h>
#include <calculator/WeatherArea.h>
#include <newbase/NFmiIndexMask.h>
#include <newbase/NFmiQueryData.h>
#include <newbase/NFmiStringTools.h>
#include <regression/tframe.h>
#include <iostream>
#include <memory>
#include <string>

using namespace std;

namespace DirectionMaskSourceTest
{
// ----------------------------------------------------------------------
/*!
 * \brief The mask of an area must be made separately for each data
 *
 * The two querydata have different grids. The mask of the second data
 * must be the same as the one a fresh mask source makes for it, not the
 * cached mask of the first data.
 */
// ----------------------------------------------------------------------

template <typename Source>
string check_source(const string& theName, TextGen::WeatherArea::Type theType)
{
  using namespace TextGen;
  using NFmiStringTools::Convert;

  WeatherArea uusimaa("data/uusimaa.svg");
  uusimaa.type(theType);

  std::shared_ptr<NFmiQueryData> sqd1(new NFmiQueryData("data/skandinavia_pinta.sqd"));
  std::shared_ptr<NFmiQueryData> sqd2(new NFmiQueryData("data/tmax_textgen.sqd"));

  UserWeatherSource wsource;
  wsource.insert("data1", sqd1);
  wsource.insert("data2", sqd2);

  // The expected mask of the second data

  Source fresh(uusimaa);
  auto expected = fresh.mask(uusimaa, "data2", wsource);

  // The first data first, then the second one

  Source source(uusimaa);
  auto m1 = source.mask(uusimaa, "data1", wsource);
  auto m2 = source.mask(uusimaa, "data2", wsource);

  if (*expected == *m1)
    return theName + ": the test needs data whose masks differ";

  if (!(*m2 == *expected))
    return theName + ": the mask of the second data has " + Convert(m2->size()) +
           " points, the same as that of the first data (" + Convert(m1->size()) + "), expected " +
           Convert(expected->size());

  // The masks are cached by data

  if (source.mask(uusimaa, "data1", wsource) != m1)
    return theName + ": the mask of the first data was not cached";
  if (source.mask(uusimaa, "data2", wsource) != m2)
    return theName + ": the mask of the second data was not cached";

  return "";
}

void mask()
{
  using namespace TextGen;

  string msg = check_source<EasternMaskSource>("EasternMaskSource", WeatherArea::Eastern);
  if (!msg.empty())
    TEST_FAILED(msg);

  msg = check_source<WesternMaskSource>("WesternMaskSource", WeatherArea::Western);
  if (!msg.empty())
    TEST_FAILED(msg);

  msg = check_source<NorthernMaskSource>("NorthernMaskSource", WeatherArea::Northern);
  if (!msg.empty())
    TEST_FAILED(msg);

  msg = check_source<SouthernMaskSource>("SouthernMaskSource", WeatherArea::Southern);
  if (!msg.empty())
    TEST_FAILED(msg);

  TEST_PASSED();
}

//! The actual test driver
class tests : public tframe::tests
{
  //! Overridden message separator
  virtual const char* error_message_prefix() const { return "\n\t"; }
  //! Main test suite
  void test(void) { TEST(mask); }
};  // class tests

}  // namespace DirectionMaskSourceTest

int main(void)
{
  cout << endl << "Direction mask source tester" << endl << "============================" << endl;
  DirectionMaskSourceTest::tests t;
  return t.run();
}
