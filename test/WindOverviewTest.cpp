// Regression tests for WindStory::overview ("wind_overview")
//
// The ::fake:: settings of wind_overview hold one value for every hour, so a
// direction change cannot be faked. These tests run the story on the wind of
// data/skandinavia_pinta.sqd instead. The data has no gust or maximum wind
// parameters, so the wind speed stands in for both.

#include "Dictionary.h"
#include "DictionaryFactory.h"
#include "Paragraph.h"
#include "PlainTextFormatter.h"
#include "Story.h"
#include "WindStory.h"
#include <boost/locale.hpp>
#include <calculator/AnalysisSources.h>
#include <calculator/RegularMaskSource.h>
#include <calculator/Settings.h>
#include <calculator/TextGenPosixTime.h>
#include <calculator/UserWeatherSource.h>
#include <calculator/WeatherArea.h>
#include <calculator/WeatherHistory.h>
#include <calculator/WeatherPeriod.h>
#include <newbase/NFmiFastQueryInfo.h>
#include <newbase/NFmiMetTime.h>
#include <newbase/NFmiQueryData.h>
#include <newbase/NFmiSettings.h>
#include <regression/tframe.h>
#include <iostream>
#include <locale>
#include <memory>
#include <string>

using namespace std;

namespace WindOverviewTest
{
std::shared_ptr<TextGen::Dictionary> dict;
TextGen::PlainTextFormatter formatter;

const string VAR = "land";

string require(const TextGen::Story& theStory, const string& theLanguage, const string& theExpected)
{
  Settings::set("textgen::podictionaries", "../po");
  dict->init(theLanguage);
  formatter.dictionary(dict);
  TextGen::Paragraph para = theStory.makeStory("wind_overview");
  const string result = para.realize(formatter);
  if (result != theExpected)
    return (result + " < > " + theExpected);
  return "";
}

#define REQUIRE(story, lang, expected)     \
  result = require(story, lang, expected); \
  if (!result.empty())                     \
    TEST_FAILED(result.c_str());

// WindStory keeps references to these, so they must outlive the story objects
TextGen::AnalysisSources sources;
TextGen::WeatherArea uusimaa("maps/uusimaa.svg:10", "uusimaa");
TextGen::WeatherArea ahvenanmaa("maps/ahvenanmaa.svg:10", "ahvenanmaa");

TextGenPosixTime hours_later(TextGenPosixTime theTime, int theHours)
{
  theTime.ChangeByHours(theHours);
  return theTime;
}

// A 30 hour forecast for Uusimaa starting at the given time, with the time phrase
// history of the area cleared so that each story starts afresh
struct Forecast
{
  TextGenPosixTime start;
  TextGen::WeatherPeriod period;
  TextGen::WindStory story;

