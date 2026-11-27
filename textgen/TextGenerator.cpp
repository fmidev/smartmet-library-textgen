// ======================================================================
/*!
 * \file
 * \brief Implementation of class TextGen::TextGenerator
 */
// ======================================================================
/*!
 * \class TextGen::TextGenerator
 *
 * \brief The main text generator driver
 *
 */
// ======================================================================

#include "TextGenerator.h"
#include "CoastMaskSource.h"
#include "Document.h"
#include "EasternMaskSource.h"
#include "Header.h"
#include "HeaderFactory.h"
#include "InlandMaskSource.h"
#include "LandMaskSource.h"
#include "MessageLogger.h"
#include "NorthernMaskSource.h"
#include "NullMaskSource.h"
#include "Paragraph.h"
#include "SectionTag.h"
#include "SouthernMaskSource.h"
#include "StoryFactory.h"
#include "StoryTag.h"
#include "WeatherPeriodFactory.h"
#include "WesternMaskSource.h"
#include <calculator/AnalysisSources.h>
#include <calculator/HourPeriodGenerator.h>
#include <calculator/LatestWeatherSource.h>
#include <calculator/MaskSource.h>
#include <calculator/RegularMaskSource.h>
#include <calculator/Settings.h>
#include <calculator/TextGenPosixTime.h>
#include <calculator/WeatherArea.h>
#include <calculator/WeatherPeriod.h>
#include <macgyver/Cancellation.h>
#include <macgyver/Exception.h>
#include <newbase/NFmiPoint.h>
#include <newbase/NFmiStringTools.h>
#include <newbase/NFmiSvgPath.h>
#include <ostream>
#include <vector>

namespace TextGen
{
class WeatherSource;
}  // namespace TextGen

constexpr const char* VERSION_STRING = "17.11.21-1";

using namespace TextGen;
using namespace std;

namespace TextGen
{
namespace
{
// ----------------------------------------------------------------------
/*!
 * \brief Generate contents from given contents list
 *
 * \param theContents The string with content variables
 * \param theVar The control variable prefix
 * \param theForecastTime The forecast time
 * \param theSources The analysis sources
 * \param theArea The weather area
 * \param thePeriod The weather period
 * \return A paragraph
 */
// ----------------------------------------------------------------------

Paragraph make_contents(const string& theContents,
                        const string& theVar,
                        const TextGenPosixTime& theForecastTime,
                        const AnalysisSources& theSources,
                        const WeatherArea& theArea,
                        const WeatherPeriod& thePeriod)
{
  try
  {
    const vector<string> contents = NFmiStringTools::Split(theContents);

    Paragraph paragraph;

    for (const auto& content : contents)
    {
      // A story analyzes the data for its period, usually many times
      Fmi::check_cancelled();

      const string storyvar = theVar + "::story::" + content;

      paragraph << StoryTag(storyvar, true);
      Paragraph p =
          StoryFactory::create(theForecastTime, theSources, theArea, thePeriod, content, storyvar);
      paragraph << p;
      paragraph << StoryTag(storyvar, false);
    }

    return paragraph;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed").addParameter("contents", theContents);
  }
}

}  // namespace

// ----------------------------------------------------------------------
/*!
 * \brief Implementation hiding pimple
 */
// ----------------------------------------------------------------------

class TextGenerator::Pimple
{
 public:
  Pimple();
  Pimple(const WeatherArea& theLandMaskArea, const WeatherArea& theCoastMaskArea);

