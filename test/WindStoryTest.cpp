/*
 * NOTE: This file is to be edited in "Windows Latin-1" encoding (NOT UTF-8)
 */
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
#include <calculator/WeatherPeriod.h>
#include <newbase/NFmiQueryData.h>
#include <newbase/NFmiSettings.h>
#include <regression/tframe.h>
#include <iostream>
#include <locale>
#include <memory>
#include <string>

using namespace std;
using namespace boost;

namespace WindStoryTest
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
 * \brief WindStory::daily_ranges
 */
// ----------------------------------------------------------------------

void wind_daily_ranges()
{
  using namespace TextGen;
  using namespace TextGen;

  AnalysisSources sources;
  const WeatherArea area("25,60");

  const string fun = "wind_daily_ranges";

  const TextGenPosixTime time1(2003, 6, 1, 0, 0);
  const TextGenPosixTime time2(2003, 6, 2, 0, 0);
  const TextGenPosixTime time3(2003, 6, 3, 0, 0);
  const TextGenPosixTime time4(2003, 6, 4, 0, 0);

  string result;

  Settings::set("a::day::starthour", "6");
  Settings::set("a::day::endhour", "18");

  // Test 1-day forecasts
  {
    const WeatherPeriod period(time1, time2);
    WindStory story(time1, sources, area, period, "a");

    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");

    Settings::set("a::today::phrases", "none,today,tomorrow,weekday");

    Settings::set("a::fake::day1::direction::mean", "0,0");
    //
    REQUIRE(story, "fi", fun, "Pohjoistuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "Nordlig vind 0-2 m/s.");
    REQUIRE(story, "en", fun, "Northerly wind 0-2 m/s.");

    Settings::set("a::fake::day1::direction::mean", "0,30");
    //
    REQUIRE(story, "fi", fun, "Pohjoisenpuoleista tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "Vind omkring nord 0-2 m/s.");
    REQUIRE(story, "en", fun, "Mainly northerly wind 0-2 m/s.");

    Settings::set("a::fake::day1::direction::mean", "0,50");
    //
    REQUIRE(story, "fi", fun, "Suunnaltaan vaihtelevaa tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "Varierande vind 0-2 m/s.");
    REQUIRE(story, "en", fun, "Variable wind 0-2 m/s.");

    Settings::set("a::today::phrases", "today,tomorrow,weekday");

    Settings::set("a::fake::day1::direction::mean", "0,0");
    //
    REQUIRE(story, "fi", fun, "Tänään pohjoistuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "I dag nordlig vind 0-2 m/s.");
    REQUIRE(story, "en", fun, "Today northerly wind 0-2 m/s.");
  }

  // Test 1-day forecast for tomorrow
  {
    const WeatherPeriod period(time2, time3);
    WindStory story(time1, sources, area, period, "a");

    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day1::direction::mean", "0,0");

    Settings::set("a::today::phrases", "none,today,tomorrow,weekday");
    //
    REQUIRE(story, "fi", fun, "Huomenna pohjoistuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "I morgon nordlig vind 0-2 m/s.");
    REQUIRE(story, "en", fun, "Tomorrow northerly wind 0-2 m/s.");

    Settings::set("a::today::phrases", "today,tomorrow,weekday");
    //
    REQUIRE(story, "fi", fun, "Huomenna pohjoistuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "I morgon nordlig vind 0-2 m/s.");
    REQUIRE(story, "en", fun, "Tomorrow northerly wind 0-2 m/s.");
  }

  // Test 1-day forecast for a later day
  {
    const WeatherPeriod period(time3, time4);
    WindStory story(time1, sources, area, period, "a");

    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day1::direction::mean", "0,0");

    Settings::set("a::today::phrases", "none,today,tomorrow,weekday");
    //
    REQUIRE(story, "fi", fun, "Tiistaina pohjoistuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "På tisdag nordlig vind 0-2 m/s.");
    REQUIRE(story, "en", fun, "On Tuesday northerly wind 0-2 m/s.");
  }

  // Test 2-day forecast starting today
  {
    const WeatherPeriod period(time1, time3);
    WindStory story(time1, sources, area, period, "a");

    Settings::set("a::today::phrases", "none,today,tomorrow,weekday");
    Settings::set("a::next_day::phrases", "tomorrow,following_day,weekday");
    Settings::set("a::days::phrases", "none,today,tomorrow,followingday,weekday");

    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day2::speed::mean", "3,0");
    Settings::set("a::fake::day2::speed::minimum", "4,0");
    Settings::set("a::fake::day2::speed::maximum", "5,0");

    Settings::set("a::fake::day1::direction::mean", "0,0");
    Settings::set("a::fake::day2::direction::mean", "90,0");
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    //
    REQUIRE(story, "fi", fun, "Pohjoistuulta 0-2 m/s, huomenna itätuulta 4-5 m/s.");
    REQUIRE(story, "sv", fun, "Nordlig vind 0-2 m/s, i morgon ostlig vind 4-5 m/s.");
    REQUIRE(story, "en", fun, "Northerly wind 0-2 m/s, tomorrow easterly wind 4-5 m/s.");

    Settings::set("a::fake::day1::direction::mean", "0,0");
    Settings::set("a::fake::day2::direction::mean", "90,0");
    Settings::set("a::fake::days1-2::direction::mean", "45,30");
    //
    REQUIRE(story, "fi", fun, "Koillisenpuoleista tuulta 0-2 m/s, huomenna 4-5 m/s.");
    REQUIRE(story, "sv", fun, "Vind omkring nordost 0-2 m/s, i morgon 4-5 m/s.");
    REQUIRE(story, "en", fun, "Mainly north-easterly wind 0-2 m/s, tomorrow 4-5 m/s.");

    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day2::speed::mean", "1,0");
    Settings::set("a::fake::day2::speed::minimum", "0,0");
    Settings::set("a::fake::day2::speed::maximum", "2,0");

    Settings::set("a::fake::day1::direction::mean", "0,0");
    Settings::set("a::fake::day2::direction::mean", "90,0");
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    //
    REQUIRE(story, "fi", fun, "Pohjoistuulta 0-2 m/s, huomenna itätuulta.");
    REQUIRE(story, "sv", fun, "Nordlig vind 0-2 m/s, i morgon ostlig vind.");
    REQUIRE(story, "en", fun, "Northerly wind 0-2 m/s, tomorrow easterly wind.");

    Settings::set("a::days::phrases", "none,today,tomorrow,followingday,weekday");
    Settings::set("a::fake::day1::direction::mean", "0,0");
    Settings::set("a::fake::day2::direction::mean", "90,0");
    Settings::set("a::fake::days1-2::direction::mean", "45,30");
    //
    REQUIRE(story, "fi", fun, "Koillisenpuoleista tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "Vind omkring nordost 0-2 m/s.");
    REQUIRE(story, "en", fun, "Mainly north-easterly wind 0-2 m/s.");

    Settings::set("a::days::phrases", "today,tomorrow,followingday,weekday,none");
    //
    REQUIRE(story, "fi", fun, "Tänään ja huomenna koillisenpuoleista tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "I dag och i morgon vind omkring nordost 0-2 m/s.");
    REQUIRE(story, "en", fun, "Today and tomorrow mainly north-easterly wind 0-2 m/s.");

    Settings::set("a::days::phrases", "today,weekday,tomorrow,followingday,none");
    //
    REQUIRE(story, "fi", fun, "Tänään ja maanantaina koillisenpuoleista tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "I dag och på måndag vind omkring nordost 0-2 m/s.");
    REQUIRE(story, "en", fun, "Today and on Monday mainly north-easterly wind 0-2 m/s.");
  }

  // Test 2-day forecast starting tomorrow
  {
    const WeatherPeriod period(time2, time4);
    WindStory story(time1, sources, area, period, "a");

    Settings::set("a::today::phrases", "none,today,tomorrow,weekday");
    Settings::set("a::next_day::phrases", "tomorrow,following_day,weekday");
    Settings::set("a::days::phrases", "none,today,tomorrow,followingday,weekday");

    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day2::speed::mean", "3,0");
    Settings::set("a::fake::day2::speed::minimum", "4,0");
    Settings::set("a::fake::day2::speed::maximum", "5,0");

    Settings::set("a::fake::day1::direction::mean", "0,0");
    Settings::set("a::fake::day2::direction::mean", "90,0");
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    //
    REQUIRE(story, "fi", fun, "Huomenna pohjoistuulta 0-2 m/s, tiistaina itätuulta 4-5 m/s.");
    REQUIRE(story, "sv", fun, "I morgon nordlig vind 0-2 m/s, på tisdag ostlig vind 4-5 m/s.");
    REQUIRE(story, "en", fun, "Tomorrow northerly wind 0-2 m/s, on Tuesday easterly wind 4-5 m/s.");

    Settings::set("a::fake::day1::direction::mean", "0,0");
    Settings::set("a::fake::day2::direction::mean", "90,0");
    Settings::set("a::fake::days1-2::direction::mean", "45,30");
    //
    REQUIRE(story, "fi", fun, "Huomenna koillisenpuoleista tuulta 0-2 m/s, tiistaina 4-5 m/s.");
    REQUIRE(story, "sv", fun, "I morgon vind omkring nordost 0-2 m/s, på tisdag 4-5 m/s.");
    REQUIRE(story, "en", fun, "Tomorrow mainly north-easterly wind 0-2 m/s, on Tuesday 4-5 m/s.");

    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day2::speed::mean", "1,0");
    Settings::set("a::fake::day2::speed::minimum", "0,0");
    Settings::set("a::fake::day2::speed::maximum", "2,0");

    Settings::set("a::fake::day1::direction::mean", "0,0");
    Settings::set("a::fake::day2::direction::mean", "90,0");
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    //
    REQUIRE(story, "fi", fun, "Huomenna pohjoistuulta 0-2 m/s, tiistaina itätuulta.");
    REQUIRE(story, "sv", fun, "I morgon nordlig vind 0-2 m/s, på tisdag ostlig vind.");
    REQUIRE(story, "en", fun, "Tomorrow northerly wind 0-2 m/s, on Tuesday easterly wind.");

    Settings::set("a::days::phrases", "none,today,tomorrow,followingday,weekday");
    Settings::set("a::fake::day1::direction::mean", "0,0");
    Settings::set("a::fake::day2::direction::mean", "90,0");
    Settings::set("a::fake::days1-2::direction::mean", "45,30");
    //
    REQUIRE(story, "fi", fun, "Huomenna ja seuraavana päivänä koillisenpuoleista tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "I morgon och följande dag vind omkring nordost 0-2 m/s.");
    REQUIRE(story, "en", fun, "Tomorrow and the following day mainly north-easterly wind 0-2 m/s.");

    Settings::set("a::days::phrases", "today,tomorrow,followingday,weekday,none");
    //
    REQUIRE(story, "fi", fun, "Huomenna ja seuraavana päivänä koillisenpuoleista tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "I morgon och följande dag vind omkring nordost 0-2 m/s.");
    REQUIRE(story, "en", fun, "Tomorrow and the following day mainly north-easterly wind 0-2 m/s.");

    Settings::set("a::days::phrases", "weekday");
    //
    REQUIRE(story, "fi", fun, "Maanantaina ja tiistaina koillisenpuoleista tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "På måndag och på tisdag vind omkring nordost 0-2 m/s.");
    REQUIRE(story, "en", fun, "On Monday and on Tuesday mainly north-easterly wind 0-2 m/s.");
  }

  // Test 3-day forecast starting today
  {
    const WeatherPeriod period(time1, time4);
    WindStory story(time1, sources, area, period, "a");

    Settings::set("a::today::phrases", "none,today,tomorrow,weekday");
    Settings::set("a::next_day::phrases", "tomorrow,following_day,weekday");
    Settings::set("a::days::phrases", "none,today,tomorrow,followingday,weekday");

    // W1<>W2<>W3

    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day2::speed::minimum", "3,0");
    Settings::set("a::fake::day2::speed::mean", "4,0");
    Settings::set("a::fake::day2::speed::maximum", "5,0");
    Settings::set("a::fake::day3::speed::minimum", "6,0");
    Settings::set("a::fake::day3::speed::mean", "7,0");
    Settings::set("a::fake::day3::speed::maximum", "8,0");

    // D1<>D2<>D3
    Settings::set("a::fake::day1::direction::mean", "0,0");
    Settings::set("a::fake::day2::direction::mean", "90,0");
    Settings::set("a::fake::day3::direction::mean", "180,0");
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,90");
    //
    REQUIRE(story,
            "fi",
            fun,
            "Pohjoistuulta 0-2 m/s, huomenna itätuulta 3-5 m/s, tiistaina etelätuulta 6-8 m/s.");
    REQUIRE(story,
            "sv",
            fun,
            "Nordlig vind 0-2 m/s, i morgon ostlig vind 3-5 m/s, på tisdag sydlig vind 6-8 m/s.");
    REQUIRE(story,
            "en",
            fun,
            "Northerly wind 0-2 m/s, tomorrow easterly wind 3-5 m/s, on Tuesday southerly wind 6-8 "
            "m/s.");

    // D1==D2<>D3
    Settings::set("a::fake::days1-2::direction::mean", "45,30");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,90");
    //
    REQUIRE(story,
            "fi",
            fun,
            "Koillisenpuoleista tuulta 0-2 m/s, huomenna 3-5 m/s, tiistaina etelätuulta 6-8 m/s.");
    REQUIRE(story,
            "sv",
            fun,
            "Vind omkring nordost 0-2 m/s, i morgon 3-5 m/s, på tisdag sydlig vind 6-8 m/s.");
    REQUIRE(
        story,
        "en",
        fun,
        "Mainly north-easterly wind 0-2 m/s, tomorrow 3-5 m/s, on Tuesday southerly wind 6-8 m/s.");

    // D1<>D2==D3
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,30");
    Settings::set("a::fake::days1-3::direction::mean", "90,90");
    //
    REQUIRE(story,
            "fi",
            fun,
            "Pohjoistuulta 0-2 m/s, huomenna kaakonpuoleista tuulta 3-5 m/s, tiistaina 6-8 m/s.");
    REQUIRE(story,
            "sv",
            fun,
            "Nordlig vind 0-2 m/s, i morgon vind omkring sydost 3-5 m/s, på tisdag 6-8 m/s.");
    REQUIRE(
        story,
        "en",
        fun,
        "Northerly wind 0-2 m/s, tomorrow mainly south-easterly wind 3-5 m/s, on Tuesday 6-8 m/s.");

    // D1==D2==D3
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,30");
    //
    REQUIRE(story, "fi", fun, "Idänpuoleista tuulta 0-2 m/s, huomenna 3-5 m/s, tiistaina 6-8 m/s.");
    REQUIRE(story, "sv", fun, "Vind omkring ost 0-2 m/s, i morgon 3-5 m/s, på tisdag 6-8 m/s.");
    REQUIRE(
        story, "en", fun, "Mainly easterly wind 0-2 m/s, tomorrow 3-5 m/s, on Tuesday 6-8 m/s.");

    // W1==W2<>W3

    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day2::speed::minimum", "0,0");
    Settings::set("a::fake::day2::speed::mean", "1,0");
    Settings::set("a::fake::day2::speed::maximum", "2,0");
    Settings::set("a::fake::day3::speed::minimum", "6,0");
    Settings::set("a::fake::day3::speed::mean", "7,0");
    Settings::set("a::fake::day3::speed::maximum", "8,0");

    // D1<>D2<>D3
    Settings::set("a::fake::day1::direction::mean", "0,0");
    Settings::set("a::fake::day2::direction::mean", "90,0");
    Settings::set("a::fake::day3::direction::mean", "180,0");
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,90");
    //
    REQUIRE(story,
            "fi",
            fun,
            "Pohjoistuulta 0-2 m/s, huomenna itätuulta, tiistaina etelätuulta 6-8 m/s.");
    REQUIRE(story,
            "sv",
            fun,
            "Nordlig vind 0-2 m/s, i morgon ostlig vind, på tisdag sydlig vind 6-8 m/s.");
    REQUIRE(story,
            "en",
            fun,
            "Northerly wind 0-2 m/s, tomorrow easterly wind, on Tuesday southerly wind 6-8 m/s.");

    // D1==D2<>D3
    Settings::set("a::fake::days1-2::direction::mean", "45,30");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,90");
    REQUIRE(story, "fi", fun, "Koillisenpuoleista tuulta 0-2 m/s, tiistaina etelätuulta 6-8 m/s.");
    REQUIRE(story, "sv", fun, "Vind omkring nordost 0-2 m/s, på tisdag sydlig vind 6-8 m/s.");
    REQUIRE(
        story, "en", fun, "Mainly north-easterly wind 0-2 m/s, on Tuesday southerly wind 6-8 m/s.");

    // D1<>D2==D3
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,30");
    Settings::set("a::fake::days1-3::direction::mean", "90,90");
    REQUIRE(story,
            "fi",
            fun,
            "Pohjoistuulta 0-2 m/s, huomenna kaakonpuoleista tuulta, tiistaina 6-8 m/s.");
    REQUIRE(
        story, "sv", fun, "Nordlig vind 0-2 m/s, i morgon vind omkring sydost, på tisdag 6-8 m/s.");
    REQUIRE(story,
            "en",
            fun,
            "Northerly wind 0-2 m/s, tomorrow mainly south-easterly wind, on Tuesday 6-8 m/s.");

    // W1<>W2==W3

    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day2::speed::minimum", "3,0");
    Settings::set("a::fake::day2::speed::mean", "4,0");
    Settings::set("a::fake::day2::speed::maximum", "5,0");
    Settings::set("a::fake::day3::speed::minimum", "3,0");
    Settings::set("a::fake::day3::speed::mean", "4,0");
    Settings::set("a::fake::day3::speed::maximum", "5,0");

    // D1<>D2<>D3
    Settings::set("a::fake::day1::direction::mean", "0,0");
    Settings::set("a::fake::day2::direction::mean", "90,0");
    Settings::set("a::fake::day3::direction::mean", "180,0");
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,90");
    REQUIRE(story,
            "fi",
            fun,
            "Pohjoistuulta 0-2 m/s, huomenna itätuulta 3-5 m/s, tiistaina etelätuulta.");
    REQUIRE(story,
            "sv",
            fun,
            "Nordlig vind 0-2 m/s, i morgon ostlig vind 3-5 m/s, på tisdag sydlig vind.");
    REQUIRE(story,
            "en",
            fun,
            "Northerly wind 0-2 m/s, tomorrow easterly wind 3-5 m/s, on Tuesday southerly wind.");

    // D1==D2<>D3
    Settings::set("a::fake::days1-2::direction::mean", "45,30");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,90");
    REQUIRE(story,
            "fi",
            fun,
            "Koillisenpuoleista tuulta 0-2 m/s, huomenna 3-5 m/s, tiistaina etelätuulta.");
    REQUIRE(
        story, "sv", fun, "Vind omkring nordost 0-2 m/s, i morgon 3-5 m/s, på tisdag sydlig vind.");
    REQUIRE(story,
            "en",
            fun,
            "Mainly north-easterly wind 0-2 m/s, tomorrow 3-5 m/s, on Tuesday southerly wind.");

    // D1<>D2==D3
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,30");
    Settings::set("a::fake::days1-3::direction::mean", "90,90");
    REQUIRE(story,
            "fi",
            fun,
            "Pohjoistuulta 0-2 m/s, maanantaista alkaen kaakonpuoleista tuulta 3-5 m/s.");
    REQUIRE(
        story, "sv", fun, "Nordlig vind 0-2 m/s, från och med måndag vind omkring sydost 3-5 m/s.");
    REQUIRE(story,
            "en",
            fun,
            "Northerly wind 0-2 m/s, from Monday onwards mainly south-easterly wind 3-5 m/s.");

    // D1==D2==D3
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,30");
    REQUIRE(story, "fi", fun, "Idänpuoleista tuulta 0-2 m/s, maanantaista alkaen 3-5 m/s.");
    REQUIRE(story, "sv", fun, "Vind omkring ost 0-2 m/s, från och med måndag 3-5 m/s.");
    REQUIRE(story, "en", fun, "Mainly easterly wind 0-2 m/s, from Monday onwards 3-5 m/s.");

    // W1==W2==W3

    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day2::speed::minimum", "0,0");
    Settings::set("a::fake::day2::speed::mean", "1,0");
    Settings::set("a::fake::day2::speed::maximum", "2,0");
    Settings::set("a::fake::day3::speed::minimum", "0,0");
    Settings::set("a::fake::day3::speed::mean", "1,0");
    Settings::set("a::fake::day3::speed::maximum", "2,0");

    // D1<>D2<>D3
    Settings::set("a::fake::day1::direction::mean", "0,0");
    Settings::set("a::fake::day2::direction::mean", "90,0");
    Settings::set("a::fake::day3::direction::mean", "180,0");
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,90");
    REQUIRE(story, "fi", fun, "Pohjoistuulta 0-2 m/s, huomenna itätuulta, tiistaina etelätuulta.");
    REQUIRE(story, "sv", fun, "Nordlig vind 0-2 m/s, i morgon ostlig vind, på tisdag sydlig vind.");
    REQUIRE(story,
            "en",
            fun,
            "Northerly wind 0-2 m/s, tomorrow easterly wind, on Tuesday southerly wind.");

    // D1==D2<>D3
    Settings::set("a::fake::days1-2::direction::mean", "45,30");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,90");
    REQUIRE(story, "fi", fun, "Koillisenpuoleista tuulta 0-2 m/s, tiistaina etelätuulta.");
    REQUIRE(story, "sv", fun, "Vind omkring nordost 0-2 m/s, på tisdag sydlig vind.");
    REQUIRE(story, "en", fun, "Mainly north-easterly wind 0-2 m/s, on Tuesday southerly wind.");

    // D1<>D2==D3
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,30");
    Settings::set("a::fake::days1-3::direction::mean", "90,90");
    REQUIRE(story, "fi", fun, "Pohjoistuulta 0-2 m/s, maanantaista alkaen kaakonpuoleista tuulta.");
    REQUIRE(story, "sv", fun, "Nordlig vind 0-2 m/s, från och med måndag vind omkring sydost.");
    REQUIRE(story,
            "en",
            fun,
            "Northerly wind 0-2 m/s, from Monday onwards mainly south-easterly wind.");

    // D1==D2==D3
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,30");
    REQUIRE(story, "fi", fun, "Idänpuoleista tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "Vind omkring ost 0-2 m/s.");
    REQUIRE(story, "en", fun, "Mainly easterly wind 0-2 m/s.");
  }

  // SAME THING ALL OVER AGAIN, BUT WITH VARIABLE WINDS

  // Test 1-day forecasts
  {
    const WeatherPeriod period(time1, time2);
    WindStory story(time1, sources, area, period, "a");

    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");

    Settings::set("a::today::phrases", "none,today,tomorrow,weekday");

    Settings::set("a::fake::day1::direction::mean", "0,50");
    REQUIRE(story, "fi", fun, "Suunnaltaan vaihtelevaa tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "Varierande vind 0-2 m/s.");
    REQUIRE(story, "en", fun, "Variable wind 0-2 m/s.");

    Settings::set("a::today::phrases", "today,tomorrow,weekday");

    Settings::set("a::fake::day1::direction::mean", "0,50");
    REQUIRE(story, "fi", fun, "Tänään suunnaltaan vaihtelevaa tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "I dag varierande vind 0-2 m/s.");
    REQUIRE(story, "en", fun, "Today variable wind 0-2 m/s.");
  }

  // Test 1-day forecast for tomorrow

  {
    const WeatherPeriod period(time2, time3);
    WindStory story(time1, sources, area, period, "a");

    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day1::direction::mean", "0,50");

    Settings::set("a::today::phrases", "none,today,tomorrow,weekday");
    REQUIRE(story, "fi", fun, "Huomenna suunnaltaan vaihtelevaa tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "I morgon varierande vind 0-2 m/s.");
    REQUIRE(story, "en", fun, "Tomorrow variable wind 0-2 m/s.");

    Settings::set("a::today::phrases", "today,tomorrow,weekday");
    REQUIRE(story, "fi", fun, "Huomenna suunnaltaan vaihtelevaa tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "I morgon varierande vind 0-2 m/s.");
    REQUIRE(story, "en", fun, "Tomorrow variable wind 0-2 m/s.");
  }

  // Test 1-day forecast for a later day

  {
    const WeatherPeriod period(time3, time4);
    WindStory story(time1, sources, area, period, "a");

    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day1::direction::mean", "0,50");

    Settings::set("a::today::phrases", "none,today,tomorrow,weekday");
    REQUIRE(story, "fi", fun, "Tiistaina suunnaltaan vaihtelevaa tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "På tisdag varierande vind 0-2 m/s.");
    REQUIRE(story, "en", fun, "On Tuesday variable wind 0-2 m/s.");
  }

  // Test 2-day forecast starting today

  {
    const WeatherPeriod period(time1, time3);
    WindStory story(time1, sources, area, period, "a");

    Settings::set("a::today::phrases", "none,today,tomorrow,weekday");
    Settings::set("a::next_day::phrases", "tomorrow,following_day,weekday");
    Settings::set("a::days::phrases", "none,today,tomorrow,followingday,weekday");

    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day2::speed::mean", "3,0");
    Settings::set("a::fake::day2::speed::minimum", "4,0");
    Settings::set("a::fake::day2::speed::maximum", "5,0");

    Settings::set("a::fake::day1::direction::mean", "0,50");
    Settings::set("a::fake::day2::direction::mean", "90,50");
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    REQUIRE(story, "fi", fun, "Suunnaltaan vaihtelevaa tuulta 0-2 m/s, huomenna 4-5 m/s.");
    REQUIRE(story, "sv", fun, "Varierande vind 0-2 m/s, i morgon 4-5 m/s.");
    REQUIRE(story, "en", fun, "Variable wind 0-2 m/s, tomorrow 4-5 m/s.");
  }

  // Test 3-day forecast starting today

  {
    const WeatherPeriod period(time1, time4);
    WindStory story(time1, sources, area, period, "a");

    Settings::set("a::today::phrases", "none,today,tomorrow,weekday");
    Settings::set("a::next_day::phrases", "tomorrow,following_day,weekday");
    Settings::set("a::days::phrases", "none,today,tomorrow,followingday,weekday");

    // W1<>W2<>W3

    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day2::speed::minimum", "3,0");
    Settings::set("a::fake::day2::speed::mean", "4,0");
    Settings::set("a::fake::day2::speed::maximum", "5,0");
    Settings::set("a::fake::day3::speed::minimum", "6,0");
    Settings::set("a::fake::day3::speed::mean", "7,0");
    Settings::set("a::fake::day3::speed::maximum", "8,0");

    Settings::set("a::fake::day1::direction::mean", "0,50");
    Settings::set("a::fake::day2::direction::mean", "90,50");
    Settings::set("a::fake::day3::direction::mean", "180,50");
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,50");
    REQUIRE(story,
            "fi",
            fun,
            "Suunnaltaan vaihtelevaa tuulta 0-2 m/s, huomenna 3-5 m/s, tiistaina 6-8 m/s.");
    REQUIRE(story, "sv", fun, "Varierande vind 0-2 m/s, i morgon 3-5 m/s, på tisdag 6-8 m/s.");
    REQUIRE(story, "en", fun, "Variable wind 0-2 m/s, tomorrow 3-5 m/s, on Tuesday 6-8 m/s.");

    // W1==W2<>W3

    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day2::speed::minimum", "0,0");
    Settings::set("a::fake::day2::speed::mean", "1,0");
    Settings::set("a::fake::day2::speed::maximum", "2,0");
    Settings::set("a::fake::day3::speed::minimum", "6,0");
    Settings::set("a::fake::day3::speed::mean", "7,0");
    Settings::set("a::fake::day3::speed::maximum", "8,0");

    Settings::set("a::fake::day1::direction::mean", "0,50");
    Settings::set("a::fake::day2::direction::mean", "90,50");
    Settings::set("a::fake::day3::direction::mean", "180,50");
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,50");
    REQUIRE(story, "fi", fun, "Suunnaltaan vaihtelevaa tuulta 0-2 m/s, tiistaina 6-8 m/s.");
    REQUIRE(story, "sv", fun, "Varierande vind 0-2 m/s, på tisdag 6-8 m/s.");
    REQUIRE(story, "en", fun, "Variable wind 0-2 m/s, on Tuesday 6-8 m/s.");

    // W1<>W2==W3

    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day2::speed::minimum", "3,0");
    Settings::set("a::fake::day2::speed::mean", "4,0");
    Settings::set("a::fake::day2::speed::maximum", "5,0");
    Settings::set("a::fake::day3::speed::minimum", "3,0");
    Settings::set("a::fake::day3::speed::mean", "4,0");
    Settings::set("a::fake::day3::speed::maximum", "5,0");

    Settings::set("a::fake::day1::direction::mean", "0,50");
    Settings::set("a::fake::day2::direction::mean", "90,50");
    Settings::set("a::fake::day3::direction::mean", "180,50");
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,50");

    REQUIRE(
        story, "fi", fun, "Suunnaltaan vaihtelevaa tuulta 0-2 m/s, maanantaista alkaen 3-5 m/s.");
    REQUIRE(story, "sv", fun, "Varierande vind 0-2 m/s, från och med måndag 3-5 m/s.");
    REQUIRE(story, "en", fun, "Variable wind 0-2 m/s, from Monday onwards 3-5 m/s.");

    // W1==W2==W3

    Settings::set("a::fake::day1::speed::minimum", "0,0");
    Settings::set("a::fake::day1::speed::mean", "1,0");
    Settings::set("a::fake::day1::speed::maximum", "2,0");
    Settings::set("a::fake::day2::speed::minimum", "0,0");
    Settings::set("a::fake::day2::speed::mean", "1,0");
    Settings::set("a::fake::day2::speed::maximum", "2,0");
    Settings::set("a::fake::day3::speed::minimum", "0,0");
    Settings::set("a::fake::day3::speed::mean", "1,0");
    Settings::set("a::fake::day3::speed::maximum", "2,0");

    Settings::set("a::fake::day1::direction::mean", "0,50");
    Settings::set("a::fake::day2::direction::mean", "90,50");
    Settings::set("a::fake::day3::direction::mean", "180,50");
    Settings::set("a::fake::days1-2::direction::mean", "45,50");
    Settings::set("a::fake::days2-3::direction::mean", "135,50");
    Settings::set("a::fake::days1-3::direction::mean", "90,50");

    REQUIRE(story, "fi", fun, "Suunnaltaan vaihtelevaa tuulta 0-2 m/s.");
    REQUIRE(story, "sv", fun, "Varierande vind 0-2 m/s.");
    REQUIRE(story, "en", fun, "Variable wind 0-2 m/s.");
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test that WindStory::anomaly() names the day when the period is over 24 hours
 */
// ----------------------------------------------------------------------

void wind_anomaly_named_day()
{
  using namespace TextGen;

  AnalysisSources sources;

  const string fun = "wind_anomaly";

  // Two summer days, the story is on the latter one (a Tuesday)
  const TextGenPosixTime time1(2009, 6, 15, 6, 0);
  const TextGenPosixTime time2(2009, 6, 16, 18, 0);
  const WeatherPeriod period(time1, time2);

  string result;

  Settings::set("wd::day::starthour", "6");
  Settings::set("wd::day::endhour", "18");
  Settings::set("wd::today::phrases", "weekday");

  // Half of the area is coast

  Settings::set("wd::fake::area_percentage", "50.0");

  auto windspeed = [](const string& inland, const string& coast)
  {
    for (const string part : {"morning", "afternoon"})
      for (const string stat : {"min", "max", "mean"})
      {
        for (const string where : {"area", "inland", "coast"})
          Settings::set("wd::fake::temperature::" + part + "::" + where + "::" + stat, "15,0");
        Settings::set("wd::fake::windspeed::" + part + "::inland::" + stat, inland);
        Settings::set("wd::fake::windspeed::" + part + "::coast::" + stat, coast);
        Settings::set("wd::fake::windchill::" + part + "::inland::" + stat, "15,0");
        Settings::set("wd::fake::windchill::" + part + "::coast::" + stat, "15,0");
      }
  };

  // Windy everywhere

  // A new story for each text, since the area remembers the days which have been mentioned

  windspeed("8,0", "8,0");
  {
    WindStory story(time1, sources, WeatherArea("25,60"), period, "wd");
    REQUIRE(story, "fi", fun, "Tiistaina on tuulista.");
  }
  {
    WindStory story(time1, sources, WeatherArea("25,60"), period, "wd");
    REQUIRE(story, "sv", fun, "På tisdag är det blåsigt.");
  }
  {
    WindStory story(time1, sources, WeatherArea("25,60"), period, "wd");
    REQUIRE(story, "en", fun, "It is windy on Tuesday.");
  }

  // Very windy on the coast and almost as windy inland

  windspeed("9,0", "10,0");
  {
    WindStory story(time1, sources, WeatherArea("25,60"), period, "wd");
    REQUIRE(story, "fi", fun, "Tiistaina on hyvin tuulista.");
  }
  {
    WindStory story(time1, sources, WeatherArea("25,60"), period, "wd");
    REQUIRE(story, "sv", fun, "På tisdag är det mycket blåsigt.");
  }
  {
    WindStory story(time1, sources, WeatherArea("25,60"), period, "wd");
    REQUIRE(story, "en", fun, "It is very windy on Tuesday.");
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test the wind chill sentences of WindStory::anomaly()
 */
// ----------------------------------------------------------------------

void wind_anomaly_windchill()
{
  using namespace TextGen;

  AnalysisSources sources;
  const WeatherArea area("25,60");

  const string fun = "wind_anomaly";

  // A winter day
  const TextGenPosixTime time1(2009, 1, 15, 6, 0);
  const TextGenPosixTime time2(2009, 1, 15, 18, 0);
  const WeatherPeriod period(time1, time2);
  WindStory story(time1, sources, area, period, "wa");

  string result;

  Settings::set("wa::day::starthour", "6");
  Settings::set("wa::day::endhour", "18");

  // An inland area with weak wind and a temperature of -25 degrees

  Settings::set("wa::fake::area_percentage", "0.0");

  for (const string part : {"morning", "afternoon"})
    for (const string stat : {"min", "max", "mean"})
    {
      Settings::set("wa::fake::temperature::" + part + "::area::" + stat, "-25,0");
      Settings::set("wa::fake::temperature::" + part + "::inland::" + stat, "-25,0");
      Settings::set("wa::fake::temperature::" + part + "::coast::" + stat, "32700,0");
      Settings::set("wa::fake::windspeed::" + part + "::inland::" + stat, "3,0");
      Settings::set("wa::fake::windspeed::" + part + "::coast::" + stat, "32700,0");
      Settings::set("wa::fake::windchill::" + part + "::coast::" + stat, "32700,0");
    }

  auto windchill = [](const string& part, const string& value)
  {
    for (const string stat : {"min", "max", "mean"})
      Settings::set("wa::fake::windchill::" + part + "::inland::" + stat, value);
  };

  // No wind chill
  windchill("morning", "-26,0");
  windchill("afternoon", "-26,0");
  REQUIRE(story, "fi", fun, "");

  // Wind chill all day
  windchill("morning", "-34,0");
  windchill("afternoon", "-34,0");
  REQUIRE(story, "fi", fun, "Pakkanen on purevaa.");

  // Extreme wind chill in the morning
  windchill("morning", "-40,0");
  windchill("afternoon", "-30,0");
  REQUIRE(story, "fi", fun, "Aamupäivällä pakkanen on erittäin purevaa.");

  // Extreme wind chill in the afternoon
  windchill("morning", "-30,0");
  windchill("afternoon", "-40,0");
  REQUIRE(story, "fi", fun, "Iltapäivällä pakkanen on erittäin purevaa.");

  // Extreme wind chill all day
  windchill("morning", "-40,0");
  windchill("afternoon", "-38,0");
  REQUIRE(story, "fi", fun, "Pakkanen on erittäin purevaa.");
  REQUIRE(story, "sv", fun, "Kölden är mycket bitande.");
  REQUIRE(story, "en", fun, "The frost is very biting.");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test that WindStory::anomaly() uses the colder of the coast and inland wind chill
 */
// ----------------------------------------------------------------------

void wind_anomaly_windchill_coast()
{
  using namespace TextGen;

  AnalysisSources sources;
  const WeatherArea area("25,60");

  const string fun = "wind_anomaly";

  // A winter day
  const TextGenPosixTime time1(2009, 1, 15, 6, 0);
  const TextGenPosixTime time2(2009, 1, 15, 18, 0);
  const WeatherPeriod period(time1, time2);
  WindStory story(time1, sources, area, period, "wc");

  string result;

  Settings::set("wc::day::starthour", "6");
  Settings::set("wc::day::endhour", "18");

  // Half of the area is coast, weak wind and a temperature of -25 degrees everywhere

  Settings::set("wc::fake::area_percentage", "50.0");

  for (const string part : {"morning", "afternoon"})
    for (const string stat : {"min", "max", "mean"})
    {
      for (const string where : {"area", "inland", "coast"})
        Settings::set("wc::fake::temperature::" + part + "::" + where + "::" + stat, "-25,0");
      Settings::set("wc::fake::windspeed::" + part + "::inland::" + stat, "3,0");
      Settings::set("wc::fake::windspeed::" + part + "::coast::" + stat, "3,0");
    }

  auto windchill = [](const string& part, const string& where, const string& value)
  {
    for (const string stat : {"min", "max", "mean"})
      Settings::set("wc::fake::windchill::" + part + "::" + where + "::" + stat, value);
  };

  // Extreme wind chill inland in the afternoon, milder on the coast
  windchill("morning", "inland", "-30,0");
  windchill("morning", "coast", "-30,0");
  windchill("afternoon", "inland", "-40,0");
  windchill("afternoon", "coast", "-28,0");
  REQUIRE(story, "fi", fun, "Iltapäivällä sisämaassa pakkanen on erittäin purevaa.");

  // Extreme wind chill on the coast in the morning, milder inland
  windchill("morning", "inland", "-30,0");
  windchill("morning", "coast", "-40,0");
  windchill("afternoon", "inland", "-30,0");
  windchill("afternoon", "coast", "-30,0");
  REQUIRE(story, "fi", fun, "Aamupäivällä rannikolla pakkanen on erittäin purevaa.");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test the morning and afternoon windiness of WindStory::anomaly() on real data
 *
 * The afternoon is 12-18, so a windy morning and a calmer afternoon are told apart
 */
// ----------------------------------------------------------------------

void wind_anomaly_afternoon()
{
  using namespace TextGen;

  AnalysisSources sources;
  std::shared_ptr<UserWeatherSource> weathersource(new UserWeatherSource());
  weathersource->insert("data", std::make_shared<NFmiQueryData>("data/skandinavia_pinta.sqd"));
  sources.setWeatherSource(weathersource);
  sources.setMaskSource(std::make_shared<RegularMaskSource>());

  Settings::set("textgen::default_forecast", "data");
  Settings::set("wn::day::starthour", "6");
  Settings::set("wn::day::endhour", "18");

  const string fun = "wind_anomaly";
  const WeatherArea area("22,61");
  const TextGenPosixTime time1(2003, 8, 14, 6, 0);
  const TextGenPosixTime time2(2003, 8, 14, 18, 0);
  const WeatherPeriod period(time1, time2);
  WindStory story(time1, sources, area, period, "wn");

  string result;
  REQUIRE(story, "fi", fun, "Aamupäivällä on tuulista.");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test the mean speed of WindStory::daily_ranges() for three similar days
 */
// ----------------------------------------------------------------------

void wind_daily_ranges_mean()
{
  using namespace TextGen;

  AnalysisSources sources;
  const WeatherArea area("25,60");

  const string fun = "wind_daily_ranges";

  const TextGenPosixTime time1(2003, 6, 1, 0, 0);
  const TextGenPosixTime time4(2003, 6, 4, 0, 0);

  const WeatherPeriod period(time1, time4);
  WindStory story(time1, sources, area, period, "m");

  string result;

  Settings::set("m::day::starthour", "6");
  Settings::set("m::day::endhour", "18");
  Settings::set("m::today::phrases", "none,today,tomorrow,weekday");
  Settings::set("m::next_day::phrases", "tomorrow,following_day,weekday");
  Settings::set("m::days::phrases", "none,today,tomorrow,followingday,weekday");

  // The range 0-9 is narrower than 10, hence the mean speed is reported instead
  Settings::set("m::mininterval", "10");

  // W1==W2==W3

  for (const string day : {"day1", "day2", "day3"})
  {
    Settings::set("m::fake::" + day + "::speed::minimum", "0,0");
    Settings::set("m::fake::" + day + "::speed::mean", "1,0");
    Settings::set("m::fake::" + day + "::speed::maximum", "9,0");
    Settings::set("m::fake::" + day + "::direction::mean", "0,0");
  }

  // D1==D2==D3
  Settings::set("m::fake::days1-2::direction::mean", "0,0");
  Settings::set("m::fake::days2-3::direction::mean", "0,0");
  Settings::set("m::fake::days1-3::direction::mean", "0,0");
  //
  REQUIRE(story, "fi", fun, "Pohjoistuulta noin 1 m/s.");

  // D1<>D2==D3
  Settings::set("m::fake::day2::direction::mean", "90,0");
  Settings::set("m::fake::day3::direction::mean", "90,0");
  Settings::set("m::fake::days1-2::direction::mean", "45,50");
  Settings::set("m::fake::days2-3::direction::mean", "90,0");
  Settings::set("m::fake::days1-3::direction::mean", "60,90");
  //
  REQUIRE(story, "fi", fun, "Pohjoistuulta noin 1 m/s, maanantaista alkaen itätuulta.");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief WindStory::range
 */
// ----------------------------------------------------------------------

void wind_range()
{
  using namespace TextGen;
  using namespace TextGen;

  AnalysisSources sources;
  const WeatherArea area("25,60");

  const string fun = "wind_range";

  const TextGenPosixTime time1(2003, 6, 1, 0, 0);
  const TextGenPosixTime time2(2003, 6, 2, 0, 0);

  string result;

  Settings::set("a::day::starthour", "6");
  Settings::set("a::day::endhour", "18");

  const WeatherPeriod period(time1, time2);
  WindStory story(time1, sources, area, period, "a");

  Settings::set("a::fake::speed::mean", "1,0");
  Settings::set("a::fake::speed::minimum", "0,0");
  Settings::set("a::fake::speed::maximum", "2,0");

  Settings::set("a::fake::direction::mean", "0,0");
  REQUIRE(story, "fi", fun, "Pohjoistuulta 0-2 m/s.");
  REQUIRE(story, "sv", fun, "Nordlig vind 0-2 m/s.");
  REQUIRE(story, "en", fun, "Northerly wind 0-2 m/s.");

  Settings::set("a::fake::direction::mean", "0,30");
  REQUIRE(story, "fi", fun, "Pohjoisenpuoleista tuulta 0-2 m/s.");
  REQUIRE(story, "sv", fun, "Vind omkring nord 0-2 m/s.");
  REQUIRE(story, "en", fun, "Mainly northerly wind 0-2 m/s.");

  Settings::set("a::fake::direction::mean", "0,50");
  REQUIRE(story, "fi", fun, "Suunnaltaan vaihtelevaa tuulta 0-2 m/s.");
  REQUIRE(story, "sv", fun, "Varierande vind 0-2 m/s.");
  REQUIRE(story, "en", fun, "Variable wind 0-2 m/s.");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test WindStory::simple_overview
 */
// ----------------------------------------------------------------------

void wind_simple_overview()
{
  TEST_NOT_IMPLEMENTED();
}
// ----------------------------------------------------------------------
/*!
 * \brief Test WindStory::overview
 */
// ----------------------------------------------------------------------

void wind_overview()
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
    TEST(wind_daily_ranges);
    TEST(wind_anomaly_named_day);
    TEST(wind_daily_ranges_mean);
    TEST(wind_anomaly_windchill);
    TEST(wind_anomaly_windchill_coast);
    TEST(wind_anomaly_afternoon);
    TEST(wind_simple_overview);
    TEST(wind_overview);
    TEST(wind_range);
  }

};  // class tests

}  // namespace WindStoryTest

int main(void)
{
  boost::locale::generator generator;
  std::locale::global(generator(""));

  NFmiSettings::Init();
  NFmiSettings::Set("textgen::database", "textgen2");
  Settings::set(NFmiSettings::ToString());

  using namespace WindStoryTest;

  cout << endl << "WindStory tests" << endl << "===============" << endl;

  dict.reset(TextGen::DictionaryFactory::create("po"));

  Settings::set("textgen::podictionaries", "../po");
  dict->init("fi");
  dict->init("sv");
  dict->init("en");

  tests t;
  return t.run();
}
