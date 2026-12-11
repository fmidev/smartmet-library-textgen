%define DIRNAME textgen
%define LIBNAME smartmet-%{DIRNAME}
%define SPECNAME smartmet-library-%{DIRNAME}
%define DEVELNAME %{SPECNAME}-devel
Summary: textgen library
Name: %{SPECNAME}
Version: 26.12.11
Release: 1%{?dist}.fmi
License: FMI
Group: Development/Libraries
URL: https://github.com/fmidev/smartmet-library-textgen
Source0: %{name}.tar.gz

%if 0%{?rhel} && 0%{rhel} < 9
%define smartmet_boost boost169
%else
%define smartmet_boost boost
%endif

BuildRoot: %{_tmppath}/%{name}-%{version}-%{release}-buildroot-%(%{__id_u} -n)
BuildRequires: %{smartmet_boost}-devel
BuildRequires: gcc-c++
BuildRequires: gdal312-devel
BuildRequires: make
BuildRequires: mariadb-devel
BuildRequires: mysql++-devel
BuildRequires: rpm-build
BuildRequires: smartmet-library-calculator-devel >= 26.12.3-2
BuildRequires: smartmet-library-macgyver-devel >= 26.12.3
BuildRequires: smartmet-library-newbase-devel >= 26.12.3-4
BuildRequires: smartmet-library-gis-devel >= 26.12.3
Requires: gdal312-libs
Requires: smartmet-library-calculator >= 26.12.3-2
Requires: smartmet-library-macgyver >= 26.12.3
Requires: smartmet-library-newbase >= 26.12.3-4
%if 0%{?rhel} && 0%{rhel} == 8
Requires: libpqxx >= 1:7.7.0, libpqxx < 1:7.8.0
BuildRequires: libpqxx-devel >= 1:7.7.0, libpqxx-devel < 1:7.8.0
#TestRequires: libpqxx-devel >= 1:7.7.0, libpqxx-devel < 1:7.8.0
%else
%if 0%{?rhel} && 0%{rhel} == 9
Requires: libpqxx >= 1:7.9.0, libpqxx < 1:7.10.0
BuildRequires: libpqxx-devel >= 1:7.9.0, libpqxx-devel < 1:7.10.0
#TestRequires: libpqxx-devel >= 1:7.9.0, libpqxx-devel < 1:7.10.0
%else
%if 0%{?rhel} && 0%{rhel} >= 10
Requires: libpqxx >= 1:7.10.0, libpqxx < 1:7.11.0
BuildRequires: libpqxx-devel >= 1:7.10.0, libpqxx-devel < 1:7.11.0
#TestRequires: libpqxx-devel >= 1:7.10.0, libpqxx-devel < 1:7.11.0
%else
Requires: libpqxx
BuildRequires: libpqxx-devel
#TestRequires: libpqxx-devel
%endif
%endif
%endif

Provides: %{SPECNAME}
Obsoletes: libsmartmet-textgen < 17.1.4
Obsoletes: libsmartmet-textgen-debuginfo < 17.1.4
#TestRequires: %{smartmet_boost}-devel
#TestRequires: gcc-c++
#TestRequires: mysql++-devel
#TestRequires: smartmet-library-calculator-devel >= 26.12.3-2
#TestRequires: smartmet-library-macgyver-devel >= 26.12.3
#TestRequires: smartmet-library-newbase-devel >= 26.12.3-4
#TestRequires: smartmet-library-gis-devel >= 26.12.3
#TestRequires: smartmet-library-regression
#TestRequires: smartmet-timezones
#TestRequires: php-cli

%description
FMI textgen library

%prep
rm -rf $RPM_BUILD_ROOT

%setup -q -n %{SPECNAME}
 
%build
make %{_smp_mflags}

%install
%makeinstall

%clean
rm -rf $RPM_BUILD_ROOT

