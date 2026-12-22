// Version macros, detection of the C++ standard, enabled UTF types and the deprecated names.
#include <pch.hpp>

#include <string>
#include <type_traits>

namespace pcre2cpp::test {
	TEST(config, version_matches_cmake_project) {
		EXPECT_STREQ(PCRE2CPP_VERSION, PCRE2CPP_TEST_PROJECT_VERSION);
		EXPECT_STREQ(PCRE2CPP_VERSION_STRING, PCRE2CPP_VERSION);
		EXPECT_EQ(PCRE2CPP_VERSION_INT,
		  (PCRE2CPP_VERSION_MAJOR * 10'000) + (PCRE2CPP_VERSION_MINOR * 100) + PCRE2CPP_VERSION_PATCH);
		const std::string expected = std::to_string(PCRE2CPP_VERSION_MAJOR) + "." + std::to_string(PCRE2CPP_VERSION_MINOR) + "." +
									 std::to_string(PCRE2CPP_VERSION_PATCH);
		EXPECT_EQ(expected, PCRE2CPP_VERSION);
	}

	TEST(config, last_update_date_is_formatted) {
		const std::string expected = std::to_string(PCRE2CPP_LAST_UPDATE_DAY) + "." + std::to_string(PCRE2CPP_LAST_UPDATE_MONTH) +
									 "." + std::to_string(PCRE2CPP_LAST_UPDATE_YEAR);
		EXPECT_EQ(expected, PCRE2CPP_LAST_UPDATE_DATE);
		EXPECT_GE(PCRE2CPP_LAST_UPDATE_MONTH, 1);
		EXPECT_LE(PCRE2CPP_LAST_UPDATE_MONTH, 12);
	}

	TEST(config, detects_cxx_standard) {
		EXPECT_GE(_PCRE2CPP_CPLUSPLUS, 201'703l);
		EXPECT_EQ(_PCRE2CPP_HAS_CXX20, _PCRE2CPP_CPLUSPLUS >= 202'002l ? 1 : 0);
		EXPECT_EQ(_PCRE2CPP_HAS_CXX23, _PCRE2CPP_CPLUSPLUS > 202'002l ? 1 : 0);
		EXPECT_EQ(_PCRE2CPP_HAS_CXX26, _PCRE2CPP_CPLUSPLUS > 202'302l ? 1 : 0);
		EXPECT_LE(_PCRE2CPP_HAS_REFLECTION, _PCRE2CPP_HAS_CXX26);
	}

	TEST(config, error_handling_mode_matches_variant) {
		const std::string variant = PCRE2CPP_TEST_VARIANT;
		EXPECT_EQ(_PCRE2CPP_HAS_EXCEPTIONS == 1, variant == "exceptions");
		EXPECT_NE(_PCRE2CPP_HAS_EXCEPTIONS, _PCRE2CPP_HAS_ASSERTS);
		EXPECT_EQ(AssertsLog, variant == "default" || variant == "utf16_only");
	}

	TEST(config, default_utf_type_is_first_enabled) {
#if _PCRE2CPP_HAS_UTF8
		EXPECT_EQ(DefaultUtfType, utf_type::Utf8);
		static_assert(std::is_same_v<regex, u8regex>);
		static_assert(std::is_same_v<match_result::string_type, std::string>);
#elif _PCRE2CPP_HAS_UTF16
		EXPECT_EQ(DefaultUtfType, utf_type::Utf16);
		static_assert(std::is_same_v<regex, u16regex>);
		static_assert(std::is_same_v<match_result::string_type, std::u16string>);
#else
		EXPECT_EQ(DefaultUtfType, utf_type::Utf32);
#endif
		EXPECT_EQ(std::string(PCRE2CPP_TEST_VARIANT) == "utf16_only", _PCRE2CPP_HAS_UTF8 == 0);
	}

	TEST(config, utf_type_values_are_code_unit_widths) {
#if _PCRE2CPP_HAS_UTF8
		EXPECT_EQ(static_cast<int>(utf_type::Utf8), 8);
#endif
#if _PCRE2CPP_HAS_UTF16
		EXPECT_EQ(static_cast<int>(utf_type::Utf16), 16);
#endif
#if _PCRE2CPP_HAS_UTF32
		EXPECT_EQ(static_cast<int>(utf_type::Utf32), 32);
#endif
	}

// the deprecated names of 1.x still compile and have the same values
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4996)
#endif
	TEST(config, deprecated_names_are_aliases) {
		EXPECT_EQ(default_utf_type, DefaultUtfType);
#if _PCRE2CPP_HAS_UTF8
		EXPECT_EQ(utf_type::UTF_8, utf_type::Utf8);
#endif
#if _PCRE2CPP_HAS_UTF16
		EXPECT_EQ(utf_type::UTF_16, utf_type::Utf16);
#endif
#if _PCRE2CPP_HAS_UTF32
		EXPECT_EQ(utf_type::UTF_32, utf_type::Utf32);
#endif
		EXPECT_EQ(basic_match_result<DefaultUtfType>::bad_offset, basic_match_result<DefaultUtfType>::BadOffset);
	}
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#pragma warning(pop)
#endif
} // namespace pcre2cpp::test
