// basic_regex: compiling, copying, matching (match, match_at, match_all) and options in every UTF type.
#include <pch.hpp>

#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace pcre2cpp::test {
	// a regex owns its match data: copies are independent, moves do not allocate
	static_assert(std::is_copy_constructible_v<regex> && std::is_copy_assignable_v<regex>);
	static_assert(std::is_nothrow_move_constructible_v<regex> && std::is_nothrow_move_assignable_v<regex>);
	static_assert(!std::is_default_constructible_v<regex>);
	static_assert(!std::is_convertible_v<std::string_view, regex>, "the constructor is explicit");

	template<class T>
	class regex_tests : public ::testing::Test {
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
	};

	TYPED_TEST_SUITE(regex_tests, all_utf_types, utf_type_names);

#pragma region COMPILE

	TYPED_TEST(regex_tests, valid_pattern_is_valid) {
		const auto expression = TestFixture::make("(\\d+)(?<letters>[a-z]+)");
		EXPECT_TRUE(expression.is_valid());
		EXPECT_EQ(expression.get_error(), basic_error<TestFixture::utf>());
		EXPECT_TRUE(expression.get_error().get_message().empty());
		EXPECT_EQ(expression.get_sub_expressions_count(), 2u);
	}

	TYPED_TEST(regex_tests, empty_pattern_matches_everywhere) {
		const auto expression = TestFixture::make("");
		EXPECT_TRUE(expression.match(text<TestFixture::utf>("")));
		EXPECT_TRUE(expression.match(text<TestFixture::utf>("abc"), 3));
		EXPECT_EQ(expression.get_sub_expressions_count(), 0u);

		// an empty string_view can have nullptr data
		const typename TestFixture::regex_type::string_view_type null_view;
		typename TestFixture::result_type result;
		EXPECT_TRUE(expression.match(null_view));
		EXPECT_TRUE(expression.match(null_view, result));
		EXPECT_EQ(result.get_result_global_offset(), 0u);
	}

	// regression: an invalid pattern crashed in pcre2_match_data_create_from_pattern (null code)
	TYPED_TEST(regex_tests, invalid_pattern_is_reported_and_never_matches) {
		std::optional<typename TestFixture::regex_type> expression;
		PCRE2CPP_EXPECT_MISUSE(expression.emplace(TestFixture::make("(a")),
		  "Failed to compile pattern \"(a\": error at 2 missing closing parenthesis");
		ASSERT_TRUE(expression.has_value());

		EXPECT_FALSE(expression->is_valid());
		EXPECT_EQ(expression->get_error().code, error_codes::MissingClosingParenthesis);
		EXPECT_EQ(expression->get_error().offset, 2u);
		EXPECT_EQ(utf8(expression->get_error().get_message()), "error at 2 missing closing parenthesis");
		EXPECT_EQ(expression->get_sub_expressions_count(), 0u);

		typename TestFixture::result_type result;
		std::vector<typename TestFixture::result_type> results;
		EXPECT_FALSE(expression->match(text<TestFixture::utf>("a")));
		EXPECT_FALSE(expression->match(text<TestFixture::utf>("a"), result));
		EXPECT_EQ(result.get_error_code(), error_codes::Null);
		EXPECT_FALSE(expression->match_at(text<TestFixture::utf>("a")));
		EXPECT_FALSE(expression->match_at(text<TestFixture::utf>("a"), result));
		EXPECT_EQ(result.get_error_code(), error_codes::Null);
		EXPECT_FALSE(expression->match_all(text<TestFixture::utf>("a"), results));
		EXPECT_TRUE(results.empty());

		// a copy of an invalid regex is invalid too
		const auto copy = *expression;
		EXPECT_FALSE(copy.is_valid());
	}

	TYPED_TEST(regex_tests, try_compile_does_not_report_errors) {
		using regex_type			  = typename TestFixture::regex_type;
		const std::string stderr_text = capture_stderr([]() -> void {
			const auto wrong = regex_type::try_compile(TestFixture::s("(a"));
			ASSERT_FALSE(wrong.has_value());
			EXPECT_EQ(wrong.error().code, error_codes::MissingClosingParenthesis);
			EXPECT_EQ(utf8(wrong.error().get_message()), "error at 2 missing closing parenthesis");
			const auto too_long = regex_type::try_compile(TestFixture::s("ab"), compile_options_bits::None,
			  compile_context().set_max_pattern_length(1));
			ASSERT_FALSE(too_long.has_value());
			EXPECT_EQ(too_long.error().code, error_codes::PatternStringTooLong);
		});
		EXPECT_EQ(stderr_text, "");

		const auto expression = regex_type::try_compile(TestFixture::s("A(?<x>b)"), compile_options_bits::Caseless);
		ASSERT_TRUE(expression.has_value());
		EXPECT_EQ(*expression, regex_type(TestFixture::s("A(?<x>b)"), compile_options_bits::Caseless));
		EXPECT_TRUE(expression->match(text<TestFixture::utf>("ab")));
	}

	TYPED_TEST(regex_tests, is_pattern_valid_checks_patterns) {
		EXPECT_TRUE(is_pattern_valid<TestFixture::utf>(TestFixture::s("(?<number>\\d+)")));
		EXPECT_FALSE(is_pattern_valid<TestFixture::utf>(TestFixture::s("*")));
		EXPECT_FALSE(is_pattern_valid<TestFixture::utf>(TestFixture::s("[a")));
		EXPECT_TRUE(is_pattern_valid<TestFixture::utf>(TestFixture::s("[a"), compile_options_bits::Literal));
	}

