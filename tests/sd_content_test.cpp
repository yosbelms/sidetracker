#include "SdPaths.h"
#include "fake_devices.h"
#include <gtest/gtest.h>

class SdContentTest : public ::testing::Test {
protected:
    ce::test::FakeFileSystem fs;
    void SetUp() override { SdPaths::resetCache(); fs.directories.insert("/System"); }
    void TearDown() override { SdPaths::resetCache(); }
    void version(const std::string& value, const char* path = "/System/version.txt") {
        fs.files[path] = std::vector<uint8_t>(value.begin(), value.end());
    }
};
TEST_F(SdContentTest, CurrentAndNewerResourcesAreAccepted) {
    version(std::to_string(SdPaths::kExpectedSdContentVersion) + "\n");
    EXPECT_TRUE(SdPaths::isSystemContentCurrent(&fs));
    version(std::to_string(SdPaths::kExpectedSdContentVersion + 1));
    EXPECT_TRUE(SdPaths::isSystemContentCurrent(&fs));
}
TEST_F(SdContentTest, MissingOldAndMalformedResourcesRequireUpdate) {
    EXPECT_FALSE(SdPaths::isSystemContentCurrent(&fs));
    version(std::to_string(SdPaths::kExpectedSdContentVersion - 1));
    EXPECT_FALSE(SdPaths::isSystemContentCurrent(&fs));
    version("not-a-version");
    EXPECT_FALSE(SdPaths::isSystemContentCurrent(&fs));
}
TEST_F(SdContentTest, HiddenSystemFolderUsesItsOwnVersion) {
    fs.directories.clear(); fs.directories.insert("/.system");
    version(std::to_string(SdPaths::kExpectedSdContentVersion), "/.system/version.txt");
    EXPECT_TRUE(SdPaths::isSystemContentCurrent(&fs));
}
TEST_F(SdContentTest, NoCardDoesNotRaiseAContentWarning) {
    fs.inserted = false;
    EXPECT_TRUE(SdPaths::isSystemContentCurrent(&fs));
    EXPECT_TRUE(SdPaths::isSystemContentCurrent(nullptr));
}
