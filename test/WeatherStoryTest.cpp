#include "CoastMaskSource.h"
#include "Dictionary.h"
#include "DictionaryFactory.h"
#include "EasternMaskSource.h"
#include "InlandMaskSource.h"
#include "LandMaskSource.h"
#include "NorthernMaskSource.h"
#include "Paragraph.h"
#include "PlainTextFormatter.h"
#include "SouthernMaskSource.h"
#include "Story.h"
#include "WeatherForecastStory.h"
#include "WeatherStory.h"
#include "WesternMaskSource.h"
#include <boost/locale.hpp>
#include <calculator/AnalysisSources.h>
#include <calculator/RegularMaskSource.h>
#include <calculator/Settings.h>
#include <calculator/TextGenPosixTime.h>
#include <calculator/UserWeatherSource.h>
#include <calculator/WeatherArea.h>
#include <calculator/WeatherPeriod.h>
#include <newbase/NFmiFastQueryInfo.h>
#include <newbase/NFmiQueryData.h>
#include <newbase/NFmiSettings.h>
#include <regression/tframe.h>
#include <iostream>
#include <locale>
#include <memory>
#include <string>

using namespace std;
using namespace boost;

namespace WeatherStoryTest
{
std::shared_ptr<TextGen::Dictionary> dict;
TextGen::PlainTextFormatter formatter;

void require(const TextGen::Story& theStory,
             const string& theLanguage,
             const string& theName,
             const string& theExpected)
{
  Settings::set("textgen::podictionaries", "../po");
  dict->init(theLanguage);
  formatter.dictionary(dict);

  TextGen::Paragraph para = theStory.makeStory(theName);
  const string value = para.realize(formatter);

  if (value != theExpected)
  {
    const string msg = value + " <> " + theExpected;
    TEST_FAILED(msg.c_str());
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Test WeatherStory::short_overview()
 */
// ----------------------------------------------------------------------

void short_overview()
{
  using namespace std;
  using namespace TextGen;
  using namespace TextGen;

  AnalysisSources sources;
  WeatherArea area("25,60");

  const string fun = "weather_shortoverview";

  TextGenPosixTime time1(2003, 6, 1);
  TextGenPosixTime time2(2003, 6, 4);
  WeatherPeriod period(time1, time2);
  WeatherStory story(time1, sources, area, period, "a");

  Settings::set("a::cloudiness::clear", "40");
  Settings::set("a::cloudiness::cloudy", "70");
  Settings::set("a::cloudiness::single_limit", "60");
  Settings::set("a::cloudiness::double_limit", "20");
  Settings::set("a::precipitation::rainy", "1");
  Settings::set("a::precipitation::partly_rainy", "0.1");
  Settings::set("a::precipitation::unstable", "50");

  // Test cloudiness phrases
  {
    Settings::set("a::fake::day1::precipitation", "0,0");
    Settings::set("a::fake::day2::precipitation", "0,0");
    Settings::set("a::fake::day3::precipitation", "0,0");

    Settings::set("a::fake::clear_percentage", "70,0");
    Settings::set("a::fake::cloudy_percentage", "20,0");
    require(story, "fi", fun, "Enimmäkseen selkeää, poutaa.");
    require(story, "sv", fun, "Mestadels klart, uppehåll.");
    require(story, "en", fun, "Mostly sunny, fair weather.");

    Settings::set("a::fake::clear_percentage", "20,0");
    Settings::set("a::fake::cloudy_percentage", "70,0");
    require(story, "fi", fun, "Enimmäkseen pilvistä, poutaa.");
    require(story, "sv", fun, "Mestadels mulet, uppehåll.");
    require(story, "en", fun, "Mostly cloudy, fair weather.");

    Settings::set("a::fake::clear_percentage", "20,0");
    Settings::set("a::fake::cloudy_percentage", "20,0");
    require(story, "fi", fun, "Enimmäkseen puolipilvistä, poutaa.");
    require(story, "sv", fun, "Mestadels halvmulet, uppehåll.");
    require(story, "en", fun, "Mostly partly cloudy, fair weather.");

    Settings::set("a::fake::clear_percentage", "10,0");
    Settings::set("a::fake::cloudy_percentage", "40,0");
    require(story, "fi", fun, "Enimmäkseen pilvistä tai puolipilvistä, poutaa.");
    require(story, "sv", fun, "Mestadels mulet eller halvmulet, uppehåll.");
    require(story, "en", fun, "Mostly cloudy or partly cloudy, fair weather.");

    Settings::set("a::fake::clear_percentage", "40,0");
    Settings::set("a::fake::cloudy_percentage", "10,0");
    require(story, "fi", fun, "Enimmäkseen selkeää tai puolipilvistä, poutaa.");
    require(story, "sv", fun, "Mestadels klart eller halvmulet, uppehåll.");
    require(story, "en", fun, "Mostly sunny or partly cloudy, fair weather.");

    Settings::set("a::fake::clear_percentage", "30,0");
    Settings::set("a::fake::cloudy_percentage", "30,0");
    require(story, "fi", fun, "Vaihtelevaa pilvisyyttä, poutaa.");
    require(story, "sv", fun, "Växlande molnighet, uppehåll.");
    require(story, "en", fun, "Variable cloudiness, fair weather.");
  }

  // Test rain phrases
  {
    Settings::set("a::fake::clear_percentage", "30,0");
    Settings::set("a::fake::cloudy_percentage", "30,0");

    Settings::set("a::fake::day1::precipitation", "0,0");
    Settings::set("a::fake::day2::precipitation", "0,0");
    Settings::set("a::fake::day3::precipitation", "0,0");
    require(story, "fi", fun, "Vaihtelevaa pilvisyyttä, poutaa.");
    require(story, "sv", fun, "Växlande molnighet, uppehåll.");
    require(story, "en", fun, "Variable cloudiness, fair weather.");

    Settings::set("a::fake::day1::precipitation", "0.2,0");
    Settings::set("a::fake::day2::precipitation", "0,0");
    Settings::set("a::fake::day3::precipitation", "0,0");
    require(story, "fi", fun, "Vaihtelevaa pilvisyyttä, sunnuntaina paikoin sadetta.");
    require(story, "sv", fun, "Växlande molnighet, på söndag lokalt regn.");
    require(story, "en", fun, "Variable cloudiness, on Sunday in some places rain.");

    Settings::set("a::fake::day1::precipitation", "2,0");
    Settings::set("a::fake::day2::precipitation", "0,0");
    Settings::set("a::fake::day3::precipitation", "0,0");
    require(story, "fi", fun, "Vaihtelevaa pilvisyyttä, sunnuntaina sadetta.");
    require(story, "sv", fun, "Växlande molnighet, på söndag regn.");
    require(story, "en", fun, "Variable cloudiness, on Sunday rain.");

    Settings::set("a::fake::day1::precipitation", "0,0");
    Settings::set("a::fake::day2::precipitation", "2,0");
    Settings::set("a::fake::day3::precipitation", "0,0");
    require(story, "fi", fun, "Vaihtelevaa pilvisyyttä, maanantaina sadetta.");
    require(story, "sv", fun, "Växlande molnighet, på måndag regn.");
    require(story, "en", fun, "Variable cloudiness, on Monday rain.");

    Settings::set("a::fake::day1::precipitation", "0.1,0");
    Settings::set("a::fake::day2::precipitation", "2,0");
    Settings::set("a::fake::day3::precipitation", "0,0");
    require(story, "fi", fun, "Vaihtelevaa pilvisyyttä, ajoittain sateista.");
    require(story, "sv", fun, "Växlande molnighet, tidvis regnigt.");
    require(story, "en", fun, "Variable cloudiness, intermittent rain.");

    Settings::set("a::fake::day1::precipitation", "2,0");
    Settings::set("a::fake::day2::precipitation", "2,0");
    Settings::set("a::fake::day3::precipitation", "0,0");
    require(story, "fi", fun, "Sää on epävakaista.");
    require(story, "sv", fun, "Ostadigt väder.");
    require(story, "en", fun, "The weather is unstable.");

    Settings::set("a::fake::day1::precipitation", "2,0");
    Settings::set("a::fake::day2::precipitation", "2,0");
    Settings::set("a::fake::day3::precipitation", "2,0");
    require(story, "fi", fun, "Sää on epävakaista.");
    require(story, "sv", fun, "Ostadigt väder.");
    require(story, "en", fun, "The weather is unstable.");
  }

  // A period without a full day gives an empty story
  {
    WeatherPeriod shortperiod(TextGenPosixTime(2003, 6, 1, 6, 0),
                              TextGenPosixTime(2003, 6, 1, 18, 0));
    WeatherStory shortstory(time1, sources, area, shortperiod, "a");
    try
    {
      require(shortstory, "fi", fun, "");
    }
    catch (...)
    {
      TEST_FAILED("A period without a full day should give an empty story, not an exception");
    }
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test WeatherStory::thunderprobability()
 */
// ----------------------------------------------------------------------

void thunderprobability()
{
  using namespace std;
  using namespace TextGen;
  using namespace TextGen;

  AnalysisSources sources;
  WeatherArea area("25,60");

  const string fun = "weather_thunderprobability";

  TextGenPosixTime time1(2003, 6, 1);
  TextGenPosixTime time2(2003, 6, 4);
  WeatherPeriod period(time1, time2);
  WeatherStory story(time1, sources, area, period, "b");

  Settings::set("b::precision", "10");
  Settings::set("b::limit", "10");

  Settings::set("b::fake::probability", "0,0");
  require(story, "fi", fun, "");
  require(story, "sv", fun, "");
  require(story, "en", fun, "");

  Settings::set("b::fake::probability", "5,0");
  require(story, "fi", fun, "Ukkosen todennäköisyys on 10%.");
  require(story, "sv", fun, "Sannolikheten för åska är 10%.");
  require(story, "en", fun, "Probability of thunder is 10%.");

  Settings::set("b::fake::probability", "64,0");
  require(story, "fi", fun, "Ukkosen todennäköisyys on 60%.");
  require(story, "sv", fun, "Sannolikheten för åska är 60%.");
  require(story, "en", fun, "Probability of thunder is 60%.");

  Settings::set("b::fake::probability", "99,0");
  require(story, "fi", fun, "Ukkosen todennäköisyys on 100%.");
  require(story, "sv", fun, "Sannolikheten för åska är 100%.");
  require(story, "en", fun, "Probability of thunder is 100%.");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test WeatherStory::thunderprobability_simplified()
 */
// ----------------------------------------------------------------------

void thunderprobability_simplified()
{
  using namespace std;
  using namespace TextGen;
  using namespace TextGen;

  AnalysisSources sources;
  WeatherArea area("25,60");

  const string fun = "weather_thunderprobability_simplified";

  TextGenPosixTime time1(2003, 6, 1);
  TextGenPosixTime time2(2003, 6, 4);
  WeatherPeriod period(time1, time2);
  WeatherStory story(time1, sources, area, period, "b");

  Settings::set("b::precision", "10");
  Settings::set("b::limit", "30");

  Settings::set("b::fake::probability", "15,0");
  require(story, "fi", fun, "");
  require(story, "sv", fun, "");
  require(story, "en", fun, "");

  Settings::set("b::fake::probability", "50,0");
  require(story, "fi", fun, "Ukkoskuurot paikoin mahdollisia.");
  require(story, "sv", fun, "Lokala åskskurar möjliga.");
  require(story, "en", fun, "Possible local thunder showers.");

  Settings::set("b::fake::probability", "90,0");
  require(story, "fi", fun, "Ukkoskuurot todennäköisiä.");
  require(story, "sv", fun, "Åskskurar sannolika.");
  require(story, "en", fun, "Probable thunder showers.");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test the titles of WeatherStory::forecast() for an area split in two
 */
// ----------------------------------------------------------------------

void weather_forecast_split()
{
  using namespace std;
  using namespace TextGen;

  AnalysisSources sources;
  std::shared_ptr<UserWeatherSource> weathersource(new UserWeatherSource());
  weathersource->insert("data", std::make_shared<NFmiQueryData>("data/skandinavia_pinta.sqd"));
  sources.setWeatherSource(weathersource);
  sources.setMaskSource(std::make_shared<RegularMaskSource>());

  const WeatherArea coast("data/rannikko.svg:10", "coast");
  const WeatherArea uusimaa("data/uusimaa.svg:10", "uusimaa");

  sources.setLandMaskSource(std::make_shared<LandMaskSource>(uusimaa));
  sources.setCoastMaskSource(std::make_shared<CoastMaskSource>(coast));
  sources.setInlandMaskSource(std::make_shared<InlandMaskSource>(coast));
  sources.setWesternMaskSource(std::make_shared<WesternMaskSource>(uusimaa));
  sources.setEasternMaskSource(std::make_shared<EasternMaskSource>(uusimaa));
  sources.setSouthernMaskSource(std::make_shared<SouthernMaskSource>(uusimaa));
  sources.setNorthernMaskSource(std::make_shared<NorthernMaskSource>(uusimaa));

  Settings::set("textgen::default_forecast", "data");

  Settings::set("split::day::starthour", "6");
  Settings::set("split::day::endhour", "18");
  Settings::set("split::night::starthour", "18");
  Settings::set("split::night::endhour", "6");

  const TextGenPosixTime time1(2003, 8, 15, 6, 0);
  const TextGenPosixTime time2(2003, 8, 16, 6, 0);
  const WeatherPeriod period(time1, time2);

  const string fun = "weather_forecast";

  // No splitting
  {
    const WeatherArea area("data/uusimaa.svg:10", "uusimaa");
    WeatherStory story(time1, sources, area, period, "split");
    require(story, "fi", fun, "Sadekuuroja, ukkosta.");
  }

  // Any temperature difference splits the area

  Settings::set("split::areas_to_split", "uusimaa");
  Settings::set("textgen::split_the_area::uusimaa::criterion", "temperature_difference:0");

  // Western and eastern parts
  {
    Settings::set("textgen::split_the_area::uusimaa::method", "vertical");
    const WeatherArea area("data/uusimaa.svg:10", "uusimaa");
    WeatherStory story(time1, sources, area, period, "split");
    require(story,
            "fi",
            fun,
            "Alueen länsiosassa: Sadekuuroja, ukkosta. Alueen itäosassa: Sadekuuroja, ukkosta.");
  }

  // Southern and northern parts
  {
    Settings::set("textgen::split_the_area::uusimaa::method", "horizontal");
    const WeatherArea area("data/uusimaa.svg:10", "uusimaa");
    WeatherStory story(time1, sources, area, period, "split");
    require(
        story,
        "fi",
        fun,
        "Alueen eteläosassa: Sadekuuroja, ukkosta. Alueen pohjoisosassa: Sadekuuroja, ukkosta.");
  }

  TEST_PASSED();
}


// ----------------------------------------------------------------------
/*!
 * \brief Test the precipitation of WeatherStory::forecast() for a point
 *
 * The extent of the precipitation at a point is all or nothing. The hourly
 * amount in millimetres used to be taken as the percentage of the area.
 */
// ----------------------------------------------------------------------

void weather_forecast_point()
{
  using namespace std;
  using namespace TextGen;

  AnalysisSources sources;
  std::shared_ptr<UserWeatherSource> weathersource(new UserWeatherSource());
  weathersource->insert("data", std::make_shared<NFmiQueryData>("data/skandinavia_pinta.sqd"));
  sources.setWeatherSource(weathersource);
  sources.setMaskSource(std::make_shared<RegularMaskSource>());

  Settings::set("textgen::default_forecast", "data");

  Settings::set("point::day::starthour", "6");
  Settings::set("point::day::endhour", "18");
  Settings::set("point::night::starthour", "18");
  Settings::set("point::night::endhour", "6");

  const TextGenPosixTime time1(2003, 8, 15, 6, 0);
  const TextGenPosixTime time2(2003, 8, 16, 6, 0);
  const WeatherPeriod period(time1, time2);

  // 0.1 - 0.5 mm/h for the whole period: not mostly dry weather
  {
    const WeatherArea area("25,60.3");
    WeatherStory story(time1, sources, area, period, "point");
    require(story, "fi", "weather_forecast", "Sadekuuroja, ukkosta.");
  }

  // 0.3 - 1.6 mm/h for the whole period: reported at sea too
  {
    const WeatherArea area("20,59");
    WeatherStory story(time1, sources, area, period, "point");
    require(story, "fi", "weather_forecast", "Sadetta, ukkosta.");
    require(story, "fi", "weather_forecast_at_sea", "Sadetta, ukkosta.");
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test merging two snow showers of the same day in WeatherStory::forecast_at_sea()
 *
 * The data has snow showers of 3 mm/h at 08-11 and 19-23 on 15.8.2003 and is dry
 * otherwise. The merged item tells both, with the statistics of the showers only.
 */
// ----------------------------------------------------------------------

void weather_forecast_at_sea_merge()
{
  using namespace std;
  using namespace TextGen;

  auto showerdata = std::make_shared<NFmiQueryData>("data/skandinavia_pinta.sqd", false);
  {
    NFmiFastQueryInfo q(showerdata.get());
    for (q.ResetLocation(); q.NextLocation();)
      for (q.ResetTime(); q.NextTime();)
      {
        const NFmiMetTime& t = q.ValidTime();
        const int h = t.GetHour();
        const bool shower = (t.GetDay() == 15 && ((h >= 8 && h < 11) || (h >= 19 && h < 23)));
        q.Param(kFmiPrecipitation1h);
        q.FloatValue(shower ? 3 : 0);
        q.Param(kFmiPrecipitationForm);
        q.FloatValue(shower ? 3 : kFloatMissing);  // snow
        q.Param(kFmiPrecipitationType);
        q.FloatValue(shower ? 2 : kFloatMissing);  // showers
      }
  }

  AnalysisSources sources;
  std::shared_ptr<UserWeatherSource> weathersource(new UserWeatherSource());
  weathersource->insert("data", showerdata);
  sources.setWeatherSource(weathersource);
  sources.setMaskSource(std::make_shared<RegularMaskSource>());

  const WeatherArea coast("data/rannikko.svg:10", "coast");
  const WeatherArea area("maps/uusimaa.svg:10", "uusimaa");
  sources.setLandMaskSource(std::make_shared<LandMaskSource>(area));
  sources.setCoastMaskSource(std::make_shared<CoastMaskSource>(coast));
  sources.setInlandMaskSource(std::make_shared<InlandMaskSource>(coast));

  Settings::set("textgen::default_forecast", "data");
  Settings::set("sea::day::starthour", "6");
  Settings::set("sea::day::endhour", "18");
  Settings::set("sea::night::starthour", "18");
  Settings::set("sea::night::endhour", "6");

  const TextGenPosixTime time1(2003, 8, 15, 6, 0);
  const TextGenPosixTime time2(2003, 8, 16, 6, 0);
  const WeatherPeriod period(time1, time2);

  WeatherStory story(time1, sources, area, period, "sea");
  require(story,
          "fi",
          "weather_forecast_at_sea",
          "Päivällä ja illalla sakeita lumikuuroja, ukkosta, enimmäkseen hyvä näkyvyys.");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test WeatherStory::overview() for a point
 *
 * It rains at a point or it does not: there is no rain "in some places". The share of
 * the area with rain used to be the rain amount in millimetres for a point.
 */
// ----------------------------------------------------------------------

void weather_overview_point()
{
  using namespace std;
  using namespace TextGen;

  AnalysisSources sources;
  std::shared_ptr<UserWeatherSource> weathersource(new UserWeatherSource());
  weathersource->insert("data", std::make_shared<NFmiQueryData>("data/skandinavia_pinta.sqd"));
  sources.setWeatherSource(weathersource);
  sources.setMaskSource(std::make_shared<RegularMaskSource>());

  Settings::set("textgen::default_forecast", "data");
  Settings::set("textgen::precipitation_forecast", "data");

  Settings::set("point_overview::day::starthour", "6");
  Settings::set("point_overview::day::endhour", "18");
  Settings::set("point_overview::night::starthour", "18");
  Settings::set("point_overview::night::endhour", "6");

  const TextGenPosixTime time1(2003, 8, 14, 6, 0);
  const TextGenPosixTime time2(2003, 8, 15, 6, 0);
  const WeatherPeriod period(time1, time2);

  const WeatherArea area("25,60.3");
  WeatherStory story(time1, sources, area, period, "point_overview");
  require(story, "fi", "weather_overview", "Pilvistä tai puolipilvistä, iltapäivällä sadetta.");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test the night phrases of PeriodPhraseGenerator for periods starting after midnight
 */
// ----------------------------------------------------------------------

void period_phrase_night()
{
  using namespace TextGen;

  Settings::set("textgen::podictionaries", "../po");
  dict->init("fi");
  formatter.dictionary(dict);

  const string var = "periodphrase";

  auto phrase = [&](int startday, int starthour, int endday, int endhour)
  {
    PeriodPhraseGenerator generator(var);
    const WeatherPeriod period(TextGenPosixTime(2003, 8, startday, starthour, 0),
                               TextGenPosixTime(2003, 8, endday, endhour, 0));
    return generator.getPeriodPhrase(period).realize(formatter);
  };

  string result = phrase(14, 23, 15, 7);
  if (result != "Yöllä ja aamulla.")
    TEST_FAILED("23-07 gave '" + result + "' instead of 'Yöllä ja aamulla.'");

  // The night started the previous evening
  result = phrase(15, 0, 15, 7);
  if (result != "Yöllä ja aamulla.")
    TEST_FAILED("00-07 gave '" + result + "' instead of 'Yöllä ja aamulla.'");

  result = phrase(15, 1, 15, 10);
  if (result != "Yöllä ja aamulla.")
    TEST_FAILED("01-10 gave '" + result + "' instead of 'Yöllä ja aamulla.'");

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
    TEST(short_overview);
    TEST(thunderprobability);
    TEST(thunderprobability_simplified);
    TEST(weather_forecast_split);
    TEST(weather_forecast_point);
    TEST(weather_forecast_at_sea_merge);
    TEST(weather_overview_point);
    TEST(period_phrase_night);
  }

};  // class tests

}  // namespace WeatherStoryTest

int main(void)
{
  boost::locale::generator generator;
  std::locale::global(generator(""));

  NFmiSettings::Init();
  NFmiSettings::Set("textgen::database", "textgen2");
  Settings::set(NFmiSettings::ToString());

  using namespace WeatherStoryTest;

  cout << endl << "WeatherStory tests" << endl << "==================" << endl;

  dict.reset(TextGen::DictionaryFactory::create("po"));

  Settings::set("textgen::podictionaries", "../po");
  dict->init("fi");
  dict->init("sv");
  dict->init("en");

  tests t;
  return t.run();
}
