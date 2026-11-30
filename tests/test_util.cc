#include <gtest/gtest.h>
#include <climits>
#include <cstdint>
#include <cstdlib>
#include <unistd.h>

extern "C"
{
#include "util.h"
}

TEST(test_doy_to_date_string, 1969)
{
    char s[11];
    int ret;

    ret = doy_to_date_string(1969, 1, s);
    ASSERT_STREQ("1969-01-01", s);

    ret = doy_to_date_string(1969, 31, s);
    ASSERT_STREQ("1969-01-31", s);

    ret = doy_to_date_string(1969, 32, s);
    ASSERT_STREQ("1969-02-01", s);

    ret = doy_to_date_string(1969, 59, s);
    ASSERT_STREQ("1969-02-28", s);

    ret = doy_to_date_string(1969, 60, s);
    ASSERT_STREQ("1969-03-01", s);

    ret = doy_to_date_string(1969, 365, s);
    ASSERT_EQ(TRUE, ret);
    ASSERT_STREQ("1969-12-31", s);

    ret = doy_to_date_string(1969, 366, s);
    ASSERT_EQ(FALSE, ret);
}

TEST(test_doy_to_date_string, 1972)
{
    char s[11];
    int ret;

    ret = doy_to_date_string(1972, 1, s);
    ASSERT_STREQ("1972-01-01", s);

    ret = doy_to_date_string(1972, 31, s);
    ASSERT_STREQ("1972-01-31", s);

    ret = doy_to_date_string(1972, 32, s);
    ASSERT_STREQ("1972-02-01", s);

    ret = doy_to_date_string(1972, 59, s);
    ASSERT_STREQ("1972-02-28", s);

    ret = doy_to_date_string(1972, 60, s);
    ASSERT_STREQ("1972-02-29", s);

    ret = doy_to_date_string(1972, 61, s);
    ASSERT_STREQ("1972-03-01", s);

    ret = doy_to_date_string(1972, 365, s);
    ASSERT_EQ(TRUE, ret);
    ASSERT_STREQ("1972-12-30", s);

    ret = doy_to_date_string(1972, 366, s);
    ASSERT_EQ(TRUE, ret);
    ASSERT_STREQ("1972-12-31", s);

    ret = doy_to_date_string(1972, 367, s);
    ASSERT_EQ(FALSE, ret);
}

TEST(test_msec_of_year_to_date, splits_fields)
{
    uint32_t doy, hh, mm, ss, ms;

    msec_of_year_to_date(86400000LL, &doy, &hh, &mm, &ss, &ms);
    EXPECT_EQ(1u, doy);
    EXPECT_EQ(0u, hh);
    EXPECT_EQ(0u, mm);
    EXPECT_EQ(0u, ss);
    EXPECT_EQ(0u, ms);

    // doy 365, 23:59:59.999
    msec_of_year_to_date(366LL * 86400000LL - 1, &doy, &hh, &mm, &ss, &ms);
    EXPECT_EQ(365u, doy);
    EXPECT_EQ(23u, hh);
    EXPECT_EQ(59u, mm);
    EXPECT_EQ(59u, ss);
    EXPECT_EQ(999u, ms);

    // doy 10, 01:02:03.004
    msec_of_year_to_date(10LL * 86400000LL + 3723004LL, &doy, &hh, &mm, &ss, &ms);
    EXPECT_EQ(10u, doy);
    EXPECT_EQ(1u, hh);
    EXPECT_EQ(2u, mm);
    EXPECT_EQ(3u, ss);
    EXPECT_EQ(4u, ms);
}

static uint64_t doy_msec(uint32_t doy)
{
    return (uint64_t)doy * 86400000ULL;
}

TEST(test_validate_date, day_of_year_range)
{
    EXPECT_FALSE(validate_date(12, 1970, doy_msec(0)));
    EXPECT_TRUE(validate_date(12, 1970, doy_msec(365)));
    EXPECT_FALSE(validate_date(12, 1970, doy_msec(366)));
    EXPECT_TRUE(validate_date(12, 1972, doy_msec(366)));
    EXPECT_FALSE(validate_date(12, 1972, doy_msec(367)));
    EXPECT_TRUE(validate_date(12, 1976, doy_msec(366)));
    EXPECT_FALSE(validate_date(12, 1973, doy_msec(366)));
}

TEST(test_validate_date, year_range)
{
    EXPECT_FALSE(validate_date(12, 1968, doy_msec(100)));
    EXPECT_FALSE(validate_date(12, 1978, doy_msec(100)));
}

