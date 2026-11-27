#include "Dictionary.h"
#include "DictionaryFactory.h"
#include "Paragraph.h"
#include "PlainTextFormatter.h"
#include "RoadStory.h"
#include <boost/locale.hpp>
#include <calculator/AnalysisSources.h>
#include <calculator/Settings.h>
#include <calculator/TextGenPosixTime.h>
#include <calculator/WeatherArea.h>
#include <calculator/WeatherPeriod.h>
#include <newbase/NFmiSettings.h>
#include <regression/tframe.h>
#include <iostream>
#include <locale>
#include <memory>
#include <string>

using namespace std;
using namespace boost;

namespace RoadStoryTest
{
std::shared_ptr<TextGen::Dictionary> dict;
TextGen::PlainTextFormatter formatter;

string require(const TextGen::Story& theStory,
               const string& theLanguage,
               const string& theName,
               const string& theExpected)
{
  Settings::set("textgen::podictionaries", "../po");
  dict->init(theLanguage);
  formatter.dictionary(dict);

  TextGen::Paragraph para = theStory.makeStory(theName);
  const string result = para.realize(formatter);

  if (result != theExpected)
    return (result + " < > " + theExpected);
  else
    return "";
}

#define REQUIRE(story, lang, name, expected)     \
  result = require(story, lang, name, expected); \
  if (!result.empty())                           \
    TEST_FAILED(result.c_str());

// ----------------------------------------------------------------------
/*!
 * \brief Test RoadStory::daynightranges()
 */
// ----------------------------------------------------------------------

void roadtemperature_daynightranges()
{
  TEST_NOT_IMPLEMENTED();
}
// ----------------------------------------------------------------------
/*!
 * \brief Test RoadStory::shortrange()
 */
// ----------------------------------------------------------------------

void roadtemperature_shortrange()
{
  using namespace TextGen;

  AnalysisSources sources;
  WeatherArea area("25,60");

  const string fun = "roadtemperature_shortrange";

  // From Monday noon to Tuesday 18:00: afternoon, night and the next day
  TextGenPosixTime time1(2003, 6, 2, 12, 0);
  TextGenPosixTime time2(2003, 6, 3, 18, 0);
  WeatherPeriod period(time1, time2);
  RoadStory story(time1, sources, area, period, "shortrange");

  string result;

  Settings::set("shortrange::day::starthour", "6");
  Settings::set("shortrange::day::maxstarthour", "12");
  Settings::set("shortrange::day::endhour", "18");
  Settings::set("shortrange::night::starthour", "18");
  Settings::set("shortrange::night::endhour", "6");

  auto setperiod = [](const string& name, const string& min, const string& mean, const string& max)
  {
    Settings::set("shortrange::fake::" + name + "::minimum", min);
    Settings::set("shortrange::fake::" + name + "::mean", mean);
    Settings::set("shortrange::fake::" + name + "::maximum", max);
  };

  setperiod("day1", "-1,0", "0,0", "1,0");
  setperiod("night1", "-3,0", "-2,0", "-1,0");
  setperiod("day2", "2,0", "3,0", "4,0");

  REQUIRE(story,
          "fi",
          fun,
          "Tienpintalämpötila on iltapäivällä -1...+1°C, yöllä -1...-3°C, huomenna päivällä "
          "2...4°C.");
  REQUIRE(story,
          "sv",
          fun,
          "Vägtemperaturen är på eftermiddagen -1...+1°C, i natt -1...-3°C, i morgon på dagen "
          "2...4°C.");
  REQUIRE(story,
          "en",
          fun,
          "The road temperature is in the afternoon -1...+1°C, at night -1...-3°C, tomorrow "
          "during the day 2...4°C.");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test RoadStory::condition_overview()
 */
// ----------------------------------------------------------------------

void roadcondition_overview()
{
  using namespace TextGen;

  AnalysisSources sources;
  WeatherArea area("25,60");

  const string fun = "roadcondition_overview";

  // From Monday 06:00 to Tuesday 12:00: morning, day, evening, night and morning
  TextGenPosixTime time1(2003, 6, 2, 6, 0);
  TextGenPosixTime time2(2003, 6, 3, 12, 0);
  WeatherPeriod period(time1, time2);
  RoadStory story(time1, sources, area, period, "condition");

  string result;

  Settings::set("condition::morning::starthour", "6");
  Settings::set("condition::day::starthour", "10");
  Settings::set("condition::evening::starthour", "18");
  Settings::set("condition::night::starthour", "22");

  const char* conditions[] = {"dry", "moist", "wet", "slush", "frost", "partly_icy", "icy", "snow"};

  auto setperiod = [&conditions](int period, const string& condition)
  {
    for (const string name : conditions)
    {
      string value = "0,0";
      if (condition == "missing")
        value = "32700,0";
      else if (condition == name)
        value = "100,0";
      Settings::set(
          "condition::fake::period" + std::to_string(period) + "::" + name + "::percentage", value);
    }
  };

  // Wet roads all the time

  for (int i = 1; i <= 5; i++)
    setperiod(i, "wet");
  REQUIRE(story, "fi", fun, "Aamusta alkaen tiet ovat märkiä.");

  // No data for the last morning

  setperiod(5, "missing");
  REQUIRE(story, "fi", fun, "Aamusta alkaen tiet ovat märkiä.");

  // No data after the first day

  setperiod(3, "missing");
  setperiod(4, "missing");
  REQUIRE(story, "fi", fun, "Aamusta alkaen tiet ovat märkiä.");

  // No data at all

  setperiod(1, "missing");
  setperiod(2, "missing");
  REQUIRE(story, "fi", fun, "Tieto puuttuu.");

  TEST_PASSED();
}
// ----------------------------------------------------------------------
/*!
 * \brief Test RoadStory::warning_overview()
 */
// ----------------------------------------------------------------------

void roadwarning_overview()
{
  using namespace TextGen;

  AnalysisSources sources;
  WeatherArea area("25,60");

  const string fun = "roadwarning_overview";

  // From Monday 06:00 to Tuesday 12:00: morning, day, evening, night and morning
  TextGenPosixTime time1(2003, 6, 2, 6, 0);
  TextGenPosixTime time2(2003, 6, 3, 12, 0);
  WeatherPeriod period(time1, time2);
  RoadStory story(time1, sources, area, period, "warning");

  string result;

  Settings::set("warning::morning::starthour", "6");
  Settings::set("warning::day::starthour", "10");
  Settings::set("warning::evening::starthour", "18");
  Settings::set("warning::night::starthour", "22");

  const char* warnings[] = {"normal",
                            "frosty",
                            "icing",
                            "snowy",
                            "frostslippery",
                            "windwarning",
                            "whirling",
                            "heavy_snowfall",
                            "fastworsening",
                            "sleet_to_icy",
                            "rain_to_icy",
                            "icyrain"};

  auto setperiod = [&warnings](int period, const string& warning)
  {
    for (const string name : warnings)
    {
      string value = "0,0";
      if (warning == "missing")
        value = "32700,0";
      else if (warning == name)
        value = "100,0";
      Settings::set("warning::fake::period" + std::to_string(period) + "::" + name + "::percentage",
                    value);
    }
  };

  // Snowy roads all the time

  for (int i = 1; i <= 5; i++)
    setperiod(i, "snowy");
  REQUIRE(story, "fi", fun, "Aamusta alkaen keli huononee yleisesti lumisateen takia.");

  // No data for the last morning

  setperiod(5, "missing");
  REQUIRE(story, "fi", fun, "Aamusta alkaen keli huononee yleisesti lumisateen takia.");

  // No data after the first day

  setperiod(3, "missing");
  setperiod(4, "missing");
  REQUIRE(story, "fi", fun, "Aamusta alkaen keli huononee yleisesti lumisateen takia.");

  // No data at all

  setperiod(1, "missing");
  setperiod(2, "missing");
  REQUIRE(story, "fi", fun, "Tieto puuttuu.");

  TEST_PASSED();
}
// ----------------------------------------------------------------------
/*!
 * \brief Test a warning in some places which is more important than the one in many places
 */
// ----------------------------------------------------------------------

void roadwarning_secondary()
{
  using namespace TextGen;

  AnalysisSources sources;
  WeatherArea area("25,60");

  // Monday morning and day
  TextGenPosixTime time1(2003, 6, 2, 6, 0);
  TextGenPosixTime time2(2003, 6, 2, 18, 0);
  WeatherPeriod period(time1, time2);
  RoadStory story(time1, sources, area, period, "warning2");
  RoadStory shortstory(time1, sources, area, period, "warning3");

  string result;

  Settings::set("warning2::morning::starthour", "6");
  Settings::set("warning2::day::starthour", "10");
  Settings::set("warning2::evening::starthour", "18");
  Settings::set("warning2::night::starthour", "22");

  Settings::set("warning3::starthour", "6");
  Settings::set("warning3::endhour", "18");

  const char* warnings[] = {"normal",
                            "frosty",
                            "icing",
                            "snowy",
                            "frostslippery",
                            "windwarning",
                            "whirling",
                            "heavy_snowfall",
                            "fastworsening",
                            "sleet_to_icy",
                            "rain_to_icy",
                            "icyrain"};

  // The primary warning in 60% of the area, the secondary one in 20%
  auto setwarnings = [&warnings](const string& primary, const string& secondary)
  {
    for (int period = 1; period <= 2; period++)
      for (const string name : warnings)
      {
        string value = "0,0";
        if (name == primary)
          value = "60,0";
        else if (name == secondary || name == "normal")
          value = "20,0";
        for (const string var : {"warning2", "warning3"})
          Settings::set(
              var + "::fake::period" + std::to_string(period) + "::" + name + "::percentage",
              value);
      }
  };

  // The less important secondary warnings were always right

  setwarnings("frostslippery", "icing");
  REQUIRE(story,
          "fi",
          "roadwarning_overview",
          "Aamusta alkaen pakkasliukkaus vaikeuttaa liikennettä monin paikoin, paikoin märkä "
          "tienpinta muuttuu jäiseksi tai osittain jäiseksi.");

  // Freezing rain in some places must not be reported as snowfall

  setwarnings("frostslippery", "icyrain");
  REQUIRE(story,
          "fi",
          "roadwarning_overview",
          "Aamusta alkaen pakkasliukkaus vaikeuttaa liikennettä monin paikoin, paikoin "
          "alijäähtynyt sade vaikeuttaa liikennettä.");
  REQUIRE(shortstory,
          "fi",
          "roadwarning_shortview",
          "Pakkasliukkaus vaikeuttaa liikennettä monin paikoin, paikoin "
          "alijäähtynyt sade vaikeuttaa liikennettä.");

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
    TEST(roadtemperature_daynightranges);
    TEST(roadtemperature_shortrange);
    TEST(roadcondition_overview);
    TEST(roadwarning_overview);
    TEST(roadwarning_secondary);
  }

};  // class tests

}  // namespace RoadStoryTest

int main(void)
{
  boost::locale::generator generator;
  std::locale::global(generator(""));

  NFmiSettings::Init();
  NFmiSettings::Set("textgen::database", "textgen2");
  Settings::set(NFmiSettings::ToString());

  using namespace RoadStoryTest;

  cout << endl << "RoadStory tests" << endl << "===============" << endl;

  dict.reset(TextGen::DictionaryFactory::create("po"));

  Settings::set("textgen::podictionaries", "../po");
  dict->init("fi");
  dict->init("sv");
  dict->init("en");

  tests t;
  return t.run();
}
