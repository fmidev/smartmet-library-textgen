#include "TextFormatterTools.h"
#include <boost/locale.hpp>
#include <calculator/TextGenPosixTime.h>
#include <regression/tframe.h>
#include <iostream>
#include <locale>
#include <string>

using namespace std;

namespace TextFormatterToolsTest
{
//! Test format_time with a format whose output is empty
void format_time_empty()
{
  using TextGen::TextFormatterTools::format_time;

  const TextGenPosixTime t(2003, 1, 15, 6);

  if (format_time(t, "%Y") != "2003")
    TEST_FAILED("format_time(%Y) failed: " + format_time(t, "%Y"));

  // boost::locale writes nothing for directives it does not support
  if (format_time(t, "%Y %k") != "2003 ")
    TEST_FAILED("format_time(%Y %k) failed: " + format_time(t, "%Y %k"));

  try
  {
    const std::string result = format_time(t, "%k");
    if (!result.empty())
      TEST_FAILED("format_time(%k) should be empty, got " + result);
  }
  catch (...)
  {
    TEST_FAILED("format_time(%k) should not throw");
  }

  TEST_PASSED();
}

//! The actual test driver
class tests : public tframe::tests
{
  //! Overridden message separator
  virtual const char* error_message_prefix() const { return "\n\t"; }
  //! Main test suite
  void test(void) { TEST(format_time_empty); }

};  // class tests

}  // namespace TextFormatterToolsTest

int main(void)
{
  boost::locale::generator generator;
  std::locale::global(generator("fi_FI.UTF-8"));

  cout << endl << "TextFormatterTools tester" << endl << "=========================" << endl;
  TextFormatterToolsTest::tests t;
  return t.run();
}
