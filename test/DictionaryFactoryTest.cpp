#include "Dictionary.h"
#include "DictionaryFactory.h"
#include <boost/locale.hpp>
#include <calculator/Settings.h>
#include <newbase/NFmiSettings.h>
#include <regression/tframe.h>
#include <iostream>
#include <locale>
#include <memory>
#include <string>

using namespace std;

namespace DictionaryFactoryTest
{
//! Test create
void create(void)
{
  using namespace TextGen;

  // Should succeed
  std::shared_ptr<Dictionary> dict1(DictionaryFactory::create("null"));
  std::shared_ptr<Dictionary> dict2(DictionaryFactory::create("basic"));
  std::shared_ptr<Dictionary> dict3(DictionaryFactory::create("file"));

  // Should throw
  bool thrown = false;
  try
  {
    std::shared_ptr<Dictionary> dict4(DictionaryFactory::create("foobar"));
  }
  catch (...)
  {
    thrown = true;
  }
  if (!thrown)
    TEST_FAILED("create(foobar) should have thrown");

  TEST_PASSED();
}

//! A failed init must leave a multilanguage dictionary in its earlier language
void failed_init(void)
{
  using namespace TextGen;

  Settings::set("textgen::filedictionaries", "dictionaries");
  Settings::set("textgen::podictionaries", "../po");

  for (const string type : {"multifile", "multipo"})
  {
    std::shared_ptr<Dictionary> dict(DictionaryFactory::create(type));
    dict->init("fi");

    bool thrown = false;
    try
    {
      dict->init("xx");
    }
    catch (...)
    {
      thrown = true;
    }
    if (!thrown)
      TEST_FAILED(type + ": init(xx) should have thrown");

    if (dict->language() != "fi")
      TEST_FAILED(type + ": language should be fi after a failed init(xx), not " +
                  dict->language());

    if (!dict->contains("tanaan") || dict->find("tanaan").empty())
      TEST_FAILED(type + ": tanaan should be found after a failed init(xx)");

    // The failure must not be remembered as the active language
    thrown = false;
    try
    {
      dict->init("xx");
    }
    catch (...)
    {
      thrown = true;
    }
    if (!thrown)
      TEST_FAILED(type + ": the second init(xx) should have thrown");
  }

  // The database dictionaries cannot be initialized without the connection settings.
  // The failed language must not become the active one.
  for (const string type : {"multimysql", "multipostgresql"})
  {
    std::shared_ptr<Dictionary> dict(DictionaryFactory::create(type));

    for (int i = 1; i <= 2; i++)
    {
      bool thrown = false;
      try
      {
        dict->init("fi");
      }
      catch (...)
      {
        thrown = true;
      }
      if (!thrown)
        TEST_FAILED(type + ": init(fi) number " + to_string(i) +
                    " should have thrown without the database settings");

      if (!dict->language().empty())
        TEST_FAILED(type + ": language should be empty after a failed init(fi), not " +
                    dict->language());
    }
  }

  TEST_PASSED();
}

//! The actual test driver
class tests : public tframe::tests
{
  //! Overridden message separator
  virtual const char* error_message_prefix() const { return "\n\t"; }
  //! Main test suite
  void test(void)
  {
    TEST(create);
    TEST(failed_init);
  }
};  // class tests

}  // namespace DictionaryFactoryTest

int main(void)
{
  boost::locale::generator generator;
  std::locale::global(generator(""));

  NFmiSettings::Init();
  NFmiSettings::Set("textgen::database", "textgen2");

  cout << endl << "DictionaryFactory tester" << endl << "========================" << endl;
  DictionaryFactoryTest::tests t;
  return t.run();
}
