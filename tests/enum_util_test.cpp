#include "enum_util.h"
#include <gtest/gtest.h>

enum class PublicEnum { First = -2, Last = 5 };
namespace {
enum class PrivateParam { First, Second, Last = 18 };
enum class PrivateUnsigned : unsigned char { First = 1, Last = 7 };
static_assert(enumutil::EnumMax<PrivateParam>::value == 18);
static_assert(enumutil::EnumMin<PrivateParam>::value == 0);
static_assert(enumutil::EnumValid<PrivateParam, PrivateParam::First>::value);
static_assert(!enumutil::EnumValid<PrivateParam, static_cast<PrivateParam>(17)>::value);
}
TEST(EnumUtilTest, PrivateSynthParameterEnumsHaveCorrectBounds) {
    EXPECT_EQ(enumutil::EnumMax<PrivateParam>::value, 18);
    EXPECT_EQ(enumutil::EnumMin<PrivateParam>::value, 0);
    EXPECT_EQ((enumutil::getName<PrivateParam, PrivateParam::Second>()), "Second");
}
TEST(EnumUtilTest, NamedAndUnnamedEnumValuesAreDistinguished) {
    EXPECT_TRUE((enumutil::EnumValid<PublicEnum, PublicEnum::First>::value));
    EXPECT_FALSE((enumutil::EnumValid<PublicEnum, static_cast<PublicEnum>(3)>::value));
    EXPECT_EQ(enumutil::EnumMin<PublicEnum>::value, -2);
    EXPECT_EQ(enumutil::EnumMax<PublicEnum>::value, 5);
}
TEST(EnumUtilTest, PrivateUnsignedEnumsRejectUnassignedValues) {
    EXPECT_TRUE((enumutil::EnumValid<PrivateUnsigned, PrivateUnsigned::Last>::value));
    EXPECT_FALSE((enumutil::EnumValid<PrivateUnsigned, static_cast<PrivateUnsigned>(4)>::value));
    EXPECT_EQ(enumutil::EnumMin<PrivateUnsigned>::value, 1);
    EXPECT_EQ(enumutil::EnumMax<PrivateUnsigned>::value, 7);
}
