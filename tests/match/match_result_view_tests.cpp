// basic_match_result as a view: values refer to the text, shared offsets of match_all, reuse of offsets, marks, the start
// character, duplicated names and the deleted functions taking temporary strings.
#include <pch.hpp>

#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace pcre2cpp::test {
	/// @brief True when match(Text, match_result&) can be called.
	template<class Text, class = void>
	struct can_match : std::false_type {};

	template<class Text>
	struct can_match<Text,
	  std::void_t<decltype(std::declval<const regex&>().match(std::declval<Text>(), std::declval<match_result&>()))>>
		: std::true_type {};

	/// @brief True when match_all(Text, vector&) can be called.
	template<class Text, class = void>
	struct can_match_all : std::false_type {};

	template<class Text>
	struct can_match_all<Text, std::void_t<decltype(std::declval<const regex&>().match_all(std::declval<Text>(),
								 std::declval<std::vector<match_result>&>()))>> : std::true_type {};

	/// @brief True when dfa_match(Text, dfa_match_result&) can be called.
	template<class Text, class = void>
	struct can_dfa_match : std::false_type {};

	template<class Text>
	struct can_dfa_match<Text,
	  std::void_t<decltype(std::declval<const regex&>().dfa_match(std::declval<Text>(), std::declval<dfa_match_result&>()))>>
		: std::true_type {};

	/// @brief String of the default UTF type.
	using default_string = string_t<default_utf_type>;

	// a result of a temporary string would refer to a destroyed string
	static_assert(!can_match<default_string>::value);
	static_assert(!can_match<const default_string>::value);
	static_assert(can_match<default_string&>::value);
	static_assert(can_match<const default_string&>::value);
	static_assert(can_match<regex::string_view_type>::value);
	static_assert(can_match<const default_string::value_type*>::value);
	static_assert(!can_match_all<default_string>::value);
	static_assert(can_match_all<const default_string&>::value);
	static_assert(!can_dfa_match<default_string>::value);
	static_assert(can_dfa_match<default_string&>::value);

	template<class T>
	class match_result_view_tests : public ::testing::Test {
	protected:
		static constexpr utf_type utf = T::value;
		using regex_type			  = basic_regex<utf>;
		using result_type			  = basic_match_result<utf>;
		using string_type			  = string_t<utf>;

		[[nodiscard]] static regex_type make(const std::string_view pattern,
		  const compile_options opts = compile_options_bits::None) {
			return regex_type(str<utf>(pattern), opts);
		}

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<utf>(ascii); }

		/// @brief Returns true when the view is a part of the text.
		[[nodiscard]] static bool is_in(const typename result_type::string_view_type view,
		  const typename result_type::string_view_type text) noexcept {
			return view.data() >= text.data() && view.data() + view.size() <= text.data() + text.size();
		}
	};

	TYPED_TEST_SUITE(match_result_view_tests, all_utf_types, utf_type_names);

	TYPED_TEST(match_result_view_tests, values_are_views_of_the_text) {
		const auto expression = TestFixture::make("(\\d+)-(?<w>[a-z]+)");
		const auto subject	  = TestFixture::s("x 12-ab");
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(subject, result));
		EXPECT_EQ(result.get_text().data(), subject.data());
		EXPECT_TRUE(TestFixture::is_in(result.get_result_value(), subject));
		EXPECT_TRUE(TestFixture::is_in(result.get_sub_result_value(0), subject));
		EXPECT_TRUE(TestFixture::is_in(result.get_sub_result_value(TestFixture::s("w")), subject));
		EXPECT_TRUE(TestFixture::is_in(result.get_result().value, subject));
			for (const auto value : result.get_sub_results_values()) { EXPECT_TRUE(TestFixture::is_in(value, subject)); }
		EXPECT_EQ(result.get_result_value(), TestFixture::s("12-ab"));
	}

	TYPED_TEST(match_result_view_tests, results_of_match_all_share_offsets) {
		std::vector<typename TestFixture::result_type> results;
		const auto subject = TestFixture::s("1a 2b 3c 4d 5e");
		{
			const auto expression = TestFixture::make("(\\d)(?<l>[a-z])");
			ASSERT_TRUE(expression.match_all(subject, results));
			ASSERT_TRUE(expression.match_all(subject, results, 6)) << "appended to the vector";
		}
		ASSERT_EQ(results.size(), 8u);
		EXPECT_EQ(results[3].get_result_value(), TestFixture::s("4d"));
		EXPECT_EQ(results[3].get_sub_result_value(TestFixture::s("l")), TestFixture::s("d"));
		EXPECT_EQ(results[5].get_result_value(), TestFixture::s("3c"));
		EXPECT_EQ(results[5].get_search_offset(), 6u);
		// results outlive the other results of the same match_all
		const auto last = results.back();
		results.clear();
		EXPECT_EQ(last.get_result_value(), TestFixture::s("5e"));
		EXPECT_EQ(last.get_sub_result_global_offset(0), 12u);
	}

	TYPED_TEST(match_result_view_tests, match_into_the_same_result_reuses_it) {
		const auto expression = TestFixture::make("\\d");
		const auto subject	  = TestFixture::s("1 2 3");
		typename TestFixture::result_type result;
		size_t offset = 0;
		std::vector<typename TestFixture::string_type> values;
			while (expression.match(subject, result, offset)) {
				values.emplace_back(result.get_result_value());
				offset = result.get_result_global_offset() + 1;
			}
		const std::vector<typename TestFixture::string_type> expected { TestFixture::s("1"), TestFixture::s("2"),
			TestFixture::s("3") };
		EXPECT_EQ(values, expected);
		EXPECT_EQ(result.get_error_code(), match_error_codes::NoMatch);

		// a copy keeps its offsets when the result gets a new match
		ASSERT_TRUE(expression.match(subject, result));
		const auto copy = result;
		ASSERT_TRUE(expression.match(subject, result, 1));
		EXPECT_EQ(copy.get_result_global_offset(), 0u);
		EXPECT_EQ(result.get_result_global_offset(), 2u);

		// a result without value of match_at keeps the pattern for names
		const auto named = TestFixture::make("(?<d>\\d)");
		EXPECT_FALSE(named.match_at(subject, result, 1));
		EXPECT_TRUE(result.has_result());
		EXPECT_FALSE(result.has_value());
		EXPECT_FALSE(result.has_sub_value(TestFixture::s("d")));
		EXPECT_EQ(result.get_sub_result_global_offset(TestFixture::s("d")), TestFixture::result_type::bad_offset);
	}

	TYPED_TEST(match_result_view_tests, marks) {
		const auto expression = TestFixture::make("(*MARK:first)a|(*MARK:second)b|c");
		const auto subject	  = TestFixture::s("cab");
		std::vector<typename TestFixture::result_type> results;
		ASSERT_TRUE(expression.match_all(subject, results));
		ASSERT_EQ(results.size(), 3u);
		EXPECT_TRUE(results[0].get_mark().empty());
		EXPECT_EQ(results[1].get_mark(), TestFixture::s("first"));
		EXPECT_EQ(results[2].get_mark(), TestFixture::s("second"));

		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(subject, result, 2));
		EXPECT_EQ(result.get_mark(), TestFixture::s("second"));
		EXPECT_TRUE(typename TestFixture::result_type().get_mark().empty());
	}

	TYPED_TEST(match_result_view_tests, start_character_before_backslash_k) {
		const auto subject = TestFixture::s("xab");
		typename TestFixture::result_type result;
		ASSERT_TRUE(TestFixture::make("a\\Kb").match(subject, result));
		EXPECT_EQ(result.get_result_value(), TestFixture::s("b"));
		EXPECT_EQ(result.get_result_global_offset(), 2u);
		EXPECT_EQ(result.get_start_char_global_offset(), 1u);
		EXPECT_EQ(typename TestFixture::result_type().get_start_char_global_offset(), TestFixture::result_type::bad_offset);
	}

	TYPED_TEST(match_result_view_tests, duplicated_names_use_the_group_with_a_value) {
		const auto expression = TestFixture::make("(?<n>a)|x(?<n>b)", compile_options_bits::DupNames);
		const auto first	  = TestFixture::s("a");
		const auto second	  = TestFixture::s("xb");
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(first, result));
		EXPECT_TRUE(result.has_sub_value(TestFixture::s("n")));
		EXPECT_EQ(result.get_sub_result_value(TestFixture::s("n")), TestFixture::s("a"));
		ASSERT_TRUE(expression.match(second, result));
		EXPECT_TRUE(result.has_sub_value(TestFixture::s("n")));
		EXPECT_EQ(result.get_sub_result_value(TestFixture::s("n")), TestFixture::s("b"));
		EXPECT_EQ(result.get_sub_result_global_offset(TestFixture::s("n")), 1u);

		// no group with the name has a value: the first group
		const auto optional = TestFixture::make("(?<n>a)?|(?<n>b)?", compile_options_bits::DupNames);
		ASSERT_TRUE(optional.match(second, result));
		EXPECT_FALSE(result.has_sub_value(TestFixture::s("n")));
		EXPECT_TRUE(result.get_sub_result_value(TestFixture::s("n")).empty());
	}

	TYPED_TEST(match_result_view_tests, dfa_values_are_views) {
		const auto subject = TestFixture::s("<a> <b>");
		basic_dfa_match_result<TestFixture::utf> result;
		ASSERT_TRUE(TestFixture::make("<.*>").dfa_match(subject, result));
		EXPECT_TRUE(TestFixture::is_in(result.get_result_value(), subject));
		EXPECT_TRUE(TestFixture::is_in(result.get_match_value(1), subject));
			for (const auto value : result.get_matches_values()) { EXPECT_TRUE(TestFixture::is_in(value, subject)); }
	}
} // namespace pcre2cpp::test