TEST(test_validate_date, mission_periods)
{
    // Apollo 11: 1969/202-214, 1969/231-237
    EXPECT_FALSE(validate_date(11, 1969, doy_msec(201)));
    EXPECT_TRUE(validate_date(11, 1969, doy_msec(202)));
    EXPECT_TRUE(validate_date(11, 1969, doy_msec(214)));
    EXPECT_FALSE(validate_date(11, 1969, doy_msec(215)));
    EXPECT_TRUE(validate_date(11, 1969, doy_msec(231)));
    EXPECT_TRUE(validate_date(11, 1969, doy_msec(237)));
    EXPECT_FALSE(validate_date(11, 1969, doy_msec(238)));
    EXPECT_FALSE(validate_date(11, 1970, doy_msec(202)));

    // Apollo 12: 1969/323-1977/273
    EXPECT_FALSE(validate_date(12, 1969, doy_msec(322)));
    EXPECT_TRUE(validate_date(12, 1969, doy_msec(323)));
    EXPECT_TRUE(validate_date(12, 1977, doy_msec(273)));
    EXPECT_FALSE(validate_date(12, 1977, doy_msec(274)));

    // Apollo 14: 1971/036-1977/273
    EXPECT_FALSE(validate_date(14, 1971, doy_msec(35)));
    EXPECT_TRUE(validate_date(14, 1971, doy_msec(36)));
    EXPECT_FALSE(validate_date(14, 1970, doy_msec(100)));

    // Apollo 15: 1971/212-1977/273
    EXPECT_FALSE(validate_date(15, 1971, doy_msec(211)));
    EXPECT_TRUE(validate_date(15, 1971, doy_msec(212)));

    // Apollo 16: 1972/112-1977/273
    EXPECT_FALSE(validate_date(16, 1972, doy_msec(111)));
    EXPECT_TRUE(validate_date(16, 1972, doy_msec(112)));
    EXPECT_FALSE(validate_date(16, 1971, doy_msec(300)));

    // Apollo 17: 1976/061-1977/273
    EXPECT_FALSE(validate_date(17, 1976, doy_msec(60)));
    EXPECT_TRUE(validate_date(17, 1976, doy_msec(61)));
    EXPECT_TRUE(validate_date(17, 1977, doy_msec(273)));
    EXPECT_FALSE(validate_date(17, 1977, doy_msec(274)));
}

TEST(test_interp, exact_for_linear_and_constant)
{
    EXPECT_EQ(7, interp(7, 7, 7, 7));
    EXPECT_EQ(25, interp(10, 20, 30, 40));
    EXPECT_EQ(512, interp(500, 508, 516, 524));
}

TEST(test_interp, lagrange_weights)
{
    // (-x1 + 4*x2 + 4*x3 - x4) / 6, rounded half up for non-negative values
    EXPECT_EQ(4, interp(0, 0, 6, 0));   // 24/6
    EXPECT_EQ(4, interp(0, 6, 0, 0));   // 24/6
    EXPECT_EQ(0, interp(6, 0, 0, 0));   // -6/6 + rounding -> 0
    EXPECT_EQ(1, interp(0, 1, 1, 0));   // 8/6 = 1.33
    EXPECT_EQ(2, interp(0, 1, 2, 0));   // 12/6 = 2
    EXPECT_EQ(3, interp(0, 2, 2, 0));   // 16/6 = 2.67
}

TEST(test_intary2str, formats_comma_separated)
{
    int data[] = {1, -2, 30};
    char str[32];

    EXPECT_STREQ("1,-2,30", intary2str(data, 3, str, sizeof(str)));
    EXPECT_STREQ("1", intary2str(data, 1, str, sizeof(str)));
    EXPECT_STREQ("", intary2str(data, 0, str, sizeof(str)));
}

TEST(test_intary2str, extreme_values)
{
    int data[] = {INT32_MIN, INT32_MAX};
    char str[32];

    EXPECT_STREQ("-2147483648,2147483647", intary2str(data, 2, str, sizeof(str)));
}

TEST(test_intary2str, returns_null_when_buffer_too_small)
{
    int data[] = {1, -2, 30};
    char str[32];

    // "1,-2,30," needs 8 chars + NUL while building
    EXPECT_STREQ("1,-2,30", intary2str(data, 3, str, 9));
    EXPECT_EQ(nullptr, intary2str(data, 3, str, 8));
}

TEST(test_is_numeric, accepts_integers)
{
    EXPECT_TRUE(is_numeric("0"));
    EXPECT_TRUE(is_numeric("123"));
    EXPECT_TRUE(is_numeric("-45"));
}

TEST(test_is_numeric, rejects_non_integers)
{
    EXPECT_FALSE(is_numeric(""));
    EXPECT_FALSE(is_numeric("abc"));
    EXPECT_FALSE(is_numeric("12a"));
    EXPECT_FALSE(is_numeric("1.5"));
    EXPECT_FALSE(is_numeric(" 1"));
    EXPECT_FALSE(is_numeric("+1"));
}

TEST(test_filesize, returns_size_or_negative)
{
    char path[] = "/tmp/alsep_test_filesizeXXXXXX";
    int fd = mkstemp(path);
    ASSERT_NE(-1, fd);
    char buf[123] = {0};
    ASSERT_EQ((ssize_t)sizeof(buf), write(fd, buf, sizeof(buf)));
    close(fd);

    EXPECT_EQ(123, filesize(path));
    unlink(path);
    EXPECT_LT(filesize(path), 0);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