  Forecast(int day, int hour)
      : start(2003, 8, day, hour, 0),
        period(start, hours_later(start, 30)),
        story(start, sources, uusimaa, period, VAR)
  {
    uusimaa.history() = TextGen::WeatherHistory();
  }
};

// ----------------------------------------------------------------------
// The default plain phrases state the new direction alone
// ----------------------------------------------------------------------

void plain_turns()
{
  Settings::set(VAR + "::turn_phrases", "plain");
  Forecast forecast(14, 6);
  string result;
  REQUIRE(forecast.story,
          "en",
          "South-easterly wind 4-9 m/s, up to 12 m/s. From the forenoon southerly wind, from "
          "early Friday morning south-easterly wind.");
  TEST_PASSED();
}

// ----------------------------------------------------------------------
// South-east to south is clockwise, south back to south-east counterclockwise
// ----------------------------------------------------------------------

void veering_and_backing()
{
  Settings::set(VAR + "::turn_phrases", "veering_backing");
  Forecast forecast(14, 6);
  string result;
  REQUIRE(forecast.story,
          "fi",
          "Kaakkoistuulta 4-9 m/s, ylimmillään 12 m/s. Aamupäivästä alkaen etelään kääntyvää "
          "tuulta, perjantaiaamuyöstä alkaen kaakkoon kääntyvää tuulta.");
  REQUIRE(forecast.story,
          "sv",
          "Sydostlig vind 4-9 m/s, upp till 12 m/s. Från och med förmiddagen sydlig vind, från "
          "och med fredag efternatt sydostlig vind.");
  REQUIRE(forecast.story,
          "en",
          "South-easterly wind 4-9 m/s, up to 12 m/s. From the forenoon veering southerly wind, "
          "from early Friday morning backing south-easterly wind.");
  REQUIRE(forecast.story,
          "en-marine",
          "Southeast 4-9 m/s, up to 12 m/s. From forenoon veering south, from early Friday "
          "morning backing southeast.");
  TEST_PASSED();
}

// ----------------------------------------------------------------------
// A turn from a variable wind is not qualified, the following one is
// ----------------------------------------------------------------------

void turn_from_variable_wind()
{
  Settings::set(VAR + "::turn_phrases", "veering_backing");
  Forecast forecast(19, 18);
  string result;
  REQUIRE(forecast.story,
          "en",
          "Variable wind 1-5 m/s. On Wednesday afternoon south-westerly wind, from the evening "
          "backing south to south-westerly wind.");
  TEST_PASSED();
}

// ----------------------------------------------------------------------
// Without the parts of the day the time phrases are empty
// ----------------------------------------------------------------------

void no_part_of_the_day()
{
  Settings::set(VAR + "::turn_phrases", "plain");
  Settings::set(VAR + "::specify_part_of_the_day", "false");
  Forecast forecast(14, 6);
  const string result =
      require(forecast.story,
              "en",
              "South-easterly wind 4-9 m/s, up to 12 m/s. Southerly wind, south-easterly wind.");
  Settings::set(VAR + "::specify_part_of_the_day", "true");
  if (!result.empty())
    TEST_FAILED(result.c_str());
  TEST_PASSED();
}

// ----------------------------------------------------------------------
// An initial speed range close to the next one is not reported separately
// ----------------------------------------------------------------------

void initial_range_close_to_next()
{
  Settings::set(VAR + "::turn_phrases", "plain");
  const TextGenPosixTime start(2003, 8, 14, 7, 0);
  const TextGen::WeatherPeriod period(start, hours_later(start, 30));
  ahvenanmaa.history() = TextGen::WeatherHistory();
  TextGen::WindStory story(start, sources, ahvenanmaa, period, VAR);
  string result;
  REQUIRE(story,
          "fi",
          "Voimistuvaa lounaistuulta, illasta alkaen 7-10 m/s. Perjantaina aamuyöllä itätuulta, "
          "aamupäivällä idän ja koillisen välistä tuulta.");
  TEST_PASSED();
}

// ----------------------------------------------------------------------
// The late evening (iltayö) sorts before the night, so a peak in the evening after a
// late evening time phrase is given its own time phrase
// ----------------------------------------------------------------------

void peak_after_late_evening()
{
  Settings::set(VAR + "::turn_phrases", "plain");
  Forecast forecast(14, 3);
  string result;
  REQUIRE(forecast.story,
          "fi",
          "Voimistuvaa kaakkoistuulta, aluksi 2-6 m/s, ylimmillään 8 m/s, aamupäivästä alkaen "
          "etelätuulta, iltayöstä alkaen kaakkoistuulta 4-9 m/s, illalla ylimmillään 12 m/s.");
  TEST_PASSED();
}

// ----------------------------------------------------------------------
// A wind calming down later in the forecast gets its own sentence. The data
// is made calm (0.2 m/s) from 15.8.2003 00 UTC on.
// ----------------------------------------------------------------------

void wind_calms_down()
{
  Settings::set(VAR + "::turn_phrases", "plain");

  auto calmdata = std::make_shared<NFmiQueryData>("data/skandinavia_pinta.sqd", false);
  {
    NFmiFastQueryInfo q(calmdata.get());
    if (!q.Param(kFmiWindSpeedMS))
      TEST_FAILED("No wind speed in the test data");
    const NFmiMetTime calmtime(2003, 8, 15, 0);
    for (q.ResetLocation(); q.NextLocation();)
      for (q.ResetTime(); q.NextTime();)
        if (q.ValidTime().DifferenceInHours(calmtime) >= 0 && q.FloatValue() != kFloatMissing)
          q.FloatValue(0.2f);
  }

  TextGen::AnalysisSources calmsources;
  std::shared_ptr<TextGen::UserWeatherSource> weathersource(new TextGen::UserWeatherSource());
  weathersource->insert("data", calmdata);
  calmsources.setWeatherSource(weathersource);
  calmsources.setMaskSource(std::make_shared<TextGen::RegularMaskSource>());

  const TextGen::WeatherArea point("25,60.3");
  const TextGenPosixTime start(2003, 8, 14, 6, 0);
  const TextGen::WeatherPeriod period(start, hours_later(start, 30));
  TextGen::WindStory story(start, calmsources, point, period, VAR);
  string result;
  REQUIRE(story,
          "fi",
          "Kaakkoistuulta 4-6 m/s. Iltapäivästä alkaen tuuli tyyntyy. Aamuyöstä alkaen "
          "kaakkoistuulta.");
  REQUIRE(story,
          "sv",
          "Sydostlig vind 4-6 m/s. Från och med eftermiddagen avtar vinden helt. Från och med "
          "efternatten sydostlig vind.");
  REQUIRE(story,
          "en",
          "South-easterly wind 4-6 m/s. From the afternoon the wind becomes calm. South-easterly "
          "wind from the early morning.");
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
    TEST(plain_turns);
    TEST(veering_and_backing);
    TEST(turn_from_variable_wind);
    TEST(no_part_of_the_day);
    TEST(initial_range_close_to_next);
    TEST(peak_after_late_evening);
    TEST(wind_calms_down);
  }

};  // class tests

}  // namespace WindOverviewTest

int main(void)
{
  boost::locale::generator generator;
  std::locale::global(generator(""));

  NFmiSettings::Init();
  Settings::set(NFmiSettings::ToString());

  using namespace WindOverviewTest;

  cout << endl << "WindStory::overview tests" << endl << "=========================" << endl;

  std::shared_ptr<TextGen::UserWeatherSource> weathersource(new TextGen::UserWeatherSource());
  weathersource->insert("data", std::make_shared<NFmiQueryData>("data/skandinavia_pinta.sqd"));
  sources.setWeatherSource(weathersource);
  sources.setMaskSource(std::make_shared<TextGen::RegularMaskSource>());

  Settings::set("textgen::default_forecast", "data");
  Settings::set("textgen::gustspeed", "WindSpeedMS");
  Settings::set("textgen::maximumwind", "WindSpeedMS");

  dict.reset(TextGen::DictionaryFactory::create("po"));
  dict->init("fi");
  dict->init("sv");
  dict->init("en");
  dict->init("en-marine");

  tests t;
  return t.run();
}