%files
%defattr(0775,root,root,0775)
%{_libdir}/lib%{LIBNAME}.so
%{_datadir}/smartmet/%{DIRNAME}/*.po

%post -p /sbin/ldconfig
%postun -p /sbin/ldconfig

%package -n %{DEVELNAME}
Summary: FMI textgen development files
Provides: %{DEVELNAME}
Requires: %{SPECNAME}
Requires: %{SPECNAME} = %{version}-%{release}
Requires: smartmet-library-calculator-devel >= 26.12.3-2
Requires: smartmet-library-newbase-devel >= 26.12.3-4
Requires: smartmet-library-macgyver-devel
Requires: gdal312-devel
Requires: %{smartmet_boost}-devel
Obsoletes: libsmartmet-textgen-devel < 17.1.4

%description -n %{DEVELNAME}
FMI textgen development files

%files -n %{DEVELNAME}
%defattr(0664,root,root,0775)
%{_includedir}/smartmet/%{DIRNAME}

%changelog
* Fri Dec 11 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.12.11-1.fmi
- Removed redundant destructor declarations

* Fri Dec 04 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.12.4-1.fmi
- Replaced sprintf by snprintf and std::to_string in the temperature story log

* Thu Dec 3 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.12.3-2.fmi
- Settings and mask cache fixes
- weather_forecast text fixes: precipitation, fog, cloudiness and phrases
- Wind text fixes
- Temperature, frost, humidity and road text fixes

* Thu Dec 3 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.12.3-1.fmi
- Repackaged due to the ABI change of the date library in macgyver

* Wed Dec 02 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.12.2-1.fmi
- Fixed crashes and exceptions: wind_overview with specify_part_of_the_day false, a
  dangling reference in wind_anomaly, three stories for a period without a full day,
  CloudinessForecast with less than three hours of data, format_time with an empty result,
  and dictionaries left without a language by a failed init
- Fixed forecast texts: merging short nightly gaps between rain periods, the climatology
  period across the New Year and on the leap day, the upper limit of wind_speed_interval,
  the afternoon temperature time, temperature_day reporting a missing value as 32700
  degrees, the cloudiness sentence naming the coast and the inland twice, a period without
  data called cloudy, and get_min_max losing the maximum
- Fixed number formatting of values rounding to -0.0 and of ranges of two equal numbers
- Fixed the bounding box of an index mask at negative coordinates, the time tags of the
  extended debug formatter and SoneraTextFormatter repeating earlier documents

* Mon Nov 30 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.11.30-1.fmi
- GDAL error messages are now included in the exceptions thrown when a GDAL call fails
- A failed PostGIS connection is reported with the database and the host instead of the connection string

* Fri Nov 27 2026 Andris Pavēnis <andris.pavenis@fmi.fi> 26.11.27-1.fmi
- Add cancelation check in possibly long operations

* Wed Nov 18 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.11.18-1.fmi
- Optimized direction masks (northern, southern etc parts of an area): only the grid
  points close to the area are tested instead of the entire grid
- Removed the unused phrase "maan" from all dictionaries
- Fixed the typo "varaible" in the English dictionaries

* Mon Nov 16 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.11.16-1.fmi
- turn_phrases = veering_backing no longer states the sense of a turn as a literal
  "clockwise" or "counterclockwise" ("medurs", "med uret", "med klokka" etc): the
  veering and backing dictionary keys now repeat the neutral turn phrases in all
  languages except English, Dutch and the German qualifiers "rechtdrehend" and
  "rückdrehend", which are established forecast terms. Finnish was already neutral

* Fri Nov 13 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.11.13-1.fmi
- Include cleanup: headers include what they use and prefer forward declarations,
  unnecessary includes removed. No functional changes, but code using these headers may
  need to add includes it used to get indirectly

* Wed Nov 11 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.11.11-1.fmi
- Fixed typos in messages, comments and identifiers

* Fri Oct 23 2026 Pertti Kinnia <pertti.kinnia@fmi.fi> - 26.10.23-1.fmi
- Repackage due to macgyver ABI changes (PostgreSQLConnectionOptions)

* Mon Oct 19 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.10.17-2.fmi
- Repackaged: simultaneous CI runs corrupted the 26.10.17-1 RPMs
* Sat Oct 17 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.10.17-1.fmi
- Wrap lines longer than 100 columns in the refactored code
- PostGISDataSource::readData: destroy features which have no area name
- Split functions with a cognitive complexity above 25 into smaller helpers, no functional changes
- ABI change: new or changed members in installed headers, dependent packages must be rebuilt

* Fri Oct 16 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.10.16-1.fmi
- Fixed compiler warnings and clang-tidy findings (unused code, unreachable code, empty statements, member initialization, parameter passing, noexcept), no functional changes
- ABI change: parameters passed by const reference or by value, removed unused members and defaulted copy operations, dependent packages must be rebuilt

* Thu Oct 15 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.10.15-1.fmi
- Declare member functions and parameters const where nothing is modified (const correctness), no functional changes
- Requires 26.10.15 versions of newbase, calculator due to their ABI changes
- Fixed mechanical clang-tidy findings (internal linkage, unused parameters, initialization, redundant code), no functional changes
- Fixed clang-tidy style findings (loops, nested conditionals, dead code)
- Fixed clang-tidy correctness findings (member initialization, rule of five, printf formats, dead stores)
- Replaced the constant macros with constexpr variables

* Sun Oct 11 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.10.11-1.fmi
- Include <array> where std::array is used, TemperatureStoryTools.cpp did not compile with clang
- Guard CloudinessForecast against a missing data source
- Use auto and return {} where clang-tidy suggests it, no functional changes

* Sat Oct 03 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.10.3-1.fmi
- Remove unnecessary copies found by clang-tidy performance checks
- Test against the repository translations, not the installed ones

* Wed Sep 23 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.9.23-1.fmi
- wind_sea_overview: a change and its turn are reported when they start, "Illasta alkaen vähitellen heikkenevää pohjoiseen kääntyvää tuulta, aamulla 2-4 m/s"; the head key "[iltapaivalla] [nopeasti] [heikkenevaa] [kaantyvaa tuulta]" replaces the noun-less head and the translative time phrases ("aamuksi" and their tomorrow and weekday forms) are removed from the dictionaries
- wind_sea_overview: a change with a turn within one part of the day names the time once ("Aamupäivällä voimistuvaa, kaakkoon kääntyvää tuulta"); en.po "from the forenoon"; en-marine turn-to directions without "to the" ("becoming southwest")

* Mon Sep 21 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.9.21-6.fmi
- Veering and backing directions are one glyph (QualifiedDirectionPhrase) whose translation may use the turn-to or the noun form of the direction; Finnish, which never states the sense of a turn, writes "pohjoiseen kääntyvää tuulta"
- wind_sea_overview: when a change sentence ends with a new direction the wind is named once, at the end, with the turn and the time by which it has happened ("vähitellen heikkenevää, aamuksi pohjoiseen kääntyvää tuulta 2-4 m/s", "northerly wind by the morning"); a change from the start of the story that ends in a turn begins with the state at the start instead of "aluksi". New dictionary keys "[iltapaivalla] [nopeasti] [heikkenevaa]", "kaantyen [etelaan] [etelatuulta]" and the translative time phrases "aamuksi" etc. with their tomorrow and weekday forms in all languages; outside fi and en the translative forms repeat the plain phrase

* Mon Sep 21 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.9.21-5.fmi
- Fixed a random "end time must be after start time" failure in wind_overview and the fog forecast: empty periods were built from two separate current-time values that could straddle a second boundary

* Mon Sep 21 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.9.21-4.fmi
- wind_overview: turn_phrases = veering_backing qualifies a changed direction as clockwise or counterclockwise as in wind_sea_overview; new "myotapaivaan/vastapaivaan kaantyen" dictionary keys in all languages, translations outside fi, sv and en await native review

* Mon Sep 21 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.9.21-3.fmi
- wind_overview, wind_sea_overview: a change of day that the reader could not infer is marked also with weekdays = false ("huomenna iltapaivalla"), chosen with the new day::phrases preference list (tomorrow, weekday, none); with weekdays = true wind_overview is unchanged
- wind_sea_overview: the latest time phrase is kept in the WeatherArea history shared by the stories of a product
- New "huomenna <part of day>" dictionary keys in all languages; translations outside fi, sv and en await native review
- Documented that string settings are written without quotes (tolerated from smartmet-library-calculator 26.9.21)

* Mon Sep 21 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.9.21-2.fmi
- wind_sea_overview: convective gust cells are detected and removed from the area statistics as in wind_overview (convective_cell_* settings) and reported in a separate sentence only with convective_cell_reporting = true
- wind_sea_overview: weekdays setting (default true) names the day when a time phrase moves to another day; storm level gusts are "hyvin voimakkaita puuskia"
- wind_overview: fixed the misspelled weekday and an out of range lookup in the story log

* Mon Sep 21 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.9.21-1.fmi
- wind_sea_overview: optional separate_initial_sentence setting; a change that begins at the start of the story is written as a steady sentence plus a time-phrased change sentence ("Etelätuulta 4-6 m/s. Iltapäivästä alkaen vähitellen voimistuvaa tuulta, illalla 11-13 m/s.") instead of one sentence with "aluksi". Default false keeps the old behaviour

* Wed Sep 16 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.9.16-1.fmi
- wind_overview: optional wind_speed_separate_initial_sentence setting; a change that begins at the start of the story is written as a steady sentence plus a time-phrased change sentence ("Lounaistuulta 10-14 m/s. Iltapäivällä heikkenevää tuulta, illasta alkaen 8-11 m/s.") instead of one sentence with "aluksi". Default false keeps the old behaviour
- wind_overview: with wind_speed_report_final_level the range reported last in the previous sentence is the reference for later sentences
- wind_overview: optional wind_speed_report_final_level setting; inside a strengthening/weakening sentence the new speed range is reported from the first hour at which the hourly range has settled at the end-of-change range, instead of where the cumulative change reaches wind_speed_threshold. Default false keeps the old behaviour

* Sun Sep  6 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.9.6-2.fmi
- Added story wind_sea_overview for open-sea areas: change detection on the time smoothed area mean wind, ranges from spatial percentiles around the mean, vector mean direction, optional gust sentence. No "top wind" statistic is used
- Added veering/backing turn phrases (turn_phrases = veering_backing) with translations in all dictionaries; non fi/sv/en translations await native review
- Fixed lv.po: 117 phrases had unconverted named placeholders instead of [1]...[N]
- Added test/WindSeaOverviewTest.cpp and docs/users/stories/wind/wind_sea_overview.md

* Sun Sep  6 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.9.6-1.fmi
- wind_overview: added optional setting wind_speed_intermediate_report_limit (m/s, default 0 = unchanged behaviour). When set, intermediate wind speed intervals inside a strengthening/weakening sentence are reported only where the top wind reaches the limit; the start of the story and the end of each change are always reported. Lets marine texts drop e.g. "aamuyöllä 3-7 m/s" between "illasta alkaen heikkenevää tuulta" and "aamulla 1-4 m/s"

* Mon Aug 17 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.8.17-2.fmi
- Fixed a memory leak in merge_missing_wind_speed_event_periods2: event periods replaced by merged or re-examined ones were dropped from the vector without being deleted, and deallocate_data_structures only frees what is left in it (1.3 kB per wind story area in the new test case)
- Removed the unused merge_missing_wind_speed_event_periods and its helpers; the live code path is merge_missing_wind_speed_event_periods2
- Added test/WindEventPeriodMergeTest.cpp covering the event period merge pass and its ownership contract

* Mon Aug 17 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.8.17-1.fmi
- Fixed spurious 'edelleen' ('continues to strengthen/weaken') in wind stories: WindEventPeriodDataItem::theSuccessiveEventFlag was read uninitialized, so the phrase appeared at random and replaced the correct 'vähitellen'/'nopeasti' qualifier even when the wind had previously been weakening
- The successive-event flag is now recomputed on every remove_short_missing_periods pass instead of accumulating stale decisions, and is propagated when event periods are merged or split, so 'edelleen' reflects the final event sequence
- Added test/WindSuccessiveEventTest.cpp covering the successive-event flag (wind_overview itself is still untested)

* Mon May 25 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.5.25-1.fmi
- Restored Latvian language support: added po/lv.po (2146 translated entries)
- Renamed convective_storm_* configuration keys and types to convective_cell_* (the detector flags local cells, not storms)
- Renamed convective_storm_min_duration/min_area_fraction to convective_cell_max_duration/max_area_fraction to reflect their actual upper-bound semantics
- Added per-timestep diagnostic logging to the convective cell detector (one entry summary + a top-share line per timestep, fired even when the share is zero, so thresholds can be tuned from data)
- Lowered convective_cell_cutoff default from MYRSKY_LOWER_LIMIT (20.5) to KOVA_LOWER_LIMIT (13.5), matching the FMI "kova tuuli" warning level — the previous default only ever flagged cells reaching storm intensity
- Convective cell sentence is now intensity-tiered: cells whose peak top wind reaches MYRSKY_LOWER_LIMIT use "hyvin voimakkaita puuskia", lower-peak cells use "voimakkaita puuskia"
- Convective cell detection now runs against the gust diagnostic (HourlyMaximumGust / GustSpeed) instead of MaximumWind: in high-resolution NWP the cells' signature lives in the gust parameter, not the base wind speed, so the previous MaximumWind-based detection found nothing. The cell's peak gust is what gets reported in the follow-up sentence, and the gust distribution's tail is also zeroed alongside the base-wind distributions when the cell is removed
- Added convective_cell_min_area_fraction lower bound (default 0%): a timestep is flagged only when its gust share is strictly between min and max area fractions. Raising the min breaks long runs at the troughs between discrete cells (e.g. with min=4% a 1-3% trough lets two adjacent cells be detected separately instead of being merged into one synoptic-length run that gets rejected)
- Deduplicate per-timestep diagnostic logging — the candidate line is emitted once per timestep regardless of how many times the cell-run logic evaluates it
- Added the new "voimakkaita puuskia" dictionary key (introduced with the tiered convective-cell phrasing) to every .po file under textgen/po/ with a per-language translation derived from each file's existing "hyvin voimakkaita puuskia" rendering (only sonera.po is intentionally untouched — it does not carry the cell phrases)
- Convective cell sentence now includes a time-of-day qualifier (e.g. "illalla") when the period maps cleanly to a part of day via get_narrow_time_phrase. Phrasing built from three new template dictionary keys (plain / one-qualifier / two-qualifier) with positional [N] placeholders so each language's msgstr can reorder time-vs-quadrant freely. Quadrant phrases (pohjoisosissa, etelaosissa, itaosissa, lansiosissa) are now first-class dictionary keys instead of raw Finnish strings — added with translations to all 22 multilingual .po files
- Collapse multiple convective cells into a single follow-up sentence: report the strongest peak gust over the union period (with shared dominant quadrant if every cell agrees). Per-cell sentences read as noise when several adjacent cells fired; the diagnostic log still lists each cell individually. When the union spans three or more parts of day (which get_narrow_time_phrase doesn't have a combined label for), the time falls back to the strongest cell's own period
- Renormalize the per-timestep wind speed distributions after a convective cell is removed, so the post-removal distribution still sums to its original total instead of leaving a deficit. Bare zeroing of the high-wind buckets could silently break downstream coverage walks: WindForecast::get_peak_wind seeks a 98% cumulative-share threshold, and after a cell removal of (say) 15% the cumulative might never cross 98%, leaving peak/peak-time fields at their default and producing a bogus "peak: 0" downstream that propagated into a "4...6" minimum-interval-size fallback in the strengthening sentence ("in the evening 4-6 m/s" after a previous "4-8 m/s" period — reading as decreasing while the wind was actually strengthening)
- Insert the convective cell sentence chronologically between wind sentences instead of appending at the end, so the narrative reads in time order. WindForecast now exposes getWindStoryParts() returning per-sentence-info Paragraphs tagged with their WeatherPeriod; wind_overview anchors the cell sentence after the wind sentence whose period contains the strongest cell's start. When inserted between wind sentences the cell sentence drops its own time qualifier — the surrounding wind text already pins the time, and repeating "in the evening" would read poorly
- Reset theContextualMaxIntervalSize to theMaxIntervalSize at the start of every get_plain_wind_speed_interval call. The cap (lowered to 4 m/s when a period's top wind is below the warning threshold) is supposed to be per-period but was mutating shared story params, so an earlier call evaluating a low-wind sub-period (e.g. the start of a long strengthening at 9.9 m/s) stuck the cap at 4 for the rest of the run. That narrowed the strengthening's report at its tail (top wind 14.6 m/s, well above threshold) from a sensible 7..15 down to 7..11, producing a sentence that read as decreasing despite "increasing further"
- po/en.po: fixed the long-standing "strenghten*" typo to "strengthen*" everywhere (38 lines), fixed "contines" typo, and corrected the grammar of the "continues to [2]" template at line 5321 to "continues [2]" — the [2] placeholder substitutes a present participle ("strengthening" / "weakening"), so "continues to strengthening" was ungrammatical. The other "continues to strengthen" literals in en.po use the infinitive directly and remain correct after the spelling fix.
- Added min_weakening_duration setting (default 2 hours): suppress wind-weakening events shorter than this duration. Short standalone weakening events are usually spurious — a brief dip in the equalized base wind that survives convective cell removal — and reading them as standalone "wind weakens" sentences misleads the reader. Setting the knob to 0 disables the suppression.
- Tautology resolver: when shifting a sentence's period to find a different part-of-day time phrase, require the shifted period to still overlap with the original event period. Without the overlap constraint a 1-hour weakening at ilta could have its time phrase nudged forward two hours into iltayö (entirely outside the actual event), producing sentences whose time phrase points to a slot in which nothing actually happens. With the constraint, when no overlapping shift yields a different part-of-day, the resolver keeps the original (tautological) time phrase rather than fabricating a misleading alternative.
- Fixed MessageLoggerStream so that plain text streamed via theLog << "..." actually reaches the log file (previously buffered in the streambuf and silently dropped — only [Entering]/[Leaving] markers and Glyph dumps were ever flushed)

* Sun May 24 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.5.24-3.fmi
- Fixed integer underflow in code generating wind speed ranges
- Added new translations to po-files

* Sun May 24 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.5.24-2.fmi
- Added Fmi::Exception::Trace try/catch wrappers throughout the library for better stack traces

* Sun May 24 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.5.24-1.fmi
- textgen::podictionaries is now optional and has default value /usr/share/smartmet/textgen

* Fri Apr 17 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.4.17-1.fmi
- Bundled the .po language dictionaries into the library package
- Fixed PoDictionary to compile with GCC 11

* Mon Apr 13 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.4.13-1.fmi
- Added support for many more languages: ar, da, de, es, et, fr, id, it, ja, ko, nl, no, ru, sw, th, vi, zh
- Improved handling of thunder
- Improved handling of convective storms
- Simplified code for readability

* Tue Mar 31 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.3.31-1.fmi
- Refactored large methods to smaller ones for readability

* Fri Mar 27 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.3.27-1.fmi
- Added exception tracing

* Wed Feb  4 2026 Andris Pavēnis <andris.pavenis@fmi.fi> 26.2.4-1.fmi
- Update to proj-9.7, gdal-3.12, fmt-12

* Fri Jan  9 2026 Mika Heiskanen <mika.heiskanen@fmi.fi> - 26.9.1-1.fmi
- Added PositiveRange which throws if wind, precipitation etc ranges get negative values

* Tue Dec  9 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.12.9-1.fmi
- Repackaged due to calculator API changes

* Mon Dec  8 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.12.8-1.fmi
- Fixed error in wind direction deductions (QDTOOLS-276)
- Fixed CssTextFormatter not to use a global variable, was not thread safe
- Fixed an incorrect comparison in temperature_anomaly story
- Fixed wave_range story to use the configured range separator string
- Fixed bug in date verification: there can be only 30 days in months 4,6,9 and 11
- Fixed Dictionary API to be safe for temporary string inputs
- Added extended debug formatter
- Improved "until" headers to generate "tomorrow" instead of a weekday when possible
- Removed unused methods and functions
- Silenced hundreds of CodeChecker warnings on efficiency, readability, const correctness etc

* Fri Dec  5 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.12.5-2.fmi
- Fixed syntax errors in configuration variable names

* Fri Dec  5 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.12.5-1.fmi
- Added a HTML specific colon setting

* Thu Dec  4 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.12.4-1.fmi
- Added a CSS specific colon setting

* Tue Dec  2 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.12.2-2.fmi
- Fixed handling of "until Saturday evening" type titles

* Tue Dec  2 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.12.2-1.fmi
- Improvements to Weekdaytools: added support for forecasts ending at some forenoon

* Mon Dec  1 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.12.1-1.fmi
- Some fine tuning to period start and end time descriptions (QDTOOLS-275)
- Fixed syntax error in the output of CssFormatter

* Fri Nov 14 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.11.14-2.fmi
- Improved peak wind time phrase handling

* Fri Nov 14 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.11.14-1.fmi
- Fixes to time period handling

* Thu Nov 13 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.11.13-1.fmi
- Fixed "aamuyo" to start from 3 a.m., not 2 a.m.

* Wed Nov 12 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.11.12-1.fmi
- Fixed wind timephrases to obey the weekdays=false setting
- Mofied wind direction distribution colouring to be more informative
- Prefer later time descriptions when periods overlap
- Header time description improvements
- Fixed TimePhrase debug formatting
- Fixed wind timephrases to obey the weekdays=false setting

* Tue Nov 11 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.11.11-1.fmi
- Added class TimePhrase
- Added class ExtendedDebugFormetter
- Improved CssTextFormatter customization

* Mon Nov 10 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.11.10-1.fmi
- Added median/mean information to distribution tables by printing the share in italic/bold

* Fri Nov  7 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.11.7-1.fmi
- Fixed afternoon and evening handling to be consistent (prefer evening from 17 onwards)

* Thu Oct  2 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.10.2-1.fmi
- Use Peak (98th percentile) instead of Maximum in wind_overview

* Tue May 27 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.5.27-1.fmi
- Disabled dense fog phrases, there is just fog

* Thu May 15 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.5.15-1.fmi
- Clarified code by naming some magic constants

* Fri Mar 21 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.3.21-1.fmi
- Fixed fog forecast not to produce "in the afternoon and in the afternoon"

* Thu Mar 20 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.3.20-1.fmi
- Added new options for "report_area" header to reduce its size: 'compact', 'date' and 'time'

* Wed Mar 19 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.3.19-1.fmi
- More collision resistant debug output for graphs and tables
- Fixed bug in wind_overview output

* Fri Mar  7 2025 Andris Pavēnis <andris.pavenis@fmi.fi> 25.3.7-1.fmi
- Use Fmi::Exception instead of TextGen::TextGenError

* Tue Feb 18 2025 Andris Pavēnis <andris.pavenis@fmi.fi> 25.2.18-1.fmi
- Update to gdal-3.10, geos-3.13 and proj-9.5

* Thu Jan 16 2025 Mika Heiskanen <mika.heiskanen@fmi.fi> - 25.1.16-1.fmi
- Fixed top wind speed calculation to use 1.07*mean if maximum wind forecast is missing, was previously +1.0

* Tue Oct 15 2024 Mika Heiskanen <mika.heiskanen@fmi.fi> - 24.10.15-1.fmi
- Added possibility to disable mention weekdays for wind_overview and weather_forecast_at_sea using "weekdays = false"

* Sat Sep 28 2024 Mika Heiskanen <mika.heiskanen@fmi.fi> - 24.9.28-1.fmi
- Repackaged due to PostgreSQLConnection ABI change

* Wed Sep 18 2024 Mika Heiskanen <mika.heiskanen@fmi.fi> - 24.9.18-1.fmi
- More lenient definitions for morning, afternoon and evening

* Wed Aug  7 2024 Andris Pavēnis <andris.pavenis@fmi.fi> 24.8.7-1.fmi
- Update to gdal-3.8, geos-3.12, proj-94 and fmt-11

* Wed Jul 17 2024 Andris Pavēnis <andris.pavenis@fmi.fi> 24.7.17-1.fmi
- Do not link with libboost_filesystem

* Fri Jul 12 2024 Andris Pavēnis <andris.pavenis@fmi.fi> 24.7.12-1.fmi
- Replace many boost library types with C++ standard library ones

* Mon May  6 2024 Andris Pavēnis <andris.pavenis@fmi.fi> 24.5.6-1.fmi
- Use Date library (https://github.com/HowardHinnant/date) instead of boost date_time

* Wed Apr 10 2024 Mika Heiskanen <mika.heiskanen@fmi.fi> - 24.4.10-1.fmi
- Added until_weekday and from_until_weekday header types which ignore "tomorrow" etc phrases

* Fri Mar  8 2024 Mika Heiskanen <mika.heiskanen@fmi.fi> - 24.3.8-1.fmi
- Added text phrases like "until Monday noon"

* Thu Mar  7 2024 Mika Heiskanen <mika.heiskanen@fmi.fi> - 24.3.7-1.fmi
- Added text phrases like "until Monday afternoon"
- Improved until-phrases to handle today and tomorrow separately

* Fri Feb 23 2024 Mika Heiskanen <mika.heiskanen@fmi.fi> 24.2.23-1.fmi
- Full repackaging

* Tue Feb 20 2024 Mika Heiskanen <mika.heiskanen@fmi.fi> - 24.2.20-2.fmi
- Updated heavy precipitation (water) limit from 2.0 to 4.0 mm/h (BRAINSTORM-2850)

* Tue Feb 20 2024 Mika Heiskanen <mika.heiskanen@fmi.fi> - 24.2.20-1.fmi
- "In the beginning" -phrase is now on by default

* Fri Feb 16 2024 Mika Heiskanen <mika.heiskanen@fmi.fi> - 24.2.16-1.fmi
- Logfile can now be set to "-" to indicate later output to stdout
- Adjusted cloudiness limits (BRAINSTORM-2866)

* Tue Jan 30 2024 Mika Heiskanen <mika.heiskanen@fmi.fi> 24.1.30-1.fmi
- Repackaged due to newbase ABI changes

* Tue Aug  1 2023 Andris Pavēnis <andris.pavenis@fmi.fi> 23.8.1-1.fmi
- Fix memory leaks

* Fri Jul 28 2023 Andris Pavēnis <andris.pavenis@fmi.fi> 23.7.28-1.fmi
- Repackage due to bulk ABI changes in macgyver/newbase/spine

* Mon Jul 10 2023 Andris Pavēnis <andris.pavenis@fmi.fi> 23.7.10-1.fmi
- Use postgresql 15, gdal 3.5, geos 3.11 and proj-9.0

* Fri Dec 16 2022 Mika Heiskanen <mika.heiskanen@fmi.fi> - 22.12.16-1.fmi
- Repackaged since PostgreSQLConnection ABI changed

* Wed Aug 24 2022 Mika Heiskanen <mika.heiskanen@fmi.fi> - 22.8.24-1.fmi
- Fixed resolution calculations in sub mask extractor

* Fri Jun 17 2022 Andris Pavēnis <andris.pavenis@fmi.fi> 22.6.17-1.fmi
- Add support for RHEL9, upgrade libpqxx to 7.7.0 (rhel8+) and fmt to 8.1.1

* Tue May 24 2022 Mika Heiskanen <mika.heiskanen@fmi.fi> - 22.5.24-1.fmi
- Repackaged due to NFmiArea ABI changes

* Fri May 20 2022 Mika Heiskanen <mika.heiskanen@fmi.fi> - 22.5.20-1.fmi
- Repackaged due to ABI changes to newbase LatLon methods

* Thu May 19 2022 Mika Heiskanen <mika.heiskanen@fmi.fi> - 22.5.19-1.fmi
- Removed need for NFmiPoint::Set for ABI compability with WGS84 branch code
- Safer NFmiFastQueryInfo::LatLon calls

* Wed May 18 2022 Mika Heiskanen <mika.heiskanen@fmi.fi> - 22.5.18-1.fmi
- Removed direct dependencies to legacy projections by using NFmiAreaTools factory methods instead

* Fri Jan 21 2022 Andris Pavēnis <andris.pavenis@fmi.fi> 22.1.21-1.fmi
- Repackage due to upgrade of packages from PGDG repo: gdal-3.4, geos-3.10, proj-8.2

* Thu Jan 13 2022 Anssi Reponen <anssi.reponen@fmi.fi> 22.1.13.1.fmi
- Change word describing heavy snowfall/snow showers (BRAINSTORM-2237)

* Fri Dec 17 2021 Mika Heiskanen <mika.heiskanen@fmi.fi> - 21.12.17-2.fmi
- Fixed the default value for setting 'use_in_the_beginning_phrase'

* Fri Dec 17 2021 Anssi Reponen <anssi.reponen@fmi.fi> 21.12.17-1.fmi
- Changed default values for thunder forecast configuration parameters (PAK-2297)
- New option 'dont_report_coastal_area' makes it possible to ignore coastal area in frost_onenight story (PAK-2302)
- New option 'use_in_the_beginning_phrase' makes it possible to start weather_forecast story with 'In the beginning'-phrase (PAK-2300)

* Tue Dec  7 2021 Andris Pavēnis <andris.pavenis@fmi.fi> 21.12.7-1.fmi
- Update to postgresql 13 and gdal 3.3

* Tue Oct 12 2021 Mika Heiskanen <mika.heiskanen@fmi.fi> - 21.10.12-1.fmi
- More clang-tidy

* Wed Oct  6 2021 Mika Heiskanen <mika.heiskanen@fmi.fi> - 21.10.6-1.fmi
- Used clang-tidy to modernize code

* Fri Sep 17 2021 Mika Heiskanen <mika.heiskanen@fmi.fi> - 21.9.17-1.fmi
- Added libpqxx requirements

* Wed Sep 15 2021 Anssi Reponen <anssi.reponen@fmi.fi> - 21.9.15-2.fmi
- Added support for textgen::schema option in PostgreSQL dictionary ('textgen' is default)

* Wed Sep 15 2021 Anssi Reponen <anssi.reponen@fmi.fi> - 21.9.15-1.fmi
- Support for PostgreSQL dictionary database added (BRAINSTORM-1707)

* Thu May  6 2021 Mika Heiskanen <mika.heiskanen@fmi.fi> - 21.5.6-1.fmi
- Repackaged due to NFmiAzimuthalArea ABI changes

* Wed Apr 21 2021 Anssi Reponen <anssi.reponen@fmi.fi> - 21.4.21-1.fmi
- Added two missing precipitation scenarios (SOL-12468)
- precipitation type changing from snow showers to sleet showers or vice versa

* Thu Feb 18 2021 Mika Heiskanen <mika.heiskanen@fmi.fi> - 21.2.18-1.fmi
- Repackaged due to NFmiArea ABI changes

* Tue Feb 16 2021 Andris Pavēnis <andris.pavenis@fmi.fi> - 21.2.16-1.fmi
- Repackaged due to newbase ABI changes

* Mon Feb 15 2021 Mika Heiskanen <mika.heiskanen@fmi.fi> - 21.2.15-1.fmi
- Repackaged due to newbase ABI changes

* Tue Feb  9 2021 Mika Heiskanen <mika.heiskanen@fmi.fi> - 21.2.9-1.fmi
- Fixed potential nullptr dereference

* Thu Jan 14 2021 Mika Heiskanen <mika.heiskanen@fmi.fi> - 21.1.14-1.fmi
- Repackaged smartmet to resolve debuginfo issues

* Tue Dec 15 2020 Mika Heiskanen <mika.heiskanen@fmi.fi> - 20.12.15-1.fmi
- Upgrade to pgdg12

* Fri Dec  4 2020 Mika Heiskanen <mika.heiskanen@fmi.fi> - 20.12.4-1.fmi
- Improved logging of area names and coordinates

* Wed Oct  7 2020 Andris Pavenis <andris.pavenis@fmi.fi> - 20.10.7-1.fmi
- Build update: use makefile.inc from smartmet-library-macgyver
- Link libsmartmet_textgen.so with libboost_locale and mysqlpp
- Fail if unresolved references found in libsmartmet_textgen.so

* Thu Aug 27 2020 Mika Heiskanen <mika.heiskanen@fmi.fi> - 20.8.27-1.fmi
- NFmiGrid API changed

* Wed Aug 26 2020 Mika Heiskanen <mika.heiskanen@fmi.fi> - 20.8.26-1.fmi
- Repackaged due to NFmiGrid API changes

* Fri Aug 21 2020 Mika Heiskanen <mika.heiskanen@fmi.fi> - 20.8.21-1.fmi
- Upgrade to fmt 6.2

* Fri Jul 31 2020 Mika Heiskanen <mika.heiskanen@fmi.fi> - 20.7.31-1.fmi
- Repackaged due to libpqxx upgrade

* Wed Jul  1 2020 Mika Heiskanen <mika.heiskanen@fmi.fi> - 20.7.1-1.fmi
- Repackaged

* Sun Apr 26 2020 Mika Heiskanen <mika.heiskanen@fmi.fi> - 20.4.26-1.fmi
- Repackaged

* Sat Apr 18 2020 Mika Heiskanen <mika.heiskanen@fmi.fi> - 20.4.18-1.fmi
- Upgrade to Boost 1.69

* Thu Mar 26 2020 Mika Heiskanen <mika.heiskanen@fmi.fi> - 20.3.26-1.fmi
- Repackaged due to NFmiArea API changes

* Thu Feb 27 2020 Anssi Reponen <anssi.reponen@fmi.fi> - 20.2.27-1.fmi
- If GustSpeed value is missing, use WindSpeed maximum value (BRAINSTORM-1776)

* Wed Feb 12 2020 Anssi Reponen <anssi.reponen@fmi.fi> - 20.2.12-1.fmi
- Freezing drizzle must be reported if it exists in querydata (BRAINSTORM-1754)

* Thu Feb  6 2020 Mika Heiskanen <mika.heiskanen@fmi.fi> - 20.2.6-1.fmi
- NFmiPoint Z-coordinate was removed from the ABI

* Wed Dec  4 2019 Mika Heiskanen <mika.heiskanen@fmi.fi> - 19.12.4-1.fmi
- Use -fno-omit-frame-pointer for a better profiling and debugging experience                                                                                           

* Tue Dec 3 2019 Anssi Reponen <anssi.reponen@fmi.fi> - 19.12.3-1.fmi
- Checking the parameters for missing value (BRAINSORM-1727)

* Wed Nov 20 2019 Mika Heiskanen <mika.heiskanen@fmi.fi> - 19.11.20-1.fmi
- Repackaged due to newbase API changes

* Thu Oct 31 2019 Mika Heiskanen <mika.heiskanen@fmi.fi> - 19.10.31-1.fmi
- Rebuilt due to newbase API/ABI changes

* Wed Oct 9 2019 Anssi Reponen <anssi.reponen@fmi.fi> - 19.10.9-1.fmi
- Corrections in swedish translation, both in database and in the code (BRAINSTORM-1692)

* Thu Sep 26 2019 Mika Heiskanen <mika.heiskanen@fmi.fi> - 19.9.26-1.fmi
- Avoid 'using namespace boost' to avoid lookup issues
- Added support for GDAL 2
- Added ASAN and TSAN builds

* Mon Sep  2 2019 Mika Heiskanen <mika.heiskanen@fmi.fi> - 19.9.2-1.fmi
- Fixed geofind API not to return references

* Mon Oct  1 2018 Mika Heiskanen <mika.heiskanen@fmi.fi> - 18.10.1-1.fmi
- Added option -g to get a proper debuginfo package

* Sun Sep 16 2018 Mika Heiskanen <mika.heiskanen@fmi.fi> - 18.9.16-1.fmi
- Repackaged since calculator library API changed

* Thu Sep 13 2018 Mika Heiskanen <mika.heiskanen@fmi.fi> - 18.9.13-1.fmi
- Made MessageLogger thread specific
- Added MessageLogger ability to log to memory via stringstreams

* Wed Aug  1 2018 Mika Heiskanen <mika.heiskanen@fmi.fi> - 18.8.1-1.fmi
- Use C++11 for-loops instead of BOOST_FOREACH

* Wed Jul 25 2018 Mika Heiskanen <mika.heiskanen@fmi.fi> - 18.7.25-1.fmi
- Prefer nullptr over NULL

* Mon Jul 23 2018 Anssi Reponen <anssi.reponen@fmi.fi> - 18.7.23-2.fmi
- Removed obsolete and erroneous code (BRAINSTORM-1251)

* Mon Jul 23 2018 Mika Heiskanen <mika.heiskanen@fmi.fi> - 18.7.23-1.fmi
- Removed superfluous destructors
- Added checks against nullptr
- Prefer C++11 lround over old style casting

* Wed May  2 2018 Mika Heiskanen <mika.heiskanen@fmi.fi> - 18.5.2-1.fmi
- Recpackaged since newbase NFmiEnumConverter ABI changed

* Sat Apr  7 2018 Mika Heiskanen <mika.heiskanen@fmi.fi> - 18.4.7-1.fmi
- Upgrade to boost 1.66

* Wed Jan 17 2018 Anssi Reponen <anssi.reponen@fmi.fi> - 18.1.17-1.fmi
- Fixed period handling for seasons: SOL-6065

* Tue Jan 9 2018 Anssi Reponen <anssi.reponen@fmi.fi> - 18.1.9-1.fmi
- Fixed time phrase bug: use 'huomenna' phrase when referring to second day (SOL-6128)

* Tue Nov 21 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.11.21-1.fmi
- Fixed wind direction handling bug: ignore temporal direction change

* Tue Oct 24 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.10.24-1.fmi
- Fixed reporting of wind direction change in the end of forecast period
- Fixed reporting of wind speed interval when wind speed is decreasing, but in the end increases a bit but not enough to be reported
- Improved reporting of wind speed interval when there is only small change

* Mon Oct 9 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.10.9-1.fmi
- Reporting wind direction changes when wind speed speed doesn't change during the whole forecast period

* Tue Sep 12 2017 Mika Heiskanen <mika.heiskanen@fmi.fi> - 17.9.12-1.fmi
- Recompiled since replacing auto_ptr with unique_ptr changed the ABI

* Thu Aug 31 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.8.31-1.fmi
- fixed bugs in wind_forecast-story:
- fixed handling of wind speed change periods (there must be at least one period to report)
- fixed handling of wind speed intervals (dont report several intervals in the same part of the day)
- fixed handling wind direction change periods (deleted short period was reported)
- code cleaned

* Tue Aug 29 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.8.29-1.fmi
- fixed bug in reporting increasing/decreasing wind speed (wind speed change in the end of forecast period)

* Mon Aug 28 2017 Mika Heiskanen <mika.heiskanen@fmi.fi> - 17.8.28-1.fmi
- Upgrade to boost 1.65

* Tue Aug 22 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.8.22-1.fmi
- fixed reporting of wind direction when wind speed doesn't change 
- fixed logic how right time phrase is decided: strict period borders are not used, but coverage is inspected instead (at least 80% must be inside the phrase period)
- dont report bad visibility when precipitation form is water
- fixed reporting of similar wind speed intervas in successive sentences
- fixed handling of varying wind (don't report strengthening wind when direction is varying)
- fixed missing rain in visibility forecast

* Wed Jun 14 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.6.14-1.fmi
- bad visibility ('huono näkyvyys') logic added
- new configuration parameter 'short_text_mode' added for forecast_at_sea-story
in order to enable shorter texts in press-producs: if short_text_mode is true, 
'huono näkyvyys', 'enimmäkseen hyvä näkyvyys' and 'muuten hyvä näkyvyys' phrases are not reported
- 'vähän'-word not used with weakening wind
- tautology bug fixed: report only one varying wind period even if there is a short 
period of directed wind in between

* Thu Jun 1 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.6.1-1.fmi
- fog forecast fixed and adapted to visibility forecast

* Wed May 31 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.5.31-1.fmi
- fixed handling of long continuous precipitation periods

* Wed May 24 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.5.24-1.fmi
- wind forecast fix: handling of events on the same part of the day corrected

* Tue May 23 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.5.23-1.fmi
- temperature anomaly story fixed: repeated sentence removed
- wind forecast fixed: report wind speed even it is weak during whole forecast period 
- precipitation forecast fixed: added missing check of type of precipitation when sentence is selected
- weather forecast at sea fixed: whole forecast period need not to be reported if there is no non-weak precipitation

* Thu May 18 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.5.18-2.fmi
- fixed wind speed reporting in first sentence

* Thu May 18 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.5.18-1.fmi
- time phrase handling corrected

* Tue May 16 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.5.16-1.fmi
- new story weather_forecast_at_sea added, fixed wind_overview, weather_forecast bugs:
- new weather forecast story 'weather_forecast_at_sea' reports precipitation, thunder, fog and visibility at sea
- sea breeze: If wind is not weak (> 5m/s) but it is varying (deviation > 45 degrees), we dont report wind direction, for example NOT 'Kohtalaista suunnaltaan vaihtelevaa tuulta', but 'Kohtalaista tuulta'
- Use wew configuration parameters for thuder forecast (default values below) instead of hard coded values:
  summertime::thunder::normal_extent_min = 5
  summertime::thunder::normal_extent_max = 30
  wintertime::thunder::normal_extent_min = 10
  wintertime::thunder::normal_extent_max = 30
  thunder::small_probability_min = 10
  thunder::small_probability_max = 20
  thunder::normal_probability_min = 30
  thunder::normal_probability_max = 50
- fixed wind_overview bugs for example:
  - tautology in time phrases in successive sentences
  - when wind weakens/strenghtens, report maximum two wind speed interval instead of three

* Mon Apr 24 2017 Mika Heiskanen <mika.heiskanen@fmi.fi> - 17.4.24-1.fmi
- Fixed to use C++1 compiler options
- Added necessary override declarations

* Thu Apr 20 2017  Anssi Reponen <anssi.reponen@fmi.fi> - 17.4.20-1.fmi
- Temperature anomaly story corrected: basic data types not passed by reference

* Tue Apr 11 2017 Teemu Sirviö <teemu.sirvio@fmi.fi> - 17.4.11-1.fmi
- Fixed casting of strings in error messages

* Tue Mar 14 2017 Mika Heiskanen <mika.heiskanen@fmi.fi> - 17.3.14-1.fmi
- Fixed to compile on Windows

* Tue Feb 21 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.2.21-1.fmi
- 'Vähän' word is not used with weakening wind
- Don't repeat 'vomistuvaa/heikkenevää'-phrase when reporting direction change during strenghtening/weakening wind
- Missing wind direction distribution data added
* Thu Feb 16 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.2.16-1.fmi
- Corrected wrong order (in time) of sentences in wind story
* Fri Feb 10 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.2.10-1.fmi
- Additional rule added in deduction of temperature interval (max36hours-story): If minimum temperature is less than -20 degrees and diffrece between minimum and maximum temperature is more than 10 degrees, then the whole interval is shown as such, e.g -6...-23
- Old wind story correction (daily_ranges-story) : Check if any of the sentence elements are empty before constructing the sentence (example of bug: Tänään, huomenna heikkoa luoteenpuoleista tuulta)
- Wind story corrections:
- Catching the case of slowly (but not continuously) strenghtening wind in the middle of the forecast period (ref: B5 20170201 15:00)
- If there is three successive periods with 'alkaen'-phrase, dont use 'alkaen phrase on the second period even if it is longer than 6h (e.g. Aamusta alkaen etelätuulta 5-10m/s, iltapäivällä lounaan puoleista tuulta, illasta alkaen länsituulta) 
- 'Vomistuvaa'-phrase is not used when wind is varying.
- 'ylimmillään'-phrase is not used when wind is weakening 
- When reporting weakening/strenghtening wind speed intervals, the gap between reporting times must be at least three hours (e.g. aluksi 3...5m/s, iltapäivällä 8..13m/s, illasta alkaen 15..19m/s)
- Code cleaned and refactored 

* Fri Jan 27 2017 Mika Heiskanen <mika.heiskanen@fmi.fi> - 17.1.27-1.fmi
- Recompiled due to NFmiQueryData object size change

* Thu Jan 12 2017 Anssi Reponen <anssi.reponen@fmi.fi> - 17.1.12-1.fmi
- Splitted calculator code into a separate smartmet-library-calculator module
- Wind story corrections:
- Successive strengthening or weakening periods are reported in one sentence
- If there are two successive strengthening or weakening period, but a
long (> 6h) period in between, when wind speed doesn't change, then for
the latter strengthening/weakening period we start using edelleen-phrase ('wind continues to strenghten/weaken')

* Wed Jan  4 2017 Mika Heiskanen <mika.heiskanen@fmi.fi> - 17.1.4-1.fmi
- Switched to FMI open source naming conventions

* Wed Sep 14 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.9.14-1.fmi
- cardinal direction and 'puoleinen'-expresson with same cardinal direction can not be successively (e.g. etelätuulta-etelänpuoleista tuulta), but we have to use 'välistä'-expression in the latter (eg. etelätuulta-etelän ja kaakon välistä tuulta)
- calculation of wind speed lower and upper limit corrected (rounding)
- calculated wind in the graph corrected
- log writing added
- version string added
- code cleaned
- regression tests corrected

* Thu Sep  8 2016 Mika Heiskanen <mika.heiskanen@fmi.fi> - 16.9.8-1.fmi
- Changed not to use C++11 features to enable compiling on RHEL6

* Thu Aug 4 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.8.4-1.fmi
- Wind story correction:
- 'Aamuyöllä-ja aamulla'-phrase replaced with 'Aamuyöllä'
- Reporting wind direction and wind speed change together when they happen close to each other (on the same part of the day)

* Wed Aug 3 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.8.3-1.fmi
- Temperature anomaly bug fix for summertime: Afternoon maximum (before mean was used) temperature is compared to fractile maximum temperatue.
- More log writing added

* Tue Jun 14 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.6.14-1.fmi
- Wind story correction:
- Reporting wind speed change and wind direction change together when they happen at the same part of the day

* Fri Jun 10 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.6.10-1.fmi
- Wind story correction:
- Reporting together two weakening/stregthening periods, when there is relatively short period (< 6h) of unchanged wind between them

* Thu Jun 9 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.6.9-2.fmi
- Wind story correction:
- Parameter 'wind_speed_warning_threshold' value read from configuration file (hardcoded value used before)

* Thu Jun 9 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.6.9-1.fmi
- Wind story correction:
- Improved algorithm to detect wind speed changes when wind is weak

* Wed Jun 8 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.6.8-1.fmi
- Wind story corrections, improvements:
- If speed changes rapidly on the same part of the day, report the latest speed 
- Algorithm to detect wind speed changes improved: some periods that before were reported to have unchanged wind speed is now split to two and and latter is reported to have strengthening or weakening wind
- Algorithm to determine wind speed interval modified: new configuration parameter 'wind_speed_warning_threshold' added, if top wind value is smaller than 'wind_speed_warning_threshold', interval size is 4 and upper limit is taken from maximum value of mean mean wind on the period
- Code cleaned

* Mon Jun 6 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.6.6-1.fmi
- Frost is not reported, if there is any rain

* Fri Jun 3 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.6.3-1.fmi
- Wind Story correction:
- Short (< 4h) varying wind period in the beginning is now reported

* Thu Jun 2 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.6.2-1.fmi
- Spelling of wind direction phrase corrected
- If reporting time of wind speed change and direction change is near each other (max 2 hurs), report them at once
- Short varying wind period is not reported if it is not the last direction change
- Weekday name reported when day changes if forecast period is longer than 6 hours
- Code cleaned, more log writing added

* Mon May 30 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.5.30-1.fmi
- Wind story corrections:
- Wind speed calculaton when determining if wind speed has changed enough to be reported

* Fri May 27 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.5.27-1.fmi
- Wind story correction:
- If wind is weakening and direction changes to varying, report wind speed interval for the rest of the period, not at the end of weakening period
- Report wind direction in the beginning even if it changes to varying very soon

* Thu May 26 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.5.26-1.fmi
- Wind Story corrections:
- Corrected time phrase when wind speed and direction change at the same time
- Code cleaned, comments added

* Tue May 24 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.5.24-1.fmi
- WindStory corrections:
- Weekday error corrected
- Short wind direction period in the beginning of the story is reported

* Mon May 23 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.5.23-1.fmi
- Wind story corrections:
- Tautology removed in direction change phrases
- When wind direction changes many times during wind speed change period, report only last direction

* Fri May 20 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.5.20-2.fmi
- Wind story corrections:
- Dont use speed change phrases with varying wind

* Fri May 20 2016 Mika Heiskanen <mika.heiskanen@fmi.fi> - 16.5.20-1.fmi
- Wind story corrections

* Fri May 20 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.5.20-1.fmi
- Wind story corrections:
- Wind speed interval is not reported if wind speed changes during short time 
in the end of forecast period
- Handling of steady period (no significant speed/direction changes) in the end corrected
- Code cleaned

* Thu May 19 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.5.19-1.fmi
- Wind story corrections:
- Handling situation where wind weakens/strenghtens during long time, but there are short steady periods between
- Corrected bug in timing of reporting the wind speed and direction changes when they occur at the same time or close to each other
- Missing time phrase before wind speed interval corrected
- More log writing added

* Thu May 12 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.5.12-1.fmi
- Wind story corrections: corrected error in weak wind period deduction, time phrase placement
- More log writing

* Wed May 11 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.5.11-1.fmi
- Correction in timing of wind direction changes

* Tue May 10 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.5.10-1.fmi
- Corrections in period handling, time phrases

* Wed May 04 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.5.4-1.fmi
- Handling of weak wind period corrected
- More log writing added
- Code cleaned

* Tue May 03 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.5.3-1.fmi
- Wind forecast bug corrections and improvements:
- Handling of 'wind_calc_top_share_weak' parameter corrected
- Handling of wind speed changes corrected
- Code cleaned

* Thu Apr 28 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.4.28-1.fmi
- Wind forecast code simplified and cleaned: speed and direction changes are now processed more separately.
- Wind direction is now determined by most common direction (moodi) in all cases (earlier just for varying wind) 
- New configuration parameter 'wind_calc_top_share_weak' added, in order to be able to give 
different weight to top wind based on top wind speed
- Time phrase handling modified, for example: Iltayö ja keskiyö / Keskiyö ja aamuyö -> Yö
- wind_speed_top_coverage (default value 98.0): This parameter tells how many percent the reported top wind speed 
must cover of the total area. For example if top wind on the area is 11 m/s, but it is predicted only on 1.9 % of 
total area, the reported top wind is 10 m/s. 
- wind_direction_min_speed (oletusarvo 6.5): This is limiting value of wind speed for wind direction when standard 
deviation of wind direction is big (> 45.0). If standard deviation of wind direction is big and top wind speed is 
smaller or equal than 'wind_direction_min_speed' wind direction is reportedf as varying.
- wind_speed_top_coverage (default value 98.0): This parameter tells how many percent the reported 
top wind speed must cover of the total area.
For example if top wind on the area is 11 m/s, but it is predicted only on 1.9 % of total area, the reported top wind is 10 m/s. 
- wind_direction_min_speed (oletusarvo 6.5): This is limiting value of wind speed for wind direction when 
standard deviation of wind direction is big (> 45.0). 
If standard deviation of wind direction is big and top wind speed is smaller or equal 
than 'wind_direction_min_speed' wind direction is reported as varying.

* Mon Mar 21 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.3.21-1.fmi
- No minus('-') sign with sub-zero temperatures when 'pakkanen'-phrase is used: 'Pakkasta vajaat -5 astetta' -> 'Pakkasta vajaat 5 astetta'
- 'Vajaat nolla astetta'-phrase corrected to form 'Vähän nollan alapuolella'
- new phrases to database ('vähän nollan alapuolella')
- Highcharts graphs (in wind_overview story) improved for better readibility
- new configuration parameters:
- code cleaned and refactored

* Wed Mar 02 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.3.2-1.fmi
- Optional data tables of wind direction distribution and wind speed distribution improved.
- Data smoothening algorithm modified and default values for related configuration parameters changed
- New confoguration parameter 'wind_calc_top_share' added, this parameter is used when calculating generic wind speed values

* Tue Feb 16 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.2.16-1.fmi
- One new phrase added to database
- Word 'voimakas' not used any more in wind-phrases
- Last time-pharse in 'Iltaan asti' -forecast can not be 'illalla' but 'iltapäivällä'
- Last time-pharse in 'Aamuun asti' -forecast can not be 'aamulla' but 'aamuyöllä'
- Tautology of time-phrases removed
- New configuration parameters added: 
  If qdtext::append_windspeed_distribution is true a table representing windspeed distribution 
  on area during forecast period is appended to html-document.
  If qdtext::append_winddirection_distribution is true a table representing winddirection distribution 
  on area during forecast period is appended to html-document

* Sat Jan 23 2016 Mika Heiskanen <mika.heiskanen@fmi.fi> - 16.1.23-1.fmi
- Fmi::TimeZoneFactory API change

* Wed Jan 20 2016 Anssi Reponen <anssi.reponen@fmi.fi> - 16.1.20-1.fmi
- Handling of last hour of forecast period corrected. 
- Calculaton of wind speed corrected: same functions and precision used everywhere.
- If 'qdtext::append_graph' parameter is true a graph (highcharts) is appended to the HTML wind story
- If 'qdtext::append_rawdata' parameter is true a table is appended to the HTML wind story

* Sun Jan 17 2016 Mika Heiskanen <mika.heiskanen@fmi.fi> - 16.1.17-1.fmi
- newbase API changed

* Thu Nov 12 2015 Mika Heiskanen <mika.heiskanen@fmi.fi> - 15.11.12-1.fmi
- Recompiled to handle the new faster newbase time constructors

* Fri Sep 18 2015 Anssi Reponen <anssi reponen@fmi.fi> - 15.9.18-1.fmi
- New phrases (keskipaivasta/keskipaivaan) added. If 'switchhour' is 0 it is ignored.

* Wed Aug 26 2015 Mika Heiskanen <mika.heiskanen@fmi.fi> - 15.8.26-1.fmi
- Recompiled with latest newbase with faster parameter changing

* Wed Apr 15 2015 Mika Heiskanen <mika.heiskanen@fmi.fi> - 15.4.15-1.fmi
- newbase API changed

* Thu Apr  9 2015 Mika Heiskanen <mika.heiskanen@fmi.fi> - 15.4.9-1.fmi
- newbase API changed

* Mon Mar 30 2015  <mheiskan@centos7.fmi.fi> - 15.3.30-1.fmi
- Use dynamic linking for smartmet libraries

* Fri Oct  3 2014 Mika Heiskanen <mika.heiskanen@fmi.fi> - 14.10.3-1.fmi
- textgen::coordinates setting now has a default value

* Fri May 23 2014 Tuomo Lauri <tuomo.lauri@fmi.fi> - 14.5.23-1.fmi
- Fixed raw text inclusions
- Text-stories can now begin with any 'text*' - identifier

* Fri Apr 25 2014 Mika Heiskanen <mika.heiskanen@fmi.fi> - 14.4.25-1.fmi
- Wind-related phrases modified
- Redundant phrases removed.
- 'Voimakas tuuli heikkenee'-phrase used when maximum wind is first greater than 17.5 m/s and then weakens.

* Tue Dec 17 2013 Mika Heiskanen <mika.heiskanen@fmi.fi> - 13.12.17-2.fmi
- Fixed to calculate aggregates correctly for specific coordinates

* Tue Dec 17 2013 Mika Heiskanen <mika.heiskanen@fmi.fi> - 13.12.17-1.fmi
- Updated to latest newbase

* Mon Oct  7 2013 Mika Heiskanen <mika.heiskanen@fmi.fi> - 13.10.7-1.fmi
- New UTF-8 beta release

* Mon Jun  3 2013 Mika Heiskanen <mika.heiskanen@fmi.fi> - 13.6.3-2.fmi
- Compiled with -fPIC

* Mon Jun  3 2013 Mika Heiskanen <mika.heiskanen@fmi.fi> - 13.6.3-1.fmi
- First UTF-8 release

* Wed Nov 14 2012 Mika Heiskanen <mika.heiskanen@fmi.fi> - 12.11.14-1.fmi
- Improved weather stories
- Updates required for making a BrainStorm plugin

* Tue Aug 28 2012 Mika Heiskanen <mika.heiskanen@fmi.fi> - 12.8.28-1.el6.fmi
- Querydata input files are now memory mapped for speed

* Mon Aug 27 2012 Mika Heiskanen <mika.heiskanen@fmi.fi> - 12.8.27-1.el6.fmi
- Added 'date' story
- Added PostGIS support
- Added CSS text formatter
- Output for several products can now be directed to the same file
- Output now goes by default to standard output
- Output can be directed to standard output using - as the file name

* Fri Jul  6 2012 Mika Heiskanen <mika.heiskanen@fmi.fi> - 12.7.6-2.el6.fmi
- Fixed cppcheck issues

* Fri Jul  6 2012 Mika Heiskanen <mika.heiskanen@fmi.fi> - 12.7.6-1.el6.fmi
- Fixed namespace pollution issues

* Thu Jul  5 2012 Mika Heiskanen <mika.heiskanen@fmi.fi> - 12.7.5-1.el6.fmi
- Migration to boost 1.50
- Latest updates from Anssi Reponen

* Wed Apr  4 2012 mheiskan <mika.heiskanen@fmi.fi> - 12.4.4-1.el6.fmi
- Removed debugging logging from wind_overview

* Thu Mar 29 2012 mheiskan <mika.heiskanen@fmi.fi> - 12.3.29-1.el6.fmi
- Improved wave story now handles separately cases where range low value is zero
- Added text-story

* Wed Mar 28 2012 mheiskan <mika.heiskanen@fmi.fi> - 12.3.28-1.el6.fmi
- Removed debugging logging from wind_overview
- Fixed UTF-8 capitalization of sentences
- Fixed UTF-8 capitalization of location names
- Added story wave_range

* Tue Mar 27 2012 mheiskan <mika.heiskanen@fmi.fi> - 12.3.27-1.el6.fmi
- Improvements to wind_overview
- Improvements to temperature_max36hours
- Improvements to weather_forecast

* Fri Mar  2 2012 mheiskan <mika.heiskanen@fmi.fi> - 12.3.2-1.el6.fmi
- DebugTextFormatter now separates things with newlines

* Thu Mar  1 2012 mheiskan <mika.heiskanen@fmi.fi> - 12.3.1-3.el6.fmi
- Fixed a typo in the keyword for wind turning to the east

* Thu Mar  1 2012 mheiskan <mika.heiskanen@fmi.fi> - 12.3.1-2.el6.fmi
- Fixed the degree sign to the correct UTF-8 value

* Thu Mar  1 2012 mheiskan <mika.heiskanen@fmi.fi> - 12.3.1-1.el6.fmi
- Improvements to temperature stories
- Improvements to weather stories
- Major improvements to wind stories

* Thu Dec 15 2011 mheiskan <mika.heiskanen@fmi.fi> - 11.12.15-3.el6.fmi
- Fixed temperature clamping to work in all situations

* Thu Dec 15 2011 mheiskan <mika.heiskanen@fmi.fi> - 11.12.15-2.el6.fmi
- Fixed temperature interval logic

* Thu Dec 15 2011 mheiskan <mika.heiskanen@fmi.fi> - 11.12.15-1.el6.fmi
- Latest UTF-8 version

* Thu Nov  3 2011 mheiskan <mika.heiskanen@fmi.fi> - 11.11.3-1.el6.fmi
- Fixed 0 and 1 degree phrases

* Tue Nov  1 2011 mheiskan <mika.heiskanen@fmi.fi> - 11.11.1-1.el6.fmi
- Fine tuning of algorithms. Do not require knowledge of growth season.

* Mon Oct 31 2011 mheiskan <mika.heiskanen@fmi.fi> - 11.10.31-1.el6.fmi
- A large number of new improved algorithms

* Tue Jul 13 2010 mheiskan <mika.heiskanen@fmi.fi> - 10.7.13-1.el5.fmi
- Removed excessive use of shared_ptr which caused segfaults, -O2 is back

* Mon Jul 12 2010 mheiskan <mika.heiskanen@fmi.fi> - 10.7.12-1.el5.fmi
- Compiled without optimization to prevent segmentation faults

* Mon Jul  5 2010 mheiskan <mika.heiskanen@fmi.fi> - 10.7.5-1.el5.fmi
- Upgraded to newbase 10.7.5
- New temperature and weather stories by Anssi Reponen

* Thu May 20 2010 mheiskan <mika.heiskanen@fmi.fi> - 10.5.20-1.el5.fmi
- temperature_nightlymin no longer throws if there are 0 nights

* Wed Mar 17 2010 mheiskan <mika.heiskanen@fmi.fi> - 10.3.17-1.el5.fmi
- Added ListedPeriodGenerator

* Mon Mar 15 2010 mheiskan <mika.heiskanen@fmi.fi> - 10.3.15-1.el5.fmi
- g++ caused memory leaks when shared_ptr was used

* Thu Mar 11 2010 mheiskan <mika.heiskanen@fmi.fi> - 10.3.11-1.el5.fmi
- Added PrecipitationRate

* Fri Jan 15 2010 mheiskan <mika.heiskanen@fmi.fi> - 10.1.15-1.el5.fmi
- Upgrade to boost 1.41

* Tue May 12 2009 mheiskan <mika.heiskanen@fmi.fi> - 9.5.12-1.el5.fmi
- Updated weather_overview story

* Tue Apr 21 2009 mheiskan <mika.heiskanen@fmi.fi> - 9.4.21-1.el5.fmi
- Build single- and multithreaded versions

* Mon Apr  6 2009 mheiskan <mika.heiskanen@fmi.fi> - 9.4.6-1.el5.fmi
- Recompile due to WIN32 and NFmiSaveBase removal

* Mon Mar 16 2009 mheiskan <mika.heiskanen@fmi.fi> - 9.3.16-1.el5.fmi
- Added maximum wind parameter

* Mon Sep 29 2008 mheiskan <mika.heiskanen@fmi.fi> - 8.9.29-1.el5.fmi
- Newbase header change forced rebuild

* Mon Sep 22 2008 mheiskan <mika.heiskanen@fmi.fi> - 8.9.22-1.el5.fmi
- Compiled with static boost 1.36

* Mon Sep 15 2008 mheiskan <mika.heiskanen@fmi.fi> - 8.9.15-1.el5.fmi
- Compiled with newbase 8.9.15-1

* Tue Jul 15 2008 mheiskan <mika.heiskanen@fmi.fi> - 8.7.15-1.el5.fmi
- Compiled with newbase 8.7.15-1

* Wed Mar 12 2008 mheiskan <mika.heiskanen@fmi.fi> - 8.3.12-1.el5.fmi
- Fixed a memory leak in forest fire warning reader

* Tue Mar 11 2008 mheiskan <mika.heiskanen@fmi.fi> - 8.3.11-1.el5.fmi
- Linked with newbase 8.3.11-1 with wind interpolation fixes

* Wed Jan 30 2008 mheiskan <mika.heiskanen@fmi.fi> - 8.1.30-1.el5.fmi
- Linked with newbase 8.1.25-3

* Thu Dec 27 2007 mheiskan <mika.heiskanen@fmi.fi> - 1.0.7-1.el5.fmi
- Linked with bugfixed newbase 1.0.7-1

* Fri Nov 30 2007 mheiskan <mika.heiskanen@fmi.fi> - 1.0.6-1.el5.fmi
- Linked with bugfixed newbase 1.0.5-1

* Fri Nov 23 2007 mheiskan <mika.heiskanen@fmi.fi> - 1.0.5-1.el5.fmi
- IntegerRange behaviour changed based on YLE:s request

* Mon Nov 19 2007 mheiskan <mika.heiskanen@fmi.fi> - 1.0.4-1.el5.fmi
- Linked with newbase 1.0.4-1

* Thu Nov 15 2007 mheiskan <mika.heiskanen@fmi.fi> - 1.0.3-1.el5.fmi
- Linked with newbase 1.0.3-1

* Thu Oct 18 2007 mheiskan <mika.heiskanen@fmi.fi> - 1.0.2-1.el5.fmi
- NFmiStaticTime::EpochTime from newbase into use
- Fixed regression test compilation system
- Newbase includes are now explicit

* Mon Sep 24 2007 mheiskan <mika.heiskanen@fmi.fi> - 1.0.1-4.el5.fmi
- Fixed "make depend".

* Fri Sep 14 2007 mheiskan <mika.heiskanen@fmi.fi> - 1.0.1-3.el5.fmi
- Added "make tag" feature.

* Thu Sep 13 2007 mheiskan <mika.heiskanen@fmi.fi> - 1.0.1-2.el5.fmi
- Improved make system.

* Thu Jun  7 2007 tervo <tervo@xodin.weatherproof.fi> - 
- Initial build.