#pragma endregion

#pragma region COPY_AND_MOVE

	TYPED_TEST(regex_tests, copy_outlives_original) {
		auto original = std::make_unique<typename TestFixture::regex_type>(TestFixture::make("\\d+"));
		const typename TestFixture::regex_type copy = *original;
		original.reset();
		EXPECT_TRUE(copy.match(text<TestFixture::utf>("2")));
	}

	TYPED_TEST(regex_tests, copies_have_own_match_data) {
		const auto first  = TestFixture::make("(\\d+)");
		const auto second = first; // NOLINT(performance-unnecessary-copy-initialization)
		typename TestFixture::result_type first_result;
		typename TestFixture::result_type second_result;
		ASSERT_TRUE(first.match(text<TestFixture::utf>("a12"), first_result));
		ASSERT_TRUE(second.match(text<TestFixture::utf>("345"), second_result));
		EXPECT_EQ(first_result.get_result_value(), TestFixture::s("12"));
		EXPECT_EQ(second_result.get_result_value(), TestFixture::s("345"));
	}

	TYPED_TEST(regex_tests, copy_and_move_assignment) {
		auto target		  = TestFixture::make("a");
		const auto source = TestFixture::make("b");
		target			  = source;
		EXPECT_TRUE(target.match(text<TestFixture::utf>("b")));
		EXPECT_FALSE(target.match(text<TestFixture::utf>("a")));

		auto& self = target;
		target	   = self; // self assignment keeps the regex
		EXPECT_TRUE(target.match(text<TestFixture::utf>("b")));

		target = TestFixture::make("c");
		EXPECT_TRUE(target.match(text<TestFixture::utf>("c")));
	}

	// the moved-from regex is used on purpose
	// NOLINTBEGIN(clang-analyzer-cplusplus.Move)
	TYPED_TEST(regex_tests, moved_from_regex_is_invalid) {
		auto original	 = TestFixture::make("a");
		const auto moved = std::move(original);
		EXPECT_TRUE(moved.match(text<TestFixture::utf>("a")));
		EXPECT_FALSE(original.is_valid());
		EXPECT_FALSE(original.match(text<TestFixture::utf>("a")));
		EXPECT_EQ(original.get_error().code, error_codes::None);
		const auto copy = original;
		EXPECT_FALSE(copy.is_valid());
	}

	// NOLINTEND(clang-analyzer-cplusplus.Move)

