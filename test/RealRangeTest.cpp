#include "NullDictionary.h"
#include "RealRange.h"
#include <regression/tframe.h>
#include <iostream>
#include <string>

using namespace std;

namespace RealRangeTest
{
//! Test realize() for real ranges
void realize_range(void)
{
  using namespace TextGen;

  RealRange r1(1.0, 2.5);
  if (r1.realize(NullDictionary()) != "1.0-2.5")
    TEST_FAILED("realization of RealRange(1.0,2.5) failed: " + r1.realize(NullDictionary()));

  RealRange r2(1.5, 1.5);
  if (r2.realize(NullDictionary()) != "1.5")
    TEST_FAILED("realization of RealRange(1.5,1.5) failed: " + r2.realize(NullDictionary()));

  // Different values which are equal at the requested precision
  RealRange r3(1.01, 1.04, "-", 1);
  if (r3.realize(NullDictionary()) != "1.0")
    TEST_FAILED("realization of RealRange(1.01,1.04) failed: " + r3.realize(NullDictionary()));

  TEST_PASSED();
}

//! The actual test driver
class tests : public tframe::tests
{
  //! Overridden message separator
  virtual const char* error_message_prefix() const { return "\n\t"; }
  //! Main test suite
  void test(void) { TEST(realize_range); }

};  // class tests

}  // namespace RealRangeTest

int main(void)
{
  cout << endl << "RealRange tester" << endl << "================" << endl;
  RealRangeTest::tests t;
  return t.run();
}
