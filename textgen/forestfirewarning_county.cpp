// ======================================================================
/*!
 * \file
 * \brief Implementation of method TextGen::ForestStory::forestfirewarning_county
 */
// ======================================================================

#include "FireWarnings.h"
#include "ForestStory.h"
#include "MessageLogger.h"
#include "Paragraph.h"
#include "Sentence.h"
#include <calculator/Settings.h>
#include <calculator/WeatherArea.h>
#include <macgyver/Cancellation.h>
#include <macgyver/Exception.h>
#include <ostream>
#include <string>

using namespace TextGen;

using namespace std;

namespace TextGen
{
// ----------------------------------------------------------------------
/*!
 * \brief Generate story on forest fire warning
 *
 * \return The generated paragraph
 */
// ----------------------------------------------------------------------

Paragraph ForestStory::forestfirewarning_county() const
{
  try
  {
    MessageLogger log("ForestStory::forestfirewarning_county");

    Paragraph paragraph;

    // Establish area name and respective area code

    const string& areaname = itsArea.name();
    const int areacode = Settings::require_int("qdtext::forestfirewarning::areacodes::" + areaname);

    log << "Area code for " << areaname << ' ' << " is " << areacode << '\n';

    // Read the file containing the warnings

    const string datadir = Settings::require_string("qdtext::forestfirewarning::directory");

    try
    {
      FireWarnings warnings(datadir, itsForecastTime);

      Sentence sentence;
      switch (warnings.state(areacode))
      {
        case FireWarnings::Undefined:
          log << "Warning: warning state for given area is undefined!\n"
              << "Returning an empty story\n";
          break;
        case FireWarnings::None:
        case FireWarnings::GrassFireWarning:
          sentence << "metsapalovaroitus ei ole voimassa";
          paragraph << sentence;
          break;
        case FireWarnings::FireWarning:
          sentence << "metsapalovaroitus on voimassa";
          paragraph << sentence;
          break;
      }
    }
    catch (...)
    {
      Fmi::rethrow_if_cancelled();
      log << "Failed to read forest fire warning data from directory '" << datadir << "'\n"
          << "Returning an empty story\n";
    }

    log << paragraph;
    return paragraph;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

}  // namespace TextGen

// ======================================================================