#pragma endregion

#pragma region MATCH

	TYPED_TEST(regex_tests, match_finds_match_at_any_position) {
		const auto expression = TestFixture::make("\\d+");
		EXPECT_TRUE(expression.match(text<TestFixture::utf>("2")));
		EXPECT_FALSE(expression.match(text<TestFixture::utf>("a")));
		EXPECT_TRUE(expression.match(text<TestFixture::utf>("a2")));
		EXPECT_FALSE(expression.match(text<TestFixture::utf>("a2b"), 2));
		EXPECT_FALSE(expression.match(text<TestFixture::utf>("")));
	}

	TYPED_TEST(regex_tests, match_with_offset_past_end_fails) {
		const auto expression = TestFixture::make("a*");
		typename TestFixture::result_type result;
		EXPECT_TRUE(expression.match(text<TestFixture::utf>("aa"), result, 2));
		EXPECT_FALSE(expression.match(text<TestFixture::utf>("aa"), 3));
		EXPECT_FALSE(expression.match(text<TestFixture::utf>("aa"), result, 3));
		EXPECT_TRUE(result.has_error());
		EXPECT_EQ(result.get_error_code(), error_codes::BadOffset);
	}

	TYPED_TEST(regex_tests, match_with_result_stores_value_and_offsets) {
		const auto expression = TestFixture::make("\\d+");
		typename TestFixture::result_type result;

		EXPECT_TRUE(expression.match(text<TestFixture::utf>("aa2"), result, 2));
		EXPECT_TRUE(result.has_result());
		EXPECT_TRUE(result.has_value());
		EXPECT_EQ(result.get_search_offset(), 2u);
		EXPECT_EQ(result.get_result_value(), TestFixture::s("2"));
		EXPECT_EQ(result.get_result_global_offset(), 2u);
		EXPECT_EQ(result.get_result_relative_offset(), 0u);

		EXPECT_TRUE(expression.match(text<TestFixture::utf>("aa2"), result));
		EXPECT_EQ(result.get_search_offset(), 0u);
		EXPECT_EQ(result.get_result_value(), TestFixture::s("2"));
		EXPECT_EQ(result.get_result_global_offset(), 2u);
		EXPECT_EQ(result.get_result_relative_offset(), 2u);
	}

	TYPED_TEST(regex_tests, failed_match_stores_no_match_error) {
		const auto expression = TestFixture::make("\\d+");
		typename TestFixture::result_type result;
		EXPECT_FALSE(expression.match(text<TestFixture::utf>("abc"), result));
		EXPECT_TRUE(result.has_error());
		EXPECT_FALSE(result.has_result());
		EXPECT_EQ(result.get_error_code(), error_codes::NoMatch);
		EXPECT_EQ(result.get_error_message(), TestFixture::s("no match"));
	}

	TYPED_TEST(regex_tests, match_with_indexed_groups) {
		const auto expression = TestFixture::make("(\\d+)(a)");
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(text<TestFixture::utf>("ab23a"), result, 1));

		EXPECT_EQ(result.get_search_offset(), 1u);
		EXPECT_EQ(result.get_result_value(), TestFixture::s("23a"));
		EXPECT_EQ(result.get_result_global_offset(), 2u);
		EXPECT_EQ(result.get_result_relative_offset(), 1u);
		EXPECT_EQ(result.get_sub_result_value(0), TestFixture::s("23"));
		EXPECT_EQ(result.get_sub_result_global_offset(0), 2u);
		EXPECT_EQ(result.get_sub_result_relative_offset(0), 1u);
		EXPECT_EQ(result.get_sub_result_in_result_offset(0), 0u);
		EXPECT_EQ(result.get_sub_result_value(1), TestFixture::s("a"));
		EXPECT_EQ(result.get_sub_result_global_offset(1), 4u);
		EXPECT_EQ(result.get_sub_result_relative_offset(1), 3u);
		EXPECT_EQ(result.get_sub_result_in_result_offset(1), 2u);
		EXPECT_EQ(result.get_sub_results_count(), 2u);
	}

	TYPED_TEST(regex_tests, match_with_named_groups) {
		const auto expression = TestFixture::make("(?<number>\\d+)(?<a>a)");
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(text<TestFixture::utf>("ab23a"), result, 1));

		EXPECT_TRUE(result.has_sub_value(TestFixture::s("number")));
		EXPECT_EQ(result.get_sub_result_value(TestFixture::s("number")), TestFixture::s("23"));
		EXPECT_EQ(result.get_sub_result_global_offset(TestFixture::s("number")), 2u);
		EXPECT_EQ(result.get_sub_result_relative_offset(TestFixture::s("number")), 1u);
		EXPECT_EQ(result.get_sub_result_in_result_offset(TestFixture::s("number")), 0u);
		EXPECT_EQ(result.get_sub_result_size(TestFixture::s("number")), 2u);
		EXPECT_TRUE(result.has_sub_value(TestFixture::s("a")));
		EXPECT_EQ(result.get_sub_result_value(TestFixture::s("a")), TestFixture::s("a"));
		EXPECT_EQ(result.get_sub_result_global_offset(TestFixture::s("a")), 4u);
		EXPECT_EQ(result.get_sub_result_relative_offset(TestFixture::s("a")), 3u);
		EXPECT_EQ(result.get_sub_result_in_result_offset(TestFixture::s("a")), 2u);
		EXPECT_EQ(result.get_sub_result(TestFixture::s("a")).size, 1u);
	}

	TYPED_TEST(regex_tests, optional_named_group_without_value) {
		const auto expression = TestFixture::make("(?<number>\\d+)(?<a>a)?");
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(text<TestFixture::utf>("ab23"), result, 1));
		EXPECT_TRUE(result.has_sub_value(TestFixture::s("number")));
		EXPECT_FALSE(result.has_sub_value(TestFixture::s("a")));
		EXPECT_FALSE(result.has_sub_value(TestFixture::s("unknown")));
		EXPECT_EQ(result.get_sub_result_value(TestFixture::s("a")), TestFixture::s(""));
		EXPECT_EQ(result.get_sub_result_global_offset(TestFixture::s("a")), TestFixture::result_type::bad_offset);
	}

	TYPED_TEST(regex_tests, match_options_change_matching) {
		const auto expression = TestFixture::make("^a");
		EXPECT_TRUE(expression.match(text<TestFixture::utf>("a")));
		EXPECT_FALSE(expression.match(text<TestFixture::utf>("a"), 0, match_options_bits::NotBOL));

		const auto any = TestFixture::make("a*");
		EXPECT_TRUE(any.match(text<TestFixture::utf>("b")));
		EXPECT_FALSE(any.match(text<TestFixture::utf>("b"), 0, match_options_bits::NotEmpty | match_options_bits::Anchored));
	}

	TYPED_TEST(regex_tests, partial_match_is_reported) {
		const auto expression = TestFixture::make("abc");
		typename TestFixture::result_type result;
		EXPECT_FALSE(expression.match(text<TestFixture::utf>("xab"), result, 0, match_options_bits::PartialHard));
		EXPECT_EQ(result.get_error_code(), error_codes::Partial);
	}

	// regression: compile options were converted to bool before they were passed to PCRE2
	TYPED_TEST(regex_tests, compile_options_change_matching) {
		EXPECT_FALSE(TestFixture::make("abc").match(text<TestFixture::utf>("ABC")));
		EXPECT_TRUE(TestFixture::make("abc", compile_options_bits::Caseless).match(text<TestFixture::utf>("ABC")));

		EXPECT_FALSE(TestFixture::make("^b").match(text<TestFixture::utf>("a\nb")));
		EXPECT_TRUE(TestFixture::make("^b", compile_options_bits::Multiline).match(text<TestFixture::utf>("a\nb")));

		EXPECT_TRUE(TestFixture::make("a b # comment", compile_options_bits::Extended).match(text<TestFixture::utf>("ab")));
		EXPECT_TRUE(TestFixture::make("a.c", compile_options_bits::Literal).match(text<TestFixture::utf>("xa.c")));
		EXPECT_FALSE(TestFixture::make("a.c", compile_options_bits::Literal).match(text<TestFixture::utf>("abc")));

		const auto both = TestFixture::make("^B", compile_options_bits::Caseless | compile_options_bits::Multiline);
		EXPECT_TRUE(both.match(text<TestFixture::utf>("a\nb")));
	}

