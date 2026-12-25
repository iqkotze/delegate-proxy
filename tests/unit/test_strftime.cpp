#include "dg_test.hpp"
#include <ctime>
#include <type_traits>
#include <utility>

void canon_date(PVStr(date));
int wdaytoi(PCStr(wday));
time_t Timegm(struct tm *tm);
extern int selfLocaltime;
struct tm *gmtimeX(const time_t *clock);
time_t toclockGMT(int y, int m, int d, int H, int M, int S);

namespace {
/// Sun, 06 Nov 1994 08:49:37 GMT
const int kRfc1945Example = 784111777;
}

TEST(Strftime, FormatsGmtInRfc1123Style) {
	CStr(out, 64);
	StrftimeGMT(AVStr(out), sizeof(out), "%a, %d %b %Y %H:%M:%S GMT", kRfc1945Example, 0);
	EXPECT_STREQ("Sun, 06 Nov 1994 08:49:37 GMT", out);
}

TEST(Strftime, FormatsEpoch) {
	CStr(out, 64);
	StrftimeGMT(AVStr(out), sizeof(out), "%Y-%m-%d %H:%M:%S", 0, 0);
	EXPECT_STREQ("1970-01-01 00:00:00", out);
}

TEST(Strftime, ScanHttpTimeAcceptsRfc1123) {
	EXPECT_EQ(kRfc1945Example, scanHTTPtime("Sun, 06 Nov 1994 08:49:37 GMT"));
}

TEST(Strftime, ScanHttpTimeAcceptsRfc850) {
	EXPECT_EQ(kRfc1945Example, scanHTTPtime("Sunday, 06-Nov-94 08:49:37 GMT"));
}

TEST(Strftime, ScanHttpTimeAcceptsAnsiC) {
	EXPECT_EQ(kRfc1945Example, scanHTTPtime("Sun Nov  6 08:49:37 1994"));
}

TEST(Strftime, ScanHttpTimeRejectsGarbage) {
	EXPECT_EQ(-1, scanHTTPtime("garbage"));
}

TEST(Strftime, ScanHttpTimeReachesLastInt32Second) {
	EXPECT_EQ(2147483647, scanHTTPtime("Tue, 19 Jan 2038 03:14:07 GMT"));
}

TEST(Strftime, ScanHttpTimeAcceptsDatesAfter2038) {
	EXPECT_EQ(4102444800LL, scanHTTPtime("Fri, 01 Jan 2100 00:00:00 GMT"));
}

TEST(Strftime, ScanHttpTimeReturnsTimeT) {
	static_assert(std::is_same_v<time_t, decltype(scanHTTPtime(""))>);
}

TEST(Strftime, ScanCompactTimestamp) {
	char stamp[] = "19941106084937";
	EXPECT_EQ(kRfc1945Example, scanYmdHMS_GMT(stamp));
}

TEST(Strftime, ScanCompactTimestampKeepsConstInput) {
	EXPECT_EQ(kRfc1945Example, scanYmdHMS_GMT("19941106084937"));
}

TEST(Strftime, ScanCompactTimestampAcceptsDatesAfter2038) {
	EXPECT_EQ(4102444800LL, scanYmdHMS_GMT("21000101000000"));
}

TEST(Strftime, ScanCompactTimestampRejectsShortInput) {
	EXPECT_EQ(-1, scanYmdHMS_GMT("1994110608"));
}

TEST(Strftime, ParsesDateAndTimeWithZone) {
	char stamp[] = "19941106 084937 GMT";
	EXPECT_EQ(kRfc1945Example, YMD_HMS_toi(stamp));
}

TEST(Strftime, WeekdayNamesStartAtSunday) {
	EXPECT_EQ(0, wdaytoi("Sun"));
	EXPECT_EQ(6, wdaytoi("Sat"));
}

TEST(Strftime, CanonDateKeepsCanonicalForm) {
	CStr(d, 64);
	strcpy(d, "Sun, 06 Nov 1994 08:49:37 GMT");
	canon_date(AVStr(d));
	EXPECT_STREQ("Sun, 06 Nov 1994 08:49:37 GMT", d);
}

TEST(Strftime, TimegmMatchesLibcOnEveryDay) {
	// 1902-01-01 to 2500-01-01, covers the leap rules of 2000, 2100 and 2400
	for (time_t clock = -2145916800; clock < 16725225600; clock += 86400) {
		tm t = {};
		gmtime_r(&clock, &t);
		ASSERT_EQ(clock, Timegm(&t));
	}
}

TEST(Strftime, TimegmTreats2100AsCommonYear) {
	EXPECT_EQ(4107542400LL, scanHTTPtime("Mon, 01 Mar 2100 00:00:00 GMT"));
	EXPECT_EQ(951868800LL, scanHTTPtime("Wed, 01 Mar 2000 00:00:00 GMT"));
}

TEST(Strftime, TimegmNormalizesMonthAndRejectsHugeYear) {
	tm t = {};
	t.tm_year = 99;
	t.tm_mon = 12;
	t.tm_mday = 1;
	EXPECT_EQ(946684800, Timegm(&t));
	t.tm_year = 2000000000;
	EXPECT_EQ(-1, Timegm(&t));
}

/// selfLocaltime selects the lock-free conversion that signal-safe callers and threads use.
TEST(Strftime, LockFreeGmtimeMatchesLibcOnEveryDay) {
	const int saved = selfLocaltime;
	selfLocaltime = 1;
	for (time_t clock = -2145916800 + 3661; clock < 16725225600; clock += 86400) {
		tm want = {};
		gmtime_r(&clock, &want);
		const tm got = *gmtimeX(&clock);
		const bool same = want.tm_year == got.tm_year && want.tm_mon == got.tm_mon && want.tm_mday == got.tm_mday &&
			want.tm_hour == got.tm_hour && want.tm_min == got.tm_min && want.tm_sec == got.tm_sec &&
			want.tm_yday == got.tm_yday && want.tm_wday == got.tm_wday;
		EXPECT_TRUE(same) << clock << " gives " << got.tm_year + 1900 << "-" << got.tm_mon + 1 << "-" << got.tm_mday;
		if (!same) break;
	}
	selfLocaltime = saved;
}

/// New Year and the end of February of a leap year.
TEST(Strftime, LockFreeGmtimeHandlesYearAndLeapDayBoundaries) {
	const int saved = selfLocaltime;
	selfLocaltime = 1;
	const std::pair<time_t, std::string> cases[] = {
		{1735689600, "2025-01-01"}, {1709164800, "2024-02-29"}, {1709251200, "2024-03-01"}, {4102444800, "2100-01-01"}};
	for (const auto &[clock, want] : cases) {
		const tm t = *gmtimeX(&clock);
		char got[32];
		strftime(got, sizeof(got), "%Y-%m-%d", &t);
		EXPECT_EQ(want, got);
	}
	selfLocaltime = saved;
}

TEST(Strftime, CalendarFieldsToClockAfter2038) {
	EXPECT_EQ(4102444800LL, toclockGMT(200, 1, 1, 0, 0, 0));
}