  AnalysisSources itsSources;
  TextGenPosixTime itsForecastTime;

};  // class Pimple

// ----------------------------------------------------------------------
/*!
 * \brief Constructor
 *
 * The constructor initializes reasonable defaults for all
 * the analysis sources components.
 */
// ----------------------------------------------------------------------

TextGenerator::Pimple::Pimple()
{
  try
  {
    std::shared_ptr<WeatherSource> weathersource(new LatestWeatherSource());
    itsSources.setWeatherSource(weathersource);

    using mask_source = std::shared_ptr<MaskSource>;

    mask_source masksource(new RegularMaskSource());
    itsSources.setMaskSource(masksource);

    // land mask is optional - by default the area is land so the source can be shared
    const string land_name = Settings::optional_string("textgen::mask::land", "");
    if (land_name.empty())
      itsSources.setLandMaskSource(masksource);
    else
      itsSources.setLandMaskSource(mask_source(new LandMaskSource(WeatherArea(land_name))));

    // coast mask is optional - by default there is no coast
    const string coast_name = Settings::optional_string("textgen::mask::coast", "");
    if (coast_name.empty())
    {
      mask_source nullsource(new NullMaskSource);
      itsSources.setCoastMaskSource(nullsource);
      itsSources.setInlandMaskSource(nullsource);
    }
    else
    {
      const WeatherArea coast(coast_name);
      itsSources.setCoastMaskSource(mask_source(new CoastMaskSource(coast)));
      itsSources.setInlandMaskSource(mask_source(new InlandMaskSource(coast)));
    }

    // mask sources for split areas
    NFmiPoint point(0.0, 0.0);
    WeatherArea theArea(point);

    itsSources.setNorthernMaskSource(std::shared_ptr<MaskSource>(new NorthernMaskSource(theArea)));
    itsSources.setSouthernMaskSource(std::shared_ptr<MaskSource>(new SouthernMaskSource(theArea)));
    itsSources.setEasternMaskSource(std::shared_ptr<MaskSource>(new EasternMaskSource(theArea)));
    itsSources.setWesternMaskSource(std::shared_ptr<MaskSource>(new WesternMaskSource(theArea)));
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Constructor
 *
 * The constructor initializes reasonable defaults for all
 * the analysis sources components. Inland and coastal masks are provided as parameter
 */
// ----------------------------------------------------------------------

TextGenerator::Pimple::Pimple(const WeatherArea& theLandMaskArea,
                              const WeatherArea& theCoastMaskArea)
{
  try
  {
    std::shared_ptr<WeatherSource> weathersource(new LatestWeatherSource());
    itsSources.setWeatherSource(weathersource);

    using mask_source = std::shared_ptr<MaskSource>;

    mask_source masksource(new RegularMaskSource());
    itsSources.setMaskSource(masksource);

    if (!theLandMaskArea.isPoint() && !theLandMaskArea.path().empty())
      itsSources.setLandMaskSource(mask_source(new LandMaskSource(theLandMaskArea)));
    else
      itsSources.setLandMaskSource(masksource);

    if (!theCoastMaskArea.isPoint() && !theCoastMaskArea.path().empty())
    {
      itsSources.setCoastMaskSource(mask_source(new CoastMaskSource(theCoastMaskArea)));
      itsSources.setInlandMaskSource(mask_source(new InlandMaskSource(theCoastMaskArea)));
    }
    else
    {
      mask_source nullsource(new NullMaskSource);
      itsSources.setCoastMaskSource(nullsource);
      itsSources.setInlandMaskSource(nullsource);
    }

    // mask sources for split areas
    NFmiPoint point(0.0, 0.0);
    WeatherArea theArea(point);

    itsSources.setNorthernMaskSource(std::shared_ptr<MaskSource>(new NorthernMaskSource(theArea)));
    itsSources.setSouthernMaskSource(std::shared_ptr<MaskSource>(new SouthernMaskSource(theArea)));
    itsSources.setEasternMaskSource(std::shared_ptr<MaskSource>(new EasternMaskSource(theArea)));
    itsSources.setWesternMaskSource(std::shared_ptr<MaskSource>(new WesternMaskSource(theArea)));
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Constructor
 */
TextGenerator::TextGenerator(const WeatherArea& theLandMaskArea,
                             const WeatherArea& theCoastMaskArea)
    : itsPimple(new Pimple(theLandMaskArea, theCoastMaskArea))
{
  try
  {
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Constructor
 */
// ----------------------------------------------------------------------

TextGenerator::TextGenerator() : itsPimple(new Pimple())
{
  try
  {
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}
// ----------------------------------------------------------------------
/*!
 * \brief Return the forecast time
 *
 * \return The forecast time
 */
// ----------------------------------------------------------------------

const TextGenPosixTime& TextGenerator::time() const
{
  try
  {
    return itsPimple->itsForecastTime;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}
// ----------------------------------------------------------------------
/*!
 * \brief Set a new forecast time
 *
 * This is mostly used to override the current time as taken from
 * the CPU clock. This is useful for both debugging and regression
 * testing.
 *
 * \param theForecastTime The time to use as the forecast time
 */
// ----------------------------------------------------------------------

void TextGenerator::time(const TextGenPosixTime& theForecastTime)
{
  try
  {
    itsPimple->itsForecastTime = theForecastTime;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Generate the text
 *
 * The algorithm consists of the following steps:
 *
 * -# Parse textgen::paragraphs for paragraph names
 * -# Initialize output document
 * -# For each paragraph name
 *    -# Generate period from textgen::name::period
 *    -# Generate header from textgen::name::header, if it exists
 *    -# Append the header to the document
 *    -# Initialize output paragraph
 *    -# If there are no subperiods
 *       -# For each story name in textgen::name::content
 *           -# Generate the story
 *           -# Append the story to the output paragraph
 *       -# Append the paragraph to the document
 *    -# Else for each subperiod
 *       -# For each story name in textgen::name::dayX::content
 *           -# Generate the story
 *           -# Append the story to the output paragraph
 * -# Return the document
 *
 * \param theArea The weather area
 *
 */
// ----------------------------------------------------------------------

Document TextGenerator::generate(const WeatherArea& theArea) const
{
  try
  {
    MessageLogger log("TextGenerator::generate");

    const vector<string> paragraphs =
        NFmiStringTools::Split(Settings::require_string("textgen::sections"));

    Document doc;
    for (const auto& paragraph : paragraphs)
    {
      Fmi::check_cancelled();

      doc << SectionTag("textgen::" + paragraph, true);

      const string periodvar = "textgen::" + paragraph + "::period";
      const WeatherPeriod period =
          WeatherPeriodFactory::create(itsPimple->itsForecastTime, periodvar);

      const string headervar = "textgen::" + paragraph + "::header";

      log << "TextGenerator::generate periodvar " << periodvar << '\n'
          << "TextGenerator::generate headervar " << headervar << '\n'
          << "TextGenerator::generate period : " << period.localStartTime() << '\n'
          << " -  " << period.localEndTime() << '\n';

      Header header = HeaderFactory::create(itsPimple->itsForecastTime, theArea, period, headervar);
      if (!header.empty())
        doc << header;

      const bool subs = Settings::optional_bool("textgen::" + paragraph + "::subperiods", false);

      if (!subs)
      {
        const string contents = Settings::require("textgen::" + paragraph + "::content");
        log << "TextGenerator::generate contents " << contents << '\n';
        doc << make_contents(contents,
                             "textgen::" + paragraph,
                             itsPimple->itsForecastTime,
                             itsPimple->itsSources,
                             theArea,
                             period);
      }
      else
      {
        // Generate subparagraphs for each day
        HourPeriodGenerator generator(period, "textgen::" + paragraph + "::subperiod::day");

        const string defaultvar = "textgen::" + paragraph;

        for (HourPeriodGenerator::size_type day = 1; day <= generator.size(); day++)
        {
          Fmi::check_cancelled();

          const WeatherPeriod subperiod = generator.period(day);

          log << "TextGenerator::generate subperiod: " << subperiod.localStartTime() << " - "
              << subperiod.localEndTime() << '\n';

          const string dayvar = defaultvar + "::day" + NFmiStringTools::Convert(day);

          const bool hasday = Settings::isset(dayvar + "::content");

          doc << make_contents(hasday ? Settings::require_string(dayvar + "::content")
                                      : Settings::require_string(defaultvar + "::content"),
                               hasday ? dayvar : defaultvar,
                               itsPimple->itsForecastTime,
                               itsPimple->itsSources,
                               theArea,
                               subperiod);
        }
      }
      doc << SectionTag("textgen::" + paragraph, false);
    }
    return doc;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Set a new forecast data
 *
 * \param theSources new data
 */
// ----------------------------------------------------------------------
void TextGenerator::sources(const AnalysisSources& theSources)
{
  try
  {
    itsPimple->itsSources = theSources;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

std::string TextGenerator::version()
{
  try
  {
    return VERSION_STRING;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

}  // namespace TextGen

// ======================================================================
