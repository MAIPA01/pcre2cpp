// fmt::formatter of UTF-8 match results: {} the match, {:N} a group, {:name} a named group, a string format after ':'.
#include <pch.hpp>

#include <string>

#if _PCRE2CPP_HAS_UTF8
namespace pcre2cpp::test {
	TEST(match_result_format, groups) {
		const u8regex expression(R"((?<year>\d{4})-(\d\d)(x)?)");
		u8match_result result;
		ASSERT_TRUE(expression.match(text<utf_type::Utf8>("on 2025-12."), result));
		EXPECT_EQ(fmt::format("{}", result), "2025-12");
		EXPECT_EQ(fmt::format("{:0}", result), "2025-12");
		EXPECT_EQ(fmt::format("{:1}|{:2}|{:3}", result, result, result), "2025|12|");
		EXPECT_EQ(fmt::format("{:year}", result), "2025");
		EXPECT_EQ(fmt::format("[{:year:>6}] [{::<9}]", result, result), "[  2025] [2025-12  ]");
		EXPECT_EQ(fmt::format("{}", u8match_result()), "");
	}

	TEST(match_result_format, unknown_groups) {
		const u8regex expression("(a)");
		u8match_result result;
		ASSERT_TRUE(expression.match(text<utf_type::Utf8>("a"), result));
		EXPECT_THROW(static_cast<void>(fmt::format(fmt::runtime("{:2}"), result)), fmt::format_error);
		EXPECT_THROW(static_cast<void>(fmt::format(fmt::runtime("{:name}"), result)), fmt::format_error);
		// a result without a match has no groups to check
		EXPECT_EQ(fmt::format(fmt::runtime("{:name}"), u8match_result()), "");
	}
} // namespace pcre2cpp::test
#endif
