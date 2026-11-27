#pragma once

#include "CloudinessForecast.h"
#include "PrecipitationForecast.h"
#include "Sentence.h"
#include "ThunderForecast.h"
#include "WeatherForecast.h"
#include <calculator/TextGenPosixTime.h>
#include <calculator/WeatherArea.h>
#include <calculator/WeatherPeriod.h>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

class MessageLogger;

namespace TextGen
{
class FogForecast;
class Paragraph;
class WeatherForecastStory;

class PeriodPhraseGenerator
{
 public:
  PeriodPhraseGenerator(const std::string& var) : itsVar(var) {}

  bool dayExists(int n) const;
  bool phraseExists(const WeatherPeriod& period) const;
  Sentence getPeriodPhrase(const WeatherPeriod& period);
  void reset();

 private:
  std::set<int> dayNumbers;
  std::map<WeatherPeriod, Sentence> periodPhrases;
  const std::string& itsVar;
};

class WeatherForecastStoryItem
{
 public:
  WeatherForecastStoryItem(WeatherForecastStory& weatherForecastStory,
                           WeatherPeriod period,
                           story_part_id storyPartId);

  virtual ~WeatherForecastStoryItem() = default;
  Sentence getSentence();
  // if periods are merged this must be overwritten
  virtual WeatherPeriod getStoryItemPeriod() const;
  virtual Sentence getStoryItemSentence() { return {}; }
  unsigned int getPeriodLength() const;
  int forecastPeriodLength() const;
  int storyItemPeriodLength() const;
  static Sentence getTodayVectorSentence(const std::vector<Sentence*>& todayVector,
                                         unsigned int theBegIndex,
                                         unsigned int theEndIndex);
  Sentence getPeriodPhrase();
  Sentence getPeriodPhrase(bool theFromSpecifier,
                           const WeatherPeriod* thePhrasePeriod = nullptr,
                           bool theStoryUnderConstructionEmpty = true);
  std::string checkForAamuyoAndAamuPhrase(bool theFromSpecifier,
                                          const WeatherPeriod& thePhrasePeriod);
  Sentence checkForExtendedPeriodPhrase(const WeatherPeriod& thePhrasePeriod);

  story_part_id getStoryPartId() const { return theStoryPartId; }
  const WeatherPeriod& getPeriod() const { return thePeriod; }
  bool isIncluded() const { return theIncludeInTheStoryFlag; }
  unsigned int numberOfAdditionalSentences() const { return theAdditionalSentences.size(); }
  std::pair<WeatherPeriod, Sentence> getAdditionalSentence(unsigned int index) const;

  // protected:
  std::vector<std::pair<WeatherPeriod, Sentence>> theAdditionalSentences;
  WeatherForecastStory& theWeatherForecastStory;
  WeatherPeriod thePeriod;
  story_part_id theStoryPartId;
  // can be used to control if this item is included in the story
  bool theIncludeInTheStoryFlag = false;
  Sentence theSentence;

  // if periods are merged this points to the megreable period
  WeatherForecastStoryItem* thePeriodToMergeWith = nullptr;

  friend class WeatherForecastStory;

 private:
};

class PrecipitationForecastStoryItem : public WeatherForecastStoryItem
{
 public:
  PrecipitationForecastStoryItem(WeatherForecastStory& weatherForecastStory,
                                 const WeatherPeriod& period,
                                 story_part_id storyPartId,
                                 float intensity,
                                 float extent,
                                 unsigned int form,
                                 precipitation_type type,
                                 bool thunder);

  Sentence getStoryItemSentence() override;
  bool isWeakPrecipitation(const wf_story_params& theParameters) const;
  float precipitationExtent() const;
  unsigned int precipitationForm() const;

 private:
  Sentence getLongPeriodPrecipitationSentence(const PrecipitationForecast& prForecast,
                                              const WeatherPeriod& forecastPeriod,
                                              const WeatherPeriod& storyItemPeriod);
  Sentence getShortPeriodPrecipitationSentence(const PrecipitationForecast& prForecast,
                                               const WeatherPeriod& forecastPeriod,
                                               const WeatherPeriod& storyItemPeriod);
  float theIntensity = 0;
  float theExtent = 0;
  unsigned int theForm = 0;
  precipitation_type theType;

  // this flag indicates wheather thunder exists or not during the period
  bool theThunder = false;

  // this flag indicates whether we tell about
  // ending precipitation period (poutaantuu)
  bool thePoutaantuuFlag = false;

  // if precipitation has been weak we dont report ending of it
  bool theReportPoutaantuuFlag = false;

  int theFullDuration = 0;  // includes precipitation period beyond the forecast period

  // hours with precipitation when successive sea periods have been merged over dry gaps,
  // 0 if the item has not been merged
  unsigned int theMergedPrecipitationHours = 0;
  // the dry gaps between the merged periods
  std::vector<WeatherPeriod> theDryGaps;

  friend class WeatherForecastStory;
  friend class CloudinessForecastStoryItem;
};

class CloudinessForecastStoryItem : public WeatherForecastStoryItem
{
 public:
  CloudinessForecastStoryItem(WeatherForecastStory& weatherForecastStory,
                              const WeatherPeriod& period,
                              story_part_id storyPartId,
                              PrecipitationForecastStoryItem* previousPrecipitationStoryItem,
                              PrecipitationForecastStoryItem* nextPrecipitationStoryItem);

