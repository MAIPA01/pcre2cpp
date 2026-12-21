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
		EXPECT_TRUE(data.get_named_sub_names().empty());
		EXPECT_FALSE(data.is_utf_mode());
	}

	TYPED_TEST(pattern_data, keeps_compile_error_and_offset) {
		const auto data = TestFixture::compile("ab(c");
		EXPECT_FALSE(data.is_valid());
		EXPECT_EQ(data.get_code(), nullptr);
		EXPECT_EQ(data.get_error_code(), PCRE2_ERROR_MISSING_CLOSING_PARENTHESIS);
		EXPECT_EQ(data.get_error_offset(), 4u);
		EXPECT_TRUE(data.get_named_sub_names().empty());
	}

	TYPED_TEST(pattern_data, compiles_empty_pattern_without_data) {
		const typename TestFixture::data_type data(typename utils::pcre2_data<TestFixture::Utf>::string_view_type(), 0);
		EXPECT_TRUE(data.is_valid());
	}

	/// @brief Returns the indexes of the groups with the name.
	template<utf_type Utf>
	[[nodiscard]] std::vector<size_t> named_indexes(const utils::basic_pattern_data<Utf>& data, const std::string_view name) {
		const auto [first, last] = data.find_named_sub_indexes(str<Utf>(name));
		return std::vector<size_t>(first, last);
	}

	// regression: the name table of the 16-bit and 32-bit libraries has 1 code unit with the group number, not 2
	TYPED_TEST(pattern_data, reads_named_groups_of_every_width) {
		const auto data = TestFixture::compile(R"((?<year>\d{4})-(?<m>\d\d)-(x)?(?<day_of_month>\d\d))");
		ASSERT_EQ(data.get_named_sub_names().size(), 3u);
		EXPECT_EQ(named_indexes(data, "year"), std::vector<size_t> { 0 });
		EXPECT_EQ(named_indexes(data, "m"), std::vector<size_t> { 1 });
		EXPECT_EQ(named_indexes(data, "day_of_month"), std::vector<size_t> { 3 });
		EXPECT_TRUE(named_indexes(data, "missing").empty());
		EXPECT_EQ(data.get_named_sub_indexes().size(), 3u);
	}

	TYPED_TEST(pattern_data, duplicated_names_keep_every_group) {
		const auto data = TestFixture::compile("(?<n>a)|(x)(?<n>b)", PCRE2_DUPNAMES);
		ASSERT_EQ(data.get_named_sub_names().size(), 2u) << "a name for every group";
		const std::vector<size_t> expected { 0, 2 };
		EXPECT_EQ(named_indexes(data, "n"), expected);
	}

	TYPED_TEST(pattern_data, finds_every_one_of_many_names) {
		// the names are sorted by PCRE2: a binary search finds every one of them
		std::string pattern;
			for (size_t i = 0; i != 300; ++i) { pattern += "(?<g" + std::to_string(299 - i) + ">a)"; }
		const auto data = TestFixture::compile(pattern);
		ASSERT_EQ(data.get_named_sub_names().size(), 300u);
			for (size_t i = 0; i != 300; ++i) {
				EXPECT_EQ(named_indexes(data, "g" + std::to_string(i)), std::vector<size_t> { 299 - i });
			}
		EXPECT_TRUE(named_indexes(data, "g300").empty());
	}

	TYPED_TEST(pattern_data, reads_group_numbers_above_255) {
		std::string pattern;
			for (int i = 0; i < 300; ++i) { pattern += "(a)?"; }
		pattern += "(?<last>b)";
		const auto data = TestFixture::compile(pattern);
		ASSERT_TRUE(data.is_valid());
		EXPECT_EQ(named_indexes(data, "last"), std::vector<size_t> { 300 });
	}

	TYPED_TEST(pattern_data, detects_utf_mode) {
		EXPECT_TRUE(TestFixture::compile("a", PCRE2_UTF).is_utf_mode());
		EXPECT_TRUE(TestFixture::compile("(*UTF)a").is_utf_mode());
		EXPECT_FALSE(TestFixture::compile("a").is_utf_mode());
	}
} // namespace pcre2cpp::test
