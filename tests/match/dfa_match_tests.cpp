// basic_regex::dfa_match and basic_dfa_match_result: all matches at one offset, shortest, partial and restart.
#include <pch.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace pcre2cpp::test {
	template<class T>
	class dfa_match_tests : public ::testing::Test {
	protected:
		static constexpr utf_type utf = T::value;
		using regex_type			  = basic_regex<utf>;
		using result_type			  = basic_dfa_match_result<utf>;
		using string_type			  = string_t<utf>;

		[[nodiscard]] static regex_type make(const std::string_view pattern,
		  const compile_options opts = compile_options_bits::None) {
			return regex_type(str<utf>(pattern), opts);
		}

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<utf>(ascii); }
	};

	TYPED_TEST_SUITE(dfa_match_tests, all_utf_types, utf_type_names);

	TYPED_TEST(dfa_match_tests, finds_every_match_at_first_offset) {
		// without auto-possessification a+ can match 1, 2 or 3 characters (a++ only 3)
		const auto expression = TestFixture::make("a+", compile_options_bits::NoAutoPossess);
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.dfa_match(text<TestFixture::utf>("xxaaab"), result, 1));
		EXPECT_FALSE(result.has_error());
		EXPECT_TRUE(result.has_result());
		EXPECT_TRUE(result.has_value());
		EXPECT_EQ(result.get_search_offset(), 1u);
		EXPECT_EQ(result.get_result_global_offset(), 2u);
		EXPECT_EQ(result.get_result_relative_offset(), 1u);
		EXPECT_EQ(result.get_matches_count(), 3u);
		EXPECT_EQ(result.get_result_value(), TestFixture::s("aaa"));
		EXPECT_EQ(result.get_result_size(), 3u);
		const std::vector<size_t> expected_sizes { 3, 2, 1 };
		EXPECT_EQ(result.get_matches_sizes(), expected_sizes);
		EXPECT_EQ(result.get_match_value(1), TestFixture::s("aa"));
		EXPECT_EQ(result.get_match_size(2), 1u);
		EXPECT_EQ(result.get_match_size(3), 0u) << "out of range";
		EXPECT_TRUE(result.get_match_value(3).empty());
		const std::vector<typename TestFixture::regex_type::string_view_type> expected_values { text<TestFixture::utf>("aaa"),
			text<TestFixture::utf>("aa"), text<TestFixture::utf>("a") };
		EXPECT_EQ(result.get_matches_values(), expected_values);
		EXPECT_TRUE(result.get_error_message().empty());
	}

	TYPED_TEST(dfa_match_tests, alternatives_of_different_lengths) {
		typename TestFixture::result_type result;
		ASSERT_TRUE(TestFixture::make("<.*>").dfa_match(text<TestFixture::utf>("<a> <b>"), result));
		const std::vector<typename TestFixture::regex_type::string_view_type> expected_values { text<TestFixture::utf>("<a> <b>"),
			text<TestFixture::utf>("<a>") };
		EXPECT_EQ(result.get_matches_values(), expected_values);
	}

	TYPED_TEST(dfa_match_tests, shortest) {
		typename TestFixture::result_type result;
		ASSERT_TRUE(TestFixture::make("a+", compile_options_bits::NoAutoPossess)
			.dfa_match(text<TestFixture::utf>("aaa"), result, 0, dfa_match_options_bits::Shortest));
		EXPECT_EQ(result.get_matches_count(), 1u);
		EXPECT_EQ(result.get_result_value(), TestFixture::s("a"));
	}

	TYPED_TEST(dfa_match_tests, more_matches_than_initial_pairs) {
		typename TestFixture::result_type result;
		ASSERT_TRUE(TestFixture::make("a*", compile_options_bits::NoAutoPossess)
			.dfa_match(text<TestFixture::utf>(std::string(40, 'a')), result));
		EXPECT_EQ(result.get_matches_count(), 41u) << "including the empty match";
		EXPECT_EQ(result.get_match_size(40), 0u);
		// the enlarged match data is kept
		ASSERT_TRUE(TestFixture::make("a*", compile_options_bits::NoAutoPossess).dfa_match(text<TestFixture::utf>("aa"), result));
		EXPECT_EQ(result.get_matches_count(), 3u);
	}

	TYPED_TEST(dfa_match_tests, workspace_grows) {
		// many parallel states need a larger workspace than the initial one
		std::string pattern;
			for (int i = 0; i != 200; ++i) { pattern += "(?:a|ab|abc)?"; }
		const auto expression = TestFixture::make(pattern + "x");
		typename TestFixture::result_type result;
		std::string subject;
			for (int i = 0; i != 100; ++i) { subject += "abc"; }
		EXPECT_TRUE(expression.dfa_match(text<TestFixture::utf>(subject + "x"), result)) << utf8(result.get_error_message());
		EXPECT_TRUE(expression.dfa_match(text<TestFixture::utf>(subject + "x"))) << "the workspace of the thread grows too";
		EXPECT_FALSE(expression.dfa_match(text<TestFixture::utf>(subject)));
	}

	TYPED_TEST(dfa_match_tests, no_match_and_errors) {
		typename TestFixture::result_type result;
		EXPECT_FALSE(TestFixture::make("z").dfa_match(text<TestFixture::utf>("abc"), result));
		EXPECT_EQ(result.get_error_code(), match_error_codes::NoMatch);
		EXPECT_FALSE(result.has_value());
		EXPECT_FALSE(result.has_result());
		EXPECT_EQ(result.get_matches_count(), 0u);
		EXPECT_EQ(result.get_result_global_offset(), TestFixture::result_type::bad_offset);
		EXPECT_EQ(result.get_result_relative_offset(), TestFixture::result_type::bad_offset);
		EXPECT_EQ(result.get_search_offset(), TestFixture::result_type::bad_offset);
		EXPECT_TRUE(result.get_result_value().empty());
		EXPECT_TRUE(result.get_matches_sizes().empty());
		EXPECT_FALSE(result.get_error_message().empty());

		// back references are not supported by the DFA algorithm
		EXPECT_FALSE(TestFixture::make("(a)\\1").dfa_match(text<TestFixture::utf>("aa"), result));
		EXPECT_EQ(result.get_error_code(), match_error_codes::DfaUItem);
		EXPECT_FALSE(TestFixture::make("a").dfa_match(text<TestFixture::utf>("a"), 5));
	}

	TYPED_TEST(dfa_match_tests, partial_match_and_restart) {
		const auto expression = TestFixture::make("abc");
		typename TestFixture::result_type result;
		EXPECT_FALSE(expression.dfa_match(text<TestFixture::utf>("xab"), result, 0, dfa_match_options_bits::PartialHard));
		EXPECT_EQ(result.get_error_code(), match_error_codes::Partial);
		ASSERT_TRUE(expression.dfa_match(
		  text<TestFixture::utf>("c"), result, 0, dfa_match_options_bits::PartialHard | dfa_match_options_bits::Restart
		)) << utf8(result.get_error_message());
		EXPECT_EQ(result.get_result_value(), TestFixture::s("c")) << "the offsets are in the new text";

		// the partial match of another pattern cannot be continued
		EXPECT_FALSE(expression.dfa_match(text<TestFixture::utf>("xab"), result, 0, dfa_match_options_bits::PartialHard));
		EXPECT_FALSE(TestFixture::make("abd").dfa_match(text<TestFixture::utf>("c"), result, 0,
		  dfa_match_options_bits::PartialHard | dfa_match_options_bits::Restart));
		EXPECT_EQ(result.get_error_code(), match_error_codes::DfaBadRestart);
	}

	TYPED_TEST(dfa_match_tests, restart_without_partial_match) {
		typename TestFixture::result_type result;
		EXPECT_FALSE(TestFixture::make("abc").dfa_match(text<TestFixture::utf>("c"), result, 0, dfa_match_options_bits::Restart));
		EXPECT_EQ(result.get_error_code(), match_error_codes::DfaBadRestart);
		EXPECT_FALSE(TestFixture::make("abc").dfa_match(text<TestFixture::utf>("c"), 0, dfa_match_options_bits::Restart));
	}

	TYPED_TEST(dfa_match_tests, copies_have_own_workspace) {
		const auto expression = TestFixture::make("a+");
		EXPECT_TRUE(expression.dfa_match(text<TestFixture::utf>("aa")));
		auto copy = expression;
		EXPECT_TRUE(copy.dfa_match(text<TestFixture::utf>("a")));
		copy = expression;
		EXPECT_TRUE(copy.dfa_match(text<TestFixture::utf>("a")));
	}

	TYPED_TEST(dfa_match_tests, default_result) {
		const typename TestFixture::result_type result;
		EXPECT_FALSE(result.has_error());
		EXPECT_TRUE(result.has_result());
		EXPECT_FALSE(result.has_value());
		EXPECT_EQ(result.get_error_code(), match_error_codes::None);
		const typename TestFixture::result_type error(match_error_codes::Null);
		EXPECT_TRUE(error.has_error());
	}

#if _PCRE2CPP_HAS_EXCEPTIONS
	TYPED_TEST(dfa_match_tests, throw_error) {
		typename TestFixture::result_type result;
		EXPECT_FALSE(TestFixture::make("z").dfa_match(text<TestFixture::utf>("a"), result));
		EXPECT_THROW(result.throw_error(), basic_match_result_exception<TestFixture::utf>);
		ASSERT_TRUE(TestFixture::make("a").dfa_match(text<TestFixture::utf>("a"), result));
		EXPECT_NO_THROW(result.throw_error());
	}
#endif
} // namespace pcre2cpp::test
