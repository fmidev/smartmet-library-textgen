// ======================================================================
/*!
 * \file
 * \brief Implementation of class TextGen::CssTextFormatter
 */
// ======================================================================
/*!
 * \class TextGen::CssTextFormatter
 *
 * \brief Glyph visitor generating HTML output
 */
// ======================================================================

#include "CssTextFormatter.h"
#include "Document.h"
#include "Glyph.h"
#include "Header.h"
#include "Integer.h"
#include "IntegerRange.h"
#include "Paragraph.h"
#include "PositiveRange.h"
#include "Real.h"
#include "SectionTag.h"
#include "Sentence.h"
#include "StoryTag.h"
#include "TextFormatterTools.h"
#include "TimePeriod.h"
#include "TimePhrase.h"
#include "WeatherTime.h"
#include <boost/algorithm/string/replace.hpp>
#include <calculator/Settings.h>
#include <calculator/TextGenPosixTime.h>
#include <macgyver/Exception.h>
#include <list>
#include <sstream>

using namespace std;

namespace TextGen
{

// ----------------------------------------------------------------------
/*!
 * \brief Set the dictionary to be used while formatting
 *
 * \param theDict The dictionary (shared)
 */
// ----------------------------------------------------------------------

void CssTextFormatter::dictionary(const std::shared_ptr<Dictionary>& theDict)
{
  itsDictionary = theDict;
}

// ----------------------------------------------------------------------
/*!
 * \brief Format a glyph
 *
 * \param theGlyph The glyph
 */
// ----------------------------------------------------------------------

string CssTextFormatter::format(const Glyph& theGlyph) const
{
  try
  {
    return theGlyph.realize(*this);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}
// ----------------------------------------------------------------------
/*!
 * \brief Visit a glyph
 *
 * \param theGlyph The glyph
 */
// ----------------------------------------------------------------------

string CssTextFormatter::visit(const Glyph& theGlyph) const
{
  try
  {
    return theGlyph.realize(*itsDictionary);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Visit an integer number
 */
// ----------------------------------------------------------------------

string CssTextFormatter::visit(const Integer& theInteger) const
{
  try
  {
    return theInteger.realize(*itsDictionary);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Visit a real
 */
// ----------------------------------------------------------------------

string CssTextFormatter::visit(const Real& theReal) const
{
  try
  {
    return theReal.realize(*itsDictionary);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Visit an integer range
 */
// ----------------------------------------------------------------------

string CssTextFormatter::visit(const IntegerRange& theRange) const
{
  try
  {
    return theRange.realize(*itsDictionary);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Visit a positive integer range
 */
// ----------------------------------------------------------------------

string CssTextFormatter::visit(const PositiveRange& theRange) const
{
  try
  {
    return theRange.realize(*itsDictionary);
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Visit a time phrase
 */
// ----------------------------------------------------------------------

string CssTextFormatter::visit(const TimePhrase& theTime) const
{
  try
  {
    const string css_timeclass =
        Settings::optional_string(itsSectionVar + "::header::css::time::class", "");
    const bool css_timefloor =
        Settings::optional_bool(itsSectionVar + "::header::css::time::floor", true);

    const string sep = TextFormatterTools::wordSeparator(itsDictionary.get());
    string txt = TextFormatterTools::realize(theTime.begin(), theTime.end(), *this, sep, "");

    // Round local time down to even hour
    auto ftime = theTime.getForecastTime();
    if (css_timefloor)
    {
      ftime.SetMin(0);
      ftime.SetSec(0);
    }

    ostringstream out;
    out << "<time";
    if (!css_timeclass.empty())
      out << " class=\"" << css_timeclass << "\"";
    out << " datetime=\"" << ftime.ToIsoExtendedStr() << "\">" << txt << "</time>";
    return out.str();
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Visit a sentence
 */
// ----------------------------------------------------------------------

string CssTextFormatter::visit(const Sentence& theSentence) const
{
  try
  {
    const string sep = TextFormatterTools::wordSeparator(itsDictionary.get());
    string ret =
        TextFormatterTools::realize(theSentence.begin(), theSentence.end(), *this, sep, "");
    ret = TextFormatterTools::capitalize(ret);
    // A sentence ending in a colon introduces the next one and gets no sentence end
    if (!ret.empty() && ret.back() != ':')
      ret += TextFormatterTools::sentenceEnd(itsDictionary.get());

    return ret;
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Visit a paragraph
 */
// ----------------------------------------------------------------------

string CssTextFormatter::visit(const Paragraph& theParagraph) const
{
  try
  {
    const string content = Settings::optional_string(itsSectionVar + "::content", "");

    if (content == "none")
      return "";

    string text =
        TextFormatterTools::realize(theParagraph.begin(), theParagraph.end(), *this, "", "\n");

    ostringstream out;
    if (!text.empty())
    {
      const string css_tag =
          Settings::optional_string(itsSectionVar + "::content::css::tag", "div");
      const string css_class =
          Settings::optional_string(itsSectionVar + "::content::css::class", "");

      // add tag if class is not empty and starting-tag for the class has not been already defined
      bool addCssTag =
          !css_class.empty() && !(itsUsedCssClasses.find(css_class) != itsUsedCssClasses.end());

      if (addCssTag)
      {
        out << '<' << css_tag << (" class=\"" + css_class + "\"") << ">\n";

        itsUsedCssClasses.insert(css_class);
      }

      out << text;

      if (addCssTag)
      {
        out << "</" << css_tag << ">\n";

        itsUsedCssClasses.erase(css_class);
      }
    }

    return out.str();
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Visit a header
 */
// ----------------------------------------------------------------------

string CssTextFormatter::visit(const Header& theHeader) const
{
  try
  {
    bool colon = Settings::optional_bool(itsSectionVar + "::header::colon", false);
    colon = Settings::optional_bool(itsSectionVar + "::header::css::colon", colon);

    const string sep = TextFormatterTools::wordSeparator(itsDictionary.get());
    string text = TextFormatterTools::realize(theHeader.begin(), theHeader.end(), *this, sep, "");
    text = TextFormatterTools::capitalize(text);

    if (text.empty())
      return "";

    ostringstream out;
    const string css_tag = Settings::optional_string(itsSectionVar + "::header::css::tag", "div");
    const string css_class = Settings::optional_string(itsSectionVar + "::header::css::class", "");

    if (!css_tag.empty())
    {
      out << "<" << css_tag;
      if (!css_class.empty())
        out << " class=\"" << css_class << "\"";
      out << '>';
      out << text << (colon ? ":" : "");
      out << "</" << css_tag << ">\n";
    }

    return out.str();
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Visit a document
 */
// ----------------------------------------------------------------------

string CssTextFormatter::visit(const Document& theDocument) const
{
  try
  {
    ostringstream out;

    const string css_class = Settings::optional_string("textgen::css::class", "forecast");
    const string css_tag = Settings::optional_string("textgen::css::tag", "div");
    string css_id = Settings::optional_string("textgen::css::id", "${AREA}");

    if (!css_id.empty())
      boost::algorithm::replace_all(css_id, "${AREA}", itsArea);

    out << "<" << css_tag;
    if (!css_id.empty())
      out << " id=\"" << css_id << "\"";
    if (!css_class.empty())
      out << " class=\"" << css_class << "\"";
    out << ">\n";

    out << TextFormatterTools::realize(theDocument.begin(), theDocument.end(), *this, "\n", "");
    out << "\n</" << css_tag << ">";

    return out.str();
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Visit a section tag
 */
// ----------------------------------------------------------------------

string CssTextFormatter::visit(const SectionTag& theSection) const
{
  try
  {
    itsSectionVar = theSection.realize(*itsDictionary);

    //	const string content = Settings::optional_string(itsSectionVar+"::content","");
    const string css_class = Settings::optional_string(itsSectionVar + "::css::class", "");

    // if class name not defined or starting-tag for the class already defined but not terminated
    if (css_class.empty() ||
        (itsUsedCssClasses.find(css_class) != itsUsedCssClasses.end() && theSection.isPrefixTag()))
      return "";

    ostringstream out;
    const string css_tag = Settings::optional_string(itsSectionVar + "::css::tag", "div");

    if (theSection.isPrefixTag())
    {
      out << "<" << css_tag;
      out << " class=\"" << css_class << "\"";
      out << ">\n";

      itsUsedCssClasses.insert(css_class);
    }
    else
    {
      out << "</" << css_tag << ">\n";

      itsUsedCssClasses.erase(css_class);
    }

    return out.str();
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Visit a story tag
 */
// ----------------------------------------------------------------------

string CssTextFormatter::visit(const StoryTag& theStory) const
{
  try
  {
    itsStoryVar = theStory.realize(*itsDictionary);

    ostringstream out;
    const string css_tag = Settings::optional_string(itsStoryVar + "::css::tag", "span");
    const string css_class = Settings::optional_string(itsStoryVar + "::css::class", "");

    if (!css_tag.empty())
    {
      if (theStory.isPrefixTag())
      {
        auto txt = TextFormatterTools::get_story_value_param(itsStoryVar, itsProductName);

        out << '<' << css_tag;
        if (!css_class.empty())
          out << " class=\"" << css_class << "\"";
        out << ">";
        out << txt;
      }
      else
      {
        out << "</" << css_tag << ">";
      }
    }

    return out.str();
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Visit Time
 */
// ----------------------------------------------------------------------

string CssTextFormatter::visit(const WeatherTime& theTime) const
{
  try
  {
    return TextFormatterTools::format_time(theTime.time(), itsStoryVar, "css");
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

// ----------------------------------------------------------------------
/*!
 * \brief Visit TimePeriod
 */
// ----------------------------------------------------------------------

string CssTextFormatter::visit(const TimePeriod& thePeriod) const
{
  try
  {
    return TextFormatterTools::format_time(thePeriod.weatherPeriod(), itsStoryVar, "css");
  }
  catch (...)
  {
    throw Fmi::Exception::Trace(BCP, "Operation failed");
  }
}

}  // namespace TextGen

// ======================================================================