  Sentence getStoryItemSentence() override;
  Sentence cloudinessChangeSentence();

 private:
  bool shouldSkipShortEndPeriod(const WeatherPeriod& storyItemPeriod) const;
  void buildPoutaantuuSentence(const CloudinessForecast& clForecast,
                               const PrecipitationForecast& prForecast);
  Sentence buildCloudinessSentence(const CloudinessForecast& clForecast,
                                   const PrecipitationForecast& prForecast,
                                   const WeatherPeriod& storyItemPeriod);
  PrecipitationForecastStoryItem* thePreviousPrecipitationStoryItem;
  PrecipitationForecastStoryItem* theNextPrecipitationStoryItem;
  bool theReportAboutDryWeatherFlag = false;
  Sentence thePoutaantuuSentence;
  Sentence theShortFormSentence;
  Sentence theChangeSentence;
  TextGenPosixTime theCloudinessChangeTimestamp;

  friend class WeatherForecastStory;
};

class WeatherForecastStory
{
 public:
  WeatherForecastStory(const std::string& var,
                       const TextGen::WeatherPeriod& forecastPeriod,
                       const TextGen::WeatherArea& weatherArea,
                       wf_story_params& parameters,
                       const TextGenPosixTime& forecastTime,
                       const PrecipitationForecast& precipitationForecast,
                       const CloudinessForecast& cloudinessForecast,
                       const FogForecast& fogForecast,
                       const ThunderForecast& thunderForecast,
                       MessageLogger& logger);

  ~WeatherForecastStory();
  WeatherForecastStory(const WeatherForecastStory&) = default;
  WeatherForecastStory& operator=(const WeatherForecastStory&) = delete;

  Paragraph getWeatherForecastStory();
  Paragraph getWeatherForecastStoryAtSea();
  const WeatherPeriod& getStoryPeriod() const { return theForecastPeriod; }
  const std::vector<std::shared_ptr<WeatherForecastStoryItem>>& getStoryItemVector() const
  {
    return theStoryItemVector;
  }
  Sentence getPeriodPhrase(const WeatherPeriod& period);

  void logTheStoryItems() const;

 private:
  void addPrecipitationStoryItems();
  void addCloudinessStoryItems();
  void mergePeriodsWhenFeasible();
  Sentence getTimePhrase() const;
  void mergePrecipitationPeriodsWhenFeasible();
  void mergeCloudinessPeriodsWhenFeasible();
  bool tryMergePrecipitationItems(PrecipitationForecastStoryItem* prev,
                                  PrecipitationForecastStoryItem* curr,
                                  WeatherForecastStoryItem* prevStoryItem);

  // Helpers for getWeatherForecastStoryAtSea
  struct SeaStoryStats
  {
    unsigned int forecastPeriodLength = 0;
    unsigned int precipitationPeriodLength = 0;
    unsigned int precipitationAndFogPeriodLength = 0;
    unsigned int badVisibilityPeriodLength = 0;
    unsigned int badVisibilityPeriodLengthWater = 0;
    bool inManyPlaces = false;
    bool badVisibility = false;
    bool snowPrecipitationFormInvolved = false;
  };

  using SeaStoryItems = std::vector<std::pair<story_part_id, unsigned int>>;

  SeaStoryItems collectSeaStoryItems();
  void collectPrecipitationSeaStoryItem(unsigned int i, SeaStoryItems& storyItems);
  void mergeSuccessiveSeaPrecipitationPeriods(SeaStoryItems& storyItems);
  void processFogItem(unsigned int i,
                      const SeaStoryItems& storyItems,
                      WeatherForecastStoryItem*& previousCloudinessPeriod,
                      std::vector<Sentence>& sentences,
                      SeaStoryStats& stats);
  void processMergedFogItems(WeatherForecastStoryItem* first,
                             WeatherForecastStoryItem* second,
                             std::vector<Sentence>& sentences,
                             SeaStoryStats& stats);
  void processSingleFogItem(WeatherForecastStoryItem* item,
                            std::vector<Sentence>& sentences,
                            SeaStoryStats& stats);
  void processPrecipitationItem(WeatherForecastStoryItem* item,
                                std::vector<Sentence>& sentences,
                                SeaStoryStats& stats);
  void appendVisibilitySentence(std::vector<Sentence>& sentences, const SeaStoryStats& stats) const;

  const std::string theVar;
  const WeatherPeriod& theForecastPeriod;
  const WeatherArea& theWeatherArea;
  wf_story_params& theParameters;
  const TextGenPosixTime& theForecastTime;
  const PrecipitationForecast& thePrecipitationForecast;
  const CloudinessForecast& theCloudinessForecast;
  const FogForecast& theFogForecast;
  const ThunderForecast& theThunderForecast;
  MessageLogger& theLogger;
  int theStorySize = 0;
  bool theShortTimePrecipitationReportedFlag = false;
  bool theReportTimePhraseFlag = false;
  bool theCloudinessReportedFlag = false;
  bool theAddAluksiWord = false;
  PeriodPhraseGenerator thePeriodPhraseGenerator;

  std::vector<std::shared_ptr<WeatherForecastStoryItem>> theStoryItemVector;

  friend class PrecipitationForecastStoryItem;
  friend class CloudinessForecastStoryItem;
  friend class WeatherForecastStoryItem;
};
}  // namespace TextGen
