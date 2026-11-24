// ======================================================================
/*!
 * \file
 * \brief Implementation of namespace ClimatologyTools
 */
// ======================================================================
/*!
 * \namespace TextGen::ClimatologyTools
 *
 * \brief Utilities to determine the season of the given date
 *
 *
 */
// ======================================================================

#include "ClimatologyTools.h"
#include <calculator/AnalysisSources.h>
#include <calculator/Settings.h>
#include <calculator/TextGenPosixTime.h>
#include <calculator/WeatherSource.h>
#include <macgyver/Exception.h>
#include <newbase/NFmiFastQueryInfo.h>
#include <newbase/NFmiMetTime.h>
#include <memory>

class NFmiQueryData;

namespace TextGen
{
namespace ClimatologyTools
{
namespace
{
// ----------------------------------------------------------------------
/*!
 * \brief Move the time to the given year, the leap day becomes February 28th if necessary
 */
// ----------------------------------------------------------------------

void set_climatology_year(TextGenPosixTime& theTime, int theYear)
{
  if (theTime.GetDay() > TextGenPosixTime::DaysInMonth(theTime.GetMonth(), theYear))
    theTime.SetDay(TextGenPosixTime::DaysInMonth(theTime.GetMonth(), theYear));
  theTime.SetYear(theYear);
}
}  // namespace

// ----------------------------------------------------------------------
/*!
 * \brief Returns a climatology period of the data
 *
 * \param thePeriod Analysis period
 * \param theDataName The name of the data file
 * \param theSources Analysis sources
 *
 * \return The climatology period
 */
// ----------------------------------------------------------------------

WeatherPeriod getClimatologyPeriod(const TextGen::WeatherPeriod& thePeriod,
                                   const std::string& theDataName,
                                   const TextGen::AnalysisSources& theSources)
{
  try
  {
    const std::string datavar = theDataName + "_climatology";
    const std::string dataname = Settings::require_string(datavar);
    std::shared_ptr<WeatherSource> wsource = theSources.getWeatherSource();
    std::shared_ptr<NFmiQueryData> qd = wsource->data(dataname);
    NFmiFastQueryInfo qi = NFmiFastQueryInfo(qd.get());
    qi.FirstTime();
    int year = qi.ValidTime().GetYear();
    TextGenPosixTime t1 = thePeriod.localStartTime();
    TextGenPosixTime t2 = thePeriod.localEndTime();
    // The end time may be in the next year
    const int endyear = year + (t2.GetYear() - t1.GetYear());
    set_climatology_year(t1, year);
    set_climatology_year(t2, endyear);
    // Moving the leap day may have moved the end time to or before the start time
    if (!t1.IsLessThan(t2))
    {
      t2 = t1;
      t2.ChangeByHours(thePeriod.localEndTime().DifferenceInHours(thePeriod.localStartTime()));
    }
    return {t1, t2};
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed").addParameter("theDataName", theDataName);
  }
}

}  // namespace ClimatologyTools
}  // namespace TextGen
// ======================================================================