#pragma endregion

#pragma region MATCH_AT

	TYPED_TEST(regex_tests, match_at_requires_match_at_offset) {
		const auto expression = TestFixture::make("\\d+");
		EXPECT_TRUE(expression.match_at(text<TestFixture::utf>("aa2"), 2));
		EXPECT_FALSE(expression.match_at(text<TestFixture::utf>("aa2"), 1));
		EXPECT_FALSE(expression.match_at(text<TestFixture::utf>("aa2")));
		EXPECT_TRUE(expression.match_at(text<TestFixture::utf>("12a")));
	}

	TYPED_TEST(regex_tests, match_at_with_result) {
		const auto expression = TestFixture::make("\\d+");
		typename TestFixture::result_type result;

		EXPECT_TRUE(expression.match_at(text<TestFixture::utf>("aa2"), result, 2));
		EXPECT_TRUE(result.has_value());
		EXPECT_EQ(result.get_search_offset(), 2u);
		EXPECT_EQ(result.get_result_value(), TestFixture::s("2"));
		EXPECT_EQ(result.get_result_global_offset(), 2u);
		EXPECT_EQ(result.get_result_relative_offset(), 0u);

		// no match at the offset: a result without error and without value
		EXPECT_FALSE(expression.match_at(text<TestFixture::utf>("aa2"), result, 1));
		EXPECT_TRUE(result.has_result());
		EXPECT_FALSE(result.has_error());
		EXPECT_FALSE(result.has_value());
		EXPECT_EQ(result.get_search_offset(), 1u);
		EXPECT_EQ(result.get_result_value(), TestFixture::s(""));
		EXPECT_EQ(result.get_result_global_offset(), TestFixture::result_type::bad_offset);
		EXPECT_EQ(result.get_result_relative_offset(), TestFixture::result_type::bad_offset);

		// other errors are kept
		EXPECT_FALSE(expression.match_at(text<TestFixture::utf>("aa2"), result, 10));
		EXPECT_EQ(result.get_error_code(), error_codes::BadOffset);
	}

	TYPED_TEST(regex_tests, match_at_keeps_named_groups_without_value) {
		const auto expression = TestFixture::make("(?<digit>\\d)");
		typename TestFixture::result_type result;
		EXPECT_FALSE(expression.match_at(text<TestFixture::utf>("a1"), result));
		EXPECT_FALSE(result.has_sub_value(TestFixture::s("digit")));
		EXPECT_EQ(result.get_sub_result_size(TestFixture::s("digit")), 0u);
	}

