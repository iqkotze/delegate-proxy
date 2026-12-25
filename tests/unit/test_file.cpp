#include <cstdio>
#include <ctime>
#include <string>
#include <unistd.h>

#include <gtest/gtest.h>

#include "dg_test.hpp"
#include "file.h"
#include "dglib.h"

time_t HTTP_genLastMod(PVStr(scdate), int size, FILE *cachefp, PCStr(cpath));
int File_copymod(PCStr(src), PCStr(dst));

namespace {

constexpr time_t kYear2100 = 4102444800;

class FileTime : public ::testing::Test {
protected:
	void SetUp() override {
		path = ::testing::TempDir() + "dg_file_time_" + std::to_string(getpid());
		fp = fopen(path.c_str(), "w+");
		ASSERT_NE(nullptr, fp);
		fputs("Last-Modified: Fri, 01 Jan 2100 00:00:00 GMT\r\n\r\n", fp);
		fflush(fp);
		ASSERT_EQ(0, set_utimes(path.c_str(), kYear2100 - 1, kYear2100));
	}
	void TearDown() override {
		fclose(fp);
		unlink(path.c_str());
	}
	std::string path;
	FILE *fp = nullptr;
};

} // namespace

TEST_F(FileTime, ReadsTimesAfter2038) {
	EXPECT_EQ(kYear2100, File_mtime(path.c_str()));
	EXPECT_EQ(kYear2100, file_mtime(fileno(fp)));
	EXPECT_EQ(kYear2100 - 1, file_atime(fileno(fp)));

	int size = 0;
	time_t mtime = 0, atime = 0;
	ASSERT_EQ(0, file_stat(fileno(fp), &size, &mtime, &atime));
	EXPECT_EQ(kYear2100, mtime);
	EXPECT_EQ(kYear2100 - 1, atime);
}

TEST_F(FileTime, CopiesTimesAfter2038) {
	const std::string copy = path + ".copy";
	FILE *out = fopen(copy.c_str(), "w");
	ASSERT_NE(nullptr, out);
	fclose(out);
	EXPECT_EQ(0, File_copymod(path.c_str(), copy.c_str()));
	EXPECT_EQ(kYear2100, File_mtime(copy.c_str()));
	unlink(copy.c_str());
}

TEST_F(FileTime, CacheHeaderAndFileTimeGiveSameLastModified) {
	CStr(date, 128);
	EXPECT_EQ(kYear2100, HTTP_getLastModInCache(AVStr(date), sizeof(date), fp, path.c_str()));
	EXPECT_EQ(kYear2100, HTTP_genLastMod(AVStr(date), sizeof(date), fp, path.c_str()));
	EXPECT_STREQ("Fri, 01 Jan 2100 00:00:00 GMT", date);
}
