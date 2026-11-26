#include "Dictionary.h"
#include "DictionaryFactory.h"
#include "WindStoryTools.h"
#include <boost/locale.hpp>
#include <newbase/NFmiSettings.h>
#include <regression/tframe.h>
#include <iostream>
#include <locale>
#include <memory>
#include <string>

using namespace std;
using namespace boost;

namespace WindStoryToolsTest
{
std::shared_ptr<TextGen::Dictionary> dict;

// ----------------------------------------------------------------------
/*!
 * \brief Test WindStoryTools::direction_accuracy
 */
// ----------------------------------------------------------------------

void direction_accuracy()
{
  TEST_NOT_IMPLEMENTED();
}
// ----------------------------------------------------------------------
/*!
 * \brief Test WindStoryTools::direction8th
 */
// ----------------------------------------------------------------------

void direction8th()
{
  TEST_NOT_IMPLEMENTED();
}
// ----------------------------------------------------------------------
/*!
 * \brief Test WindStoryTools::direction_sentence
 */
// ----------------------------------------------------------------------

void direction_sentence()
{
  TEST_NOT_IMPLEMENTED();
}
// ----------------------------------------------------------------------
/*!
 * \brief Test WindStoryTools::speed_range_sentence
 */
// ----------------------------------------------------------------------

void speed_range_sentence()
{
  TEST_NOT_IMPLEMENTED();
}
// ----------------------------------------------------------------------
/*!
 * \brief Test WindStoryTools::directed_speed_sentence
 */
// ----------------------------------------------------------------------

void directed_speed_sentence()
{
  TEST_NOT_IMPLEMENTED();
}
// ----------------------------------------------------------------------
/*!
 * \brief Test WindStoryTools::wind_speed_interval
 */
// ----------------------------------------------------------------------

void wind_speed_interval()
{
  using namespace TextGen::WindStoryTools;

  // The interval covers all the intervals: smallest minimum, largest maximum
  wind_speed_vector speeds{{2, 5}, {3, 9}};
  auto result = TextGen::WindStoryTools::wind_speed_interval(speeds);
  if (result.first != 2 || result.second != 9)
    TEST_FAILED("interval of (2,5) and (3,9) should be (2,9), got (" +
                std::to_string(result.first) + "," + std::to_string(result.second) + ")");

  speeds = {{4, 12}, {3, 9}, {5, 10}};
  result = TextGen::WindStoryTools::wind_speed_interval(speeds);
  if (result.first != 3 || result.second != 12)
    TEST_FAILED("interval of (4,12), (3,9) and (5,10) should be (3,12), got (" +
                std::to_string(result.first) + "," + std::to_string(result.second) + ")");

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
    TEST(direction_accuracy);
    TEST(direction8th);
    TEST(direction_sentence);
    TEST(speed_range_sentence);
    TEST(directed_speed_sentence);
    TEST(wind_speed_interval);
  }

};  // class tests

}  // namespace WindStoryToolsTest

int main(void)
{
  boost::locale::generator generator;
  std::locale::global(generator(""));

  NFmiSettings::Init();
  NFmiSettings::Set("textgen::database", "textgen2");

  using namespace WindStoryToolsTest;

  cout << endl << "WindStoryTools tests" << endl << "====================" << endl;

  dict.reset(TextGen::DictionaryFactory::create("null"));

  NFmiSettings::Set("textgen::units::celsius::format", "phrase");

  tests t;
  return t.run();
}