#pragma endregion

#pragma region MATCH_ALL

	TYPED_TEST(regex_tests, match_all_finds_every_match) {
		const auto expression = TestFixture::make("\\d+");
		std::vector<typename TestFixture::result_type> results;

		EXPECT_TRUE(expression.match_all(text<TestFixture::utf>("Ala ma 23 lata i 3 koty"), results));
		ASSERT_EQ(results.size(), 2u);
		EXPECT_EQ(results[0].get_search_offset(), 0u);
		EXPECT_EQ(results[0].get_result_global_offset(), 7u);
		EXPECT_EQ(results[0].get_result_relative_offset(), 7u);
		EXPECT_EQ(results[0].get_result_value(), TestFixture::s("23"));
		EXPECT_EQ(results[1].get_search_offset(), 0u);
		EXPECT_EQ(results[1].get_result_global_offset(), 17u);
		EXPECT_EQ(results[1].get_result_relative_offset(), 17u);
		EXPECT_EQ(results[1].get_result_value(), TestFixture::s("3"));
	}

	TYPED_TEST(regex_tests, match_all_from_offset_keeps_search_offset) {
		const auto expression = TestFixture::make("(\\d)");
		std::vector<typename TestFixture::result_type> results;
		EXPECT_TRUE(expression.match_all(text<TestFixture::utf>("1a2b3"), results, 1));
		ASSERT_EQ(results.size(), 2u);
		EXPECT_EQ(results[0].get_search_offset(), 1u);
		EXPECT_EQ(results[0].get_result_relative_offset(), 1u);
		EXPECT_EQ(results[0].get_result_global_offset(), 2u);
		EXPECT_EQ(results[0].get_sub_result_global_offset(0), 2u);
		EXPECT_EQ(results[1].get_result_global_offset(), 4u);
		EXPECT_EQ(results[1].get_sub_result_value(0), TestFixture::s("3"));
	}

	// regression: an empty match never moved the offset (infinite loop)
	TYPED_TEST(regex_tests, match_all_handles_empty_matches) {
		std::vector<typename TestFixture::result_type> results;
		EXPECT_TRUE(TestFixture::make("b*").match_all(text<TestFixture::utf>("abb"), results));
		ASSERT_EQ(results.size(), 3u);
		EXPECT_EQ(results[0].get_result_global_offset(), 0u);
		EXPECT_EQ(results[0].get_result_size(), 0u);
		EXPECT_EQ(results[1].get_result_value(), TestFixture::s("bb"));
		EXPECT_EQ(results[2].get_result_global_offset(), 3u);
		EXPECT_EQ(results[2].get_result_size(), 0u);

		results.clear();
		EXPECT_TRUE(TestFixture::make("(?=b)").match_all(text<TestFixture::utf>("ab"), results));
		ASSERT_EQ(results.size(), 1u);
		EXPECT_EQ(results[0].get_result_global_offset(), 1u);

		results.clear();
		EXPECT_TRUE(TestFixture::make("").match_all(text<TestFixture::utf>(""), results));
		EXPECT_EQ(results.size(), 1u);

		// found by the fuzzer: an empty and a non-empty match at the same offset (like Perl)
		results.clear();
		EXPECT_TRUE(TestFixture::make("|b").match_all(text<TestFixture::utf>("ab"), results));
		ASSERT_EQ(results.size(), 4u);
		EXPECT_EQ(results[1].get_result_global_offset(), 1u);
		EXPECT_EQ(results[1].get_result_size(), 0u);
		EXPECT_EQ(results[2].get_result_global_offset(), 1u);
		EXPECT_EQ(results[2].get_result_value(), TestFixture::s("b"));
		EXPECT_EQ(results[3].get_result_global_offset(), 2u);
	}

	TYPED_TEST(regex_tests, match_all_skips_crlf_together) {
		std::vector<typename TestFixture::result_type> results;
		// empty matches before every character except between CR and LF
		EXPECT_TRUE(TestFixture::make("(*CRLF)x?").match_all(text<TestFixture::utf>("\r\na"), results));
		ASSERT_EQ(results.size(), 3u);
		EXPECT_EQ(results[0].get_result_global_offset(), 0u);
		EXPECT_EQ(results[1].get_result_global_offset(), 2u);
		EXPECT_EQ(results[2].get_result_global_offset(), 3u);

		results.clear();
		EXPECT_TRUE(TestFixture::make("(*LF)x?").match_all(text<TestFixture::utf>("\r\na"), results));
		EXPECT_EQ(results.size(), 4u);
	}

	// found by the fuzzer: with an explicit CR or LF in the pattern a match can start between CR and LF
	TYPED_TEST(regex_tests, match_all_finds_the_matches_of_substitute) {
		const auto subject = text<TestFixture::utf>("a\r\nb\r\r\n\nc");
			for (const std::string_view pattern : { "x*", "x*|\n", "x*|\r", "(*CRLF)x*|\n", "(*LF)x?", "|b", "\\b", "\\s*" }) {
				const auto expression = TestFixture::make(pattern);
				std::vector<typename TestFixture::result_type> results;
				EXPECT_TRUE(expression.match_all(subject, results)) << pattern;
				const auto replaced = expression.substitute(subject, TestFixture::s("<$0>"), 0, substitute_options_bits::Global);
				ASSERT_TRUE(replaced.has_value()) << pattern;
				EXPECT_EQ(results.size(), replaced->substitutions_count) << pattern;
			}

		// an empty match between CR and LF and then the LF
		std::vector<typename TestFixture::result_type> results;
		EXPECT_TRUE(TestFixture::make("(*CRLF)x*|\n").match_all(text<TestFixture::utf>("\r\n"), results));
		ASSERT_EQ(results.size(), 4u);
		EXPECT_EQ(results[1].get_result_global_offset(), 1u);
		EXPECT_EQ(results[1].get_result_size(), 0u);
		EXPECT_EQ(results[2].get_result_value(), TestFixture::s("\n"));
		EXPECT_EQ(results[3].get_result_global_offset(), 2u);
	}

	TYPED_TEST(regex_tests, match_all_returns_whether_this_call_found_matches) {
		const auto expression = TestFixture::make("\\d");
		std::vector<typename TestFixture::result_type> results;
		EXPECT_TRUE(expression.match_all(text<TestFixture::utf>("1"), results));
		EXPECT_FALSE(expression.match_all(text<TestFixture::utf>("abc"), results));
		EXPECT_EQ(results.size(), 1u);
		EXPECT_FALSE(expression.match_all(text<TestFixture::utf>("1"), results, 5));
	}

