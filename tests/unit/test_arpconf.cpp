#include "dg_test.hpp"

struct DGCtx00;
extern int ARP_CACHE_SIZE;
extern int ARP_CACHE_EXPIRE;
extern const char *ARP_COMMAND;
extern const char *ARP_CACHE;
void scan_ARPCONF(DGCtx00 *ctx, const char *conf);

namespace {
/// Saves and restores the ARP settings around each test.
class Arpconf : public ::testing::Test {
protected:
	void SetUp() override {
		size_ = ARP_CACHE_SIZE;
		expire_ = ARP_CACHE_EXPIRE;
		command_ = ARP_COMMAND;
		file_ = ARP_CACHE;
	}
	void TearDown() override {
		ARP_CACHE_SIZE = size_;
		ARP_CACHE_EXPIRE = expire_;
		restore(ARP_COMMAND, command_);
		restore(ARP_CACHE, file_);
	}
	/// Frees a string set by the test and puts the original pointer back.
	static void restore(const char *&setting, const char *original) {
		if (setting != original) {
			free(const_cast<char *>(setting));
		}
		setting = original;
	}
	int size_ = 0;
	int expire_ = 0;
	const char *command_ = nullptr;
	const char *file_ = nullptr;
};
}  // namespace

TEST_F(Arpconf, CacheSizeSetsSize) {
	ARP_CACHE_SIZE = 256;
	ARP_CACHE_EXPIRE = 60;
	scan_ARPCONF(nullptr, "cache-size:512");
	EXPECT_EQ(512, ARP_CACHE_SIZE);
	EXPECT_EQ(60, ARP_CACHE_EXPIRE);
}

TEST_F(Arpconf, CacheExpireSetsExpire) {
	ARP_CACHE_SIZE = 256;
	ARP_CACHE_EXPIRE = 60;
	scan_ARPCONF(nullptr, "cache-expire:120");
	EXPECT_EQ(120, ARP_CACHE_EXPIRE);
	EXPECT_EQ(256, ARP_CACHE_SIZE);
}

TEST_F(Arpconf, CommandAndFile) {
	scan_ARPCONF(nullptr, "command:arp -n %A");
	scan_ARPCONF(nullptr, "cache-file:/run/delegate/arp");
	EXPECT_STREQ("arp -n %A", ARP_COMMAND);
	EXPECT_STREQ("/run/delegate/arp", ARP_CACHE);
}

TEST_F(Arpconf, UnknownNameIgnored) {
	ARP_CACHE_SIZE = 256;
	ARP_CACHE_EXPIRE = 60;
	scan_ARPCONF(nullptr, "bogus:1");
	EXPECT_EQ(256, ARP_CACHE_SIZE);
	EXPECT_EQ(60, ARP_CACHE_EXPIRE);
}
