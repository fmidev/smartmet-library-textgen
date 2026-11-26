// ======================================================================
/*!
 * \file
 * \brief Implementation of class TextGen::RealRange
 */
// ======================================================================
/*!
 * \class TextGen::RealRange
 * \brief Representation of a generic RealRange
 */
// ======================================================================

#include "RealRange.h"
#include "TextFormatter.h"
#include <macgyver/Exception.h>
#include <iomanip>
#include <memory>
#include <sstream>
#include <utility>

using namespace std;

namespace TextGen
{
// ----------------------------------------------------------------------
/*!
 * \brief Destructor
 */
// ----------------------------------------------------------------------

RealRange::~RealRange() = default;
// ----------------------------------------------------------------------
/*!
 * \brief Constructor
 */
// ----------------------------------------------------------------------

RealRange::RealRange(float theStartValue,
                     float theEndValue,
                     std::string theSeparator,
                     int thePrecision)
    : itsRangeSeparator(std::move(theSeparator)),
      itsStartValue(theStartValue),
      itsEndValue(theEndValue),
      itsPrecision(thePrecision)
{
}

// ----------------------------------------------------------------------
/*!
 * \brief Return a clone
 */
// ----------------------------------------------------------------------

std::shared_ptr<Glyph> RealRange::clone() const
{
  try
  {
    std::shared_ptr<Glyph> ret(new RealRange(*this));
    return ret;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Return the text for the range
 *
 * \param theDictionary The dictionary to be used
 * \return The text
 */
// ----------------------------------------------------------------------

std::string RealRange::realize(const Dictionary& /*theDictionary*/) const
{
  try
  {
    std::ostringstream os;
    std::ostringstream start;
    std::ostringstream end;
    start << fixed << setprecision(itsPrecision) << itsStartValue;
    end << fixed << setprecision(itsPrecision) << itsEndValue;
    // Values which are equal at the output precision are not printed as a range
    if (start.str() == end.str())
      os << start.str();
    else
    {
      if (itsStartValue < 0 && itsEndValue > 0)
        os << fixed << setprecision(itsPrecision) << itsStartValue << itsRangeSeparator << "+"
           << itsEndValue;
      else if (itsStartValue > 0 && itsEndValue < 0)
        os << fixed << setprecision(itsPrecision) << "+" << itsStartValue << itsRangeSeparator
           << itsEndValue;
      else
        os << fixed << setprecision(itsPrecision) << itsStartValue << itsRangeSeparator
           << itsEndValue;
    }

    return os.str();
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Return the text for the number
 *
 * \param theFormatter The formatter
 * \return The text
 */
// ----------------------------------------------------------------------

std::string RealRange::realize(const TextFormatter& theFormatter) const
{
  try
  {
    return theFormatter.visit(*this);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Returns false since RealRange is not a separator
 */
// ----------------------------------------------------------------------

bool RealRange::isDelimiter() const
{
  return false;
}
// ----------------------------------------------------------------------
/*!
 * \brief Return the range separator string
 *
 * \return The range separator string
 */
// ----------------------------------------------------------------------

const std::string& RealRange::rangeSeparator() const
{
  return itsRangeSeparator;
}
// ----------------------------------------------------------------------
/*!
 * \brief Return the start value of the range
 *
 * \return The start value
 */
// ----------------------------------------------------------------------

float RealRange::startValue() const
{
  return itsStartValue;
}
// ----------------------------------------------------------------------
/*!
 * \brief Return the end value of the range
 *
 * \return The end value
 */
// ----------------------------------------------------------------------

float RealRange::endValue() const
{
  return itsEndValue;
}
// ----------------------------------------------------------------------
/*!
 * \brief Return the precision of the range
 *
 * \return The precision
 */
// ----------------------------------------------------------------------

int RealRange::precision() const
{
  return itsPrecision;
}
}  // namespace TextGen

// ======================================================================
