#include <array>
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "dg_test.hpp"

struct CronTab;
CronTab *sched_create();
int sched_append(CronTab *Cron, PCStr(cronspec));
time_t sched_eval(CronTab *Cron, time_t now, iFUNCP callback, void *arg);
time_t toclockLocal(int y, int m, int d, int H, int M, int S);

int loadAuthMan(FILE *in);
int dumpAuthMan(FILE *out);
int clearAuthMan();

namespace {

std::vector<std::string> actions;

/// Keeps the schedulers reachable, they have no destructor.
std::array<CronTab *, 16> crons;
size_t cronCount = 0;

int recordAction(void *, PCStr(action), long, int) {
	actions.push_back(action);
	return 0;
}

class SchedAfter : public ::testing::TestWithParam<int> {};

} // namespace

TEST_P(SchedAfter, RunsDailyAction) {
	const time_t noon = toclockLocal(GetParam() - 1900, 6, 1, 12, 0, 0);
	const time_t three = toclockLocal(GetParam() - 1900, 6, 2, 3, 0, 0);
	const auto callback = iFUNCP(recordAction);
	actions.clear();

	ASSERT_LT(cronCount, crons.size());
	CronTab *cron = crons[cronCount++] = sched_create();
	ASSERT_EQ(0, sched_append(cron, "0 3 * * * -expire 3"));
	EXPECT_EQ(three, sched_eval(cron, noon, callback, nullptr));
	EXPECT_TRUE(actions.empty());
	EXPECT_EQ(three + 24 * 60 * 60, sched_eval(cron, three, callback, nullptr));
	EXPECT_EQ(std::vector<std::string>{"-expire 3"}, actions);
}

INSTANTIATE_TEST_SUITE_P(Years, SchedAfter, ::testing::Values(2026, 2029, 2040, 2107));

TEST(AuthMan, KeepsTimesAfter2038) {
	const std::string saved = "Auth-Man: 1234ABCD F4865700 1 2\r\n"
	                          "Auth-Man: 1234ABCE 101010101 1 3\r\n";
	FILE *fp = tmpfile();
	ASSERT_NE(nullptr, fp);
	fputs(saved.c_str(), fp);
	rewind(fp);
	clearAuthMan();
	loadAuthMan(fp);
	fclose(fp);

	fp = tmpfile();
	ASSERT_NE(nullptr, fp);
	dumpAuthMan(fp);
	rewind(fp);
	char buf[256] = {};
	const size_t len = fread(buf, 1, sizeof(buf) - 1, fp);
	fclose(fp);
	clearAuthMan();
	EXPECT_EQ(saved, std::string(buf, len));
}