#pragma endregion

#if _PCRE2CPP_HAS_UTF8
	TEST(regex_utf8, match_all_skips_utf8_characters_after_empty_match) {
		const u8regex expression("x?", compile_options_bits::UTF);
		std::vector<u8match_result> results;
		// "ź" has 2 bytes: empty matches at 0, 2 (not inside the character) and 3
		EXPECT_TRUE(expression.match_all("\xC5\xBA"
										 "a",
		  results));
		ASSERT_EQ(results.size(), 3u);
		EXPECT_EQ(results[1].get_result_global_offset(), 2u);
		EXPECT_EQ(results[2].get_result_global_offset(), 3u);
	}

	TEST(regex_utf8, utf_mode_rejects_invalid_utf8) {
		const u8regex expression(".", compile_options_bits::UTF);
		u8match_result result;
		EXPECT_FALSE(expression.match("\xFF", result));
		EXPECT_EQ(static_cast<int>(result.get_error_code()), PCRE2_ERROR_UTF8_ERR21);
		EXPECT_EQ(result.get_error_message(), "UTF-8 error: illegal byte (0xfe or 0xff)");
	}
#endif

#if _PCRE2CPP_HAS_UTF16
	TEST(regex_utf16, match_all_skips_surrogate_pairs_after_empty_match) {
		const u16regex expression(u"x?", compile_options_bits::UTF);
		std::vector<u16match_result> results;
		EXPECT_TRUE(expression.match_all(u"\xD83D\xDE00", results));
		ASSERT_EQ(results.size(), 2u);
		EXPECT_EQ(results[1].get_result_global_offset(), 2u);
	}
#endif

#if _PCRE2CPP_HAS_UTF32
	TEST(regex_utf32, matches_characters_outside_bmp) {
		const u32regex expression(U"(?<emoji>\\x{1F600})", compile_options_bits::UTF);
		u32match_result result;
		ASSERT_TRUE(expression.match(U"a\x1F600", result));
		EXPECT_EQ(result.get_result_global_offset(), 1u);
		EXPECT_EQ(result.get_sub_result_value(U"emoji"), U"\x1F600");
	}
#endif
} // namespace pcre2cpp::test
