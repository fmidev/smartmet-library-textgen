#include "Dictionary.h"
#include "DictionaryFactory.h"
#include "PlainTextFormatter.h"
#include "PrecipitationStoryTools.h"
#include "Sentence.h"
#include <calculator/AnalysisSources.h>
#include <calculator/Settings.h>
#include <calculator/WeatherArea.h>
#include <calculator/WeatherPeriod.h>
#include <boost/locale.hpp>
#include <newbase/NFmiSettings.h>
#include <regression/tframe.h>
#include <iostream>
#include <locale>
#include <memory>
#include <string>

using namespace std;
using namespace boost;

namespace PrecipitationStoryToolsTest
{
std::shared_ptr<TextGen::Dictionary> dict;

// ----------------------------------------------------------------------
/*!
 * \brief Test PrecipitationStoryTools::rain_phrase
 */
// ----------------------------------------------------------------------

void rain_phrase()
{
  TEST_NOT_IMPLEMENTED();
}
// ----------------------------------------------------------------------
/*!
 * \brief Format the result of PrecipitationStoryTools::places_phrase
 */
// ----------------------------------------------------------------------

string places(const TextGen::AnalysisSources& sources,
              const TextGen::WeatherArea& area,
              const TextGen::WeatherPeriod& period,
              const string& var)
{
  Settings::set("textgen::podictionaries", "../po");
  std::shared_ptr<TextGen::Dictionary> fi(TextGen::DictionaryFactory::create("po"));
  fi->init("fi");

  TextGen::PlainTextFormatter formatter;
  formatter.dictionary(fi);
  return formatter.format(
      TextGen::PrecipitationStoryTools::places_phrase(sources, area, period, var, 1));
}

// ----------------------------------------------------------------------
/*!
 * \brief Test PrecipitationStoryTools::places_phrase
 */
// ----------------------------------------------------------------------

void places_phrase()
{
  using namespace TextGen;

  AnalysisSources sources;
  WeatherArea area("25,60");
  WeatherPeriod period(TextGenPosixTime(2003, 6, 1, 6, 0), TextGenPosixTime(2003, 6, 2, 6, 0));

  const string var = "placestest";

  // Defaults: many = 90, some = 50

  Settings::set(var + "::fake::day1::places", "95,0");
  if (!PrecipitationStoryTools::places_phrase(sources, area, period, var, 1).empty())
    TEST_FAILED("95% with default limits should return an empty phrase");

  Settings::set(var + "::fake::day1::places", "70,0");
  if (places(sources, area, period, var) !=
      "Monin paikoin.")
    TEST_FAILED("70% with default limits should return 'monin paikoin'");

  Settings::set(var + "::fake::day1::places", "30,0");
  if (places(sources, area, period, var) !=
      "Paikoin.")
    TEST_FAILED("30% with default limits should return 'paikoin'");

  // The documented settings ::places::many and ::places::some

  Settings::set(var + "::places::many", "60");
  Settings::set(var + "::places::some", "20");

  Settings::set(var + "::fake::day1::places", "70,0");
  if (!PrecipitationStoryTools::places_phrase(sources, area, period, var, 1).empty())
    TEST_FAILED("70% with places::many=60 should return an empty phrase");

  Settings::set(var + "::fake::day1::places", "30,0");
  if (places(sources, area, period, var) !=
      "Monin paikoin.")
    TEST_FAILED("30% with places::some=20 should return 'monin paikoin'");

  TEST_PASSED();
}
// ----------------------------------------------------------------------
/*!
 * \brief Test PrecipitationStoryTools::type_phrase
 */
// ----------------------------------------------------------------------

void type_phrase()
{
  TEST_NOT_IMPLEMENTED();
}
// ----------------------------------------------------------------------
/*!
 * \brief Test PrecipitationStoryTools::strength_phrase
 */
// ----------------------------------------------------------------------

void strength_phrase()
{
  TEST_NOT_IMPLEMENTED();
}
// ----------------------------------------------------------------------
/*!
 * \brief Test PrecipitationStoryTools::sum_phrase
 */
// ----------------------------------------------------------------------

void sum_phrase()
{
  TEST_NOT_IMPLEMENTED();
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
    TEST(rain_phrase);
    TEST(places_phrase);
    TEST(type_phrase);
    TEST(strength_phrase);
    TEST(sum_phrase);
  }

};  // class tests

}  // namespace PrecipitationStoryToolsTest

int main(void)
{
  boost::locale::generator generator;
  std::locale::global(generator(""));

  NFmiSettings::Init();
  NFmiSettings::Set("textgen::database", "textgen2");

  using namespace PrecipitationStoryToolsTest;

  cout << endl
       << "PrecipitationStoryTools tests" << endl
       << "=============================" << endl;

  dict.reset(TextGen::DictionaryFactory::create("null"));

  NFmiSettings::Set("textgen::units::celsius::format", "phrase");

  tests t;
  return t.run();
}
