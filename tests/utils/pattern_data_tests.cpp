// Compiled patterns: compile errors, the table of named groups for every code unit width, UTF and newline modes.
#include <pch.hpp>

#include <memory>
#include <string>
#include <type_traits>

namespace pcre2cpp::test {
// the PCRE2 types of every width
#if _PCRE2CPP_HAS_UTF8
	static_assert(std::is_same_v<utils::u8pcre2_data::code_type, pcre2_code_8>);
	static_assert(std::is_same_v<utils::u8pcre2_data::string_view_type, std::string_view>);
	static_assert(utils::u8pcre2_data::UtfSize == 8 && utils::u8pcre2_data::NameTableOffset == 2);
#endif
#if _PCRE2CPP_HAS_UTF16
	static_assert(std::is_same_v<utils::u16pcre2_data::code_type, pcre2_code_16>);
	static_assert(std::is_same_v<utils::u16pcre2_data::string_type, std::u16string>);
	static_assert(utils::u16pcre2_data::UtfSize == 16 && utils::u16pcre2_data::NameTableOffset == 1);
#endif
#if _PCRE2CPP_HAS_UTF32
	static_assert(std::is_same_v<utils::u32pcre2_data::code_type, pcre2_code_32>);
	static_assert(std::is_same_v<utils::u32pcre2_data::string_type, std::u32string>);
	static_assert(utils::u32pcre2_data::UtfSize == 32 && utils::u32pcre2_data::NameTableOffset == 1);
#endif

	// the compiled pattern is shared, so it cannot be copied
	static_assert(!std::is_copy_constructible_v<utils::basic_pattern_data<DefaultUtfType>>);
	static_assert(!std::is_move_constructible_v<utils::basic_pattern_data<DefaultUtfType>>);

	template<class T>
	class pattern_data : public ::testing::Test {
	protected:
		static constexpr utf_type Utf = T::Value;
		using data_type				  = utils::basic_pattern_data<Utf>;

		[[nodiscard]] static data_type compile(const std::string_view pattern, const uint32_t options = 0) {
			const string_t<Utf> text = str<Utf>(pattern);
			return data_type(text, options);
		}
	};

	TYPED_TEST_SUITE(pattern_data, all_utf_types, utf_type_names);

	TYPED_TEST(pattern_data, compiles_valid_pattern) {
		const auto data = TestFixture::compile("(\\d+)-(\\w+)");
		EXPECT_TRUE(data.is_valid());
		EXPECT_NE(data.get_code(), nullptr);
		EXPECT_EQ(data.get_error_code(), 0);
		EXPECT_EQ(data.get_error_offset(), 0u);
		EXPECT_TRUE(data.get_named_sub_values().empty());
		EXPECT_FALSE(data.is_utf_mode());
	}

	TYPED_TEST(pattern_data, keeps_compile_error_and_offset) {
		const auto data = TestFixture::compile("ab(c");
		EXPECT_FALSE(data.is_valid());
		EXPECT_EQ(data.get_code(), nullptr);
		EXPECT_EQ(data.get_error_code(), PCRE2_ERROR_MISSING_CLOSING_PARENTHESIS);
		EXPECT_EQ(data.get_error_offset(), 4u);
		EXPECT_TRUE(data.get_named_sub_values().empty());
	}

	TYPED_TEST(pattern_data, compiles_empty_pattern_without_data) {
		const typename TestFixture::data_type data(typename utils::pcre2_data<TestFixture::Utf>::string_view_type(), 0);
		EXPECT_TRUE(data.is_valid());
	}

	// regression: the name table of the 16-bit and 32-bit libraries has 1 code unit with the group number, not 2
	TYPED_TEST(pattern_data, reads_named_groups_of_every_width) {
		const auto data	   = TestFixture::compile(R"((?<year>\d{4})-(?<m>\d\d)-(x)?(?<day_of_month>\d\d))");
		const auto& groups = data.get_named_sub_values();
		ASSERT_EQ(groups.size(), 3u);
		EXPECT_EQ(groups.at(str<TestFixture::Utf>("year")), 0u);
		EXPECT_EQ(groups.at(str<TestFixture::Utf>("m")), 1u);
		EXPECT_EQ(groups.at(str<TestFixture::Utf>("day_of_month")), 3u);
	}

	TYPED_TEST(pattern_data, duplicated_names_refer_to_first_group) {
		const auto data	   = TestFixture::compile("(?<n>a)|(?<n>b)", PCRE2_DUPNAMES);
		const auto& groups = data.get_named_sub_values();
		ASSERT_EQ(groups.size(), 1u);
		EXPECT_EQ(groups.at(str<TestFixture::Utf>("n")), 0u);
	}

	TYPED_TEST(pattern_data, reads_group_numbers_above_255) {
		std::string pattern;
			for (int i = 0; i < 300; ++i) { pattern += "(a)?"; }
		pattern += "(?<last>b)";
		const auto data = TestFixture::compile(pattern);
		ASSERT_TRUE(data.is_valid());
		EXPECT_EQ(data.get_named_sub_values().at(str<TestFixture::Utf>("last")), 300u);
	}

	TYPED_TEST(pattern_data, detects_utf_and_newline_modes) {
		EXPECT_TRUE(TestFixture::compile("a", PCRE2_UTF).is_utf_mode());
		EXPECT_TRUE(TestFixture::compile("(*UTF)a").is_utf_mode());
		// the library is built with PCRE2_NEWLINE ANY
		EXPECT_TRUE(TestFixture::compile("a").is_crlf_newline());
		EXPECT_TRUE(TestFixture::compile("(*CRLF)a").is_crlf_newline());
		EXPECT_FALSE(TestFixture::compile("(*LF)a").is_crlf_newline());
		EXPECT_FALSE(TestFixture::compile("(*CR)a").is_crlf_newline());
	}
} // namespace pcre2cpp::test
