// Edge cases of searches: \K before the offset or after the end, results used again by other patterns and ranges,
// growing DFA data, default and moved objects.
#include <pch.hpp>

#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace pcre2cpp::test {
	template<class T>
	class edge_cases_tests : public ::testing::Test {
	protected:
		static constexpr utf_type utf = T::value;
		using regex_type			  = basic_regex<utf>;
		using result_type			  = basic_match_result<utf>;
		using dfa_result_type		  = basic_dfa_match_result<utf>;
		using string_type			  = string_t<utf>;

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<utf>(ascii); }

		[[nodiscard]] static auto t(const std::string_view ascii) { return text<utf>(ascii); }

		/// @brief Regex with \K in lookarounds.
		[[nodiscard]] static regex_type with_lookaround_k(const std::string_view pattern) {
			compile_context context;
			context.set_extra_options(extra_compile_options_bits::AllowLookaroundBSK);
			return regex_type(s(pattern), compile_options_bits::None, context);
		}
	};

	TYPED_TEST_SUITE(edge_cases_tests, all_utf_types, utf_type_names);

	TYPED_TEST(edge_cases_tests, k_before_the_offset) {
		// the match starts before the search offset and ends at it: the next search goes on like pcre2_next_match
		const auto expression = TestFixture::with_lookaround_k("(?<=\\Ka)");
		const auto subject	  = TestFixture::t("aab");
		std::vector<typename TestFixture::result_type> all;
		EXPECT_TRUE(expression.match_all(subject, all));
		size_t ranged = 0;
			for (const auto& match : expression.matches(subject)) {
				EXPECT_EQ(match.get_result_size(), 1u);
				++ranged;
			}
		EXPECT_EQ(ranged, all.size());
		// pcre2_substitute does not support such matches
		EXPECT_FALSE(expression.substitute(subject, TestFixture::s("<$0>"), 0, substitute_options_bits::Global).has_value());
	}

	TYPED_TEST(edge_cases_tests, k_after_the_end) {
		// \K in a lookahead sets the start after the end: such a match has no value and ends the search
		const auto expression = TestFixture::with_lookaround_k("(?=ab\\K)");
		const auto subject	  = TestFixture::t("xab");
		std::vector<typename TestFixture::result_type> all;
		EXPECT_FALSE(expression.match_all(subject, all));
		auto range = expression.matches(subject);
		EXPECT_EQ(range.begin(), range.end());
		// the same error as in pcre2_substitute
		EXPECT_EQ(range.get_error_code(), error_codes::BadSubsPattern);
		const auto keep = [](const auto& match) { return match.get_result_value(); };
		EXPECT_TRUE(expression.replace(subject, keep) == error_codes::BadSubsPattern);
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(subject, result));
		EXPECT_EQ(result.get_result_size(), 0u) << "the end is not before the start";
		EXPECT_EQ(result.get_result_global_offset(), 3u);
	}

	TYPED_TEST(edge_cases_tests, k_before_the_previous_match) {
		const auto expression = TestFixture::with_lookaround_k("(?<=\\Ka)b|a");
		const auto subject	  = TestFixture::t("abab");
		// a wrong text is never returned
		EXPECT_TRUE(expression.replace(subject, [](const auto& match) { return match.get_result_value(); }) ==
					error_codes::BadSubsPattern);
		size_t size = 0;
			for (const auto part : expression.split(subject)) { size += part.size(); }
		EXPECT_EQ(size, 0u) << "every character is in a separator";
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(subject, result, 1));
		EXPECT_EQ(result.get_result_global_offset(), 0u);
		EXPECT_EQ(result.get_result_relative_offset(), TestFixture::result_type::bad_offset) << "before the search offset";
	}

	TYPED_TEST(edge_cases_tests, group_in_a_lookbehind) {
		const typename TestFixture::regex_type expression(TestFixture::s("(?<=(?<before>a))b"));
		const auto subject = TestFixture::t("xab");
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(subject, result));
		EXPECT_TRUE(result.has_sub_value(0));
		EXPECT_EQ(result.get_sub_result_value(TestFixture::s("before")), TestFixture::s("a"));
		EXPECT_EQ(result.get_sub_result_global_offset(0), 1u);
		EXPECT_EQ(result.get_sub_result_relative_offset(0), 1u);
		EXPECT_EQ(result.get_sub_result_in_result_offset(0), TestFixture::result_type::bad_offset) << "before the match";
		EXPECT_EQ(result.get_sub_result(0).relative_offset, TestFixture::result_type::bad_offset);
		EXPECT_EQ(result.get_sub_result(0).size, 1u);
		EXPECT_EQ(expression.substitute(subject, TestFixture::s("<$1>"))->value, TestFixture::s("xa<a>"));
		// a group before the search offset
		ASSERT_TRUE(expression.match(subject, result, 2));
		EXPECT_EQ(result.get_sub_result_value(0), TestFixture::s("a"));
		EXPECT_EQ(result.get_sub_result_relative_offset(0), TestFixture::result_type::bad_offset);
	}

	TYPED_TEST(edge_cases_tests, error_during_a_replacement_is_returned) {
		// the first match is found, the second search exceeds the limit
		typename TestFixture::regex_type expression(TestFixture::s("(a+)+$|x"));
		basic_match_context<TestFixture::utf> context;
		context.set_match_limit(50);
		expression.set_match_context(context);
		const auto subject = TestFixture::t("x aaaaaaaaaaaaaaaaaaaaaaab x");
		const auto hash	   = [](const auto&) { return TestFixture::s("#"); };
		EXPECT_TRUE(expression.replace(subject, hash) == error_codes::MatchLimit);
		EXPECT_TRUE(expression.replace(TestFixture::t("x"), hash) == TestFixture::s("#"));
		EXPECT_TRUE(expression.replace(TestFixture::t("x"), hash, 5) == error_codes::BadOffset);

		// a match found without the limit is searched again with it
		typename TestFixture::result_type found;
		const typename TestFixture::regex_type unlimited(TestFixture::s("(a+)+$|x"));
		const auto last = TestFixture::t("aab aab aab aaaaab aaaaa");
		ASSERT_TRUE(unlimited.match(last, found));
		EXPECT_TRUE(expression.substitute(found, TestFixture::s("#")) == error_codes::MatchLimit);
	}

	TYPED_TEST(edge_cases_tests, copy_of_a_started_split) {
		const typename TestFixture::regex_type expression(TestFixture::s(","));
		const auto subject = TestFixture::t("1,2,3");
		auto parts		   = std::make_unique<basic_split_range<TestFixture::utf>>(expression.split(subject));
		auto part		   = parts->begin();
		++part;
		EXPECT_EQ(*part, TestFixture::s("2"));
		auto copy = *parts;
		parts.reset();
		auto copied = copy.begin();
		EXPECT_EQ(*copied, TestFixture::s("2"));
		++copied;
		EXPECT_EQ(*copied, TestFixture::s("3"));
		++copied;
		EXPECT_EQ(copied, copy.end());
	}

	TYPED_TEST(edge_cases_tests, substitution_in_a_substitute_callout) {
		typename TestFixture::regex_type outer(TestFixture::s("a"));
		const typename TestFixture::regex_type inner(TestFixture::s("b"));
		const auto subject = TestFixture::t("a-a-a");
		size_t calls	   = 0;
		basic_match_context<TestFixture::utf> context;
		context.set_substitute_callout([&](const auto& block) -> int {
			EXPECT_EQ(block.get_input(), subject);
			EXPECT_TRUE(inner.substitute(TestFixture::t("b"), TestFixture::s("c")).has_value());
			++calls;
			return 0;
		});
		outer.set_match_context(context);
		EXPECT_EQ(outer.substitute(subject, TestFixture::s("#"), 0, substitute_options_bits::Global)->value,
		  TestFixture::s("#-#-#"));
		EXPECT_EQ(calls, 3u);
	}

	TYPED_TEST(edge_cases_tests, results_used_again) {
		const typename TestFixture::regex_type digits(TestFixture::s("(\\d)"));
		const typename TestFixture::regex_type letters(TestFixture::s("([a-z])"));
		const auto subject = TestFixture::t("a1");

		// a result of a range keeps its match data, a match into it copies the offsets
		typename TestFixture::result_type kept;
			for (const auto& match : digits.matches(subject)) { kept = match; }
		ASSERT_TRUE(letters.match(subject, kept));
		EXPECT_EQ(kept.get_sub_result_value(0), TestFixture::s("a"));
		EXPECT_EQ(kept.get_text(), subject);

		// a DFA result of another pattern, and a shared one, get a new state
		typename TestFixture::dfa_result_type dfa;
		EXPECT_TRUE(digits.dfa_match(subject, dfa));
		const auto shared = dfa;
		EXPECT_TRUE(letters.dfa_match(subject, dfa));
		EXPECT_EQ(dfa.get_result_value(), TestFixture::s("a"));
		EXPECT_EQ(shared.get_result_value(), TestFixture::s("1"));
		EXPECT_EQ(dfa.get_match_size(5), 0u);

		// a restart of a shared partial result continues its workspace
		const typename TestFixture::regex_type abc(TestFixture::s("abc"));
		typename TestFixture::dfa_result_type partial;
		EXPECT_FALSE(abc.dfa_match(TestFixture::t("ab"), partial, 0, dfa_match_options_bits::PartialHard));
		auto copy = partial;
		EXPECT_TRUE(abc.dfa_match(TestFixture::t("c"), copy, 0,
		  dfa_match_options_bits::PartialHard | dfa_match_options_bits::Restart));
	}

	TYPED_TEST(edge_cases_tests, growing_dfa_data) {
		// more matches than the initial pairs of the match data
		const typename TestFixture::regex_type expression(TestFixture::s("(?:a|b)*c?"));
		typename TestFixture::dfa_result_type result;
		ASSERT_TRUE(expression.dfa_match(TestFixture::t(std::string(40, 'a')), result));
		EXPECT_EQ(result.get_matches_count(), 41u);
		EXPECT_EQ(result.get_match_size(40), 0u);
	}

	TYPED_TEST(edge_cases_tests, default_and_moved_objects) {
		typename TestFixture::regex_type expression(TestFixture::s("a"));
		const auto moved = std::move(expression);
		// NOLINTBEGIN(bugprone-use-after-move,clang-analyzer-cplusplus.Move): a moved regex is invalid
		EXPECT_FALSE(expression.is_valid());
		EXPECT_EQ(expression.get_error().code, error_codes::None);
		expression.set_match_context(basic_match_context<TestFixture::utf>());
		EXPECT_FALSE(expression.match(TestFixture::t("a")));
		// NOLINTEND(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
		auto& self = expression;
		expression = self;
		EXPECT_TRUE(moved.is_valid());

		const typename TestFixture::result_type empty;
		EXPECT_TRUE(empty.get_text().empty());
		EXPECT_EQ(empty.get_sub_result_index(TestFixture::s("x")), TestFixture::result_type::bad_offset);
		typename basic_match_range<TestFixture::utf>::iterator end;
		EXPECT_EQ(end, typename basic_match_range<TestFixture::utf>::sentinel());

		auto range = moved.matches(TestFixture::t("aa"));
		auto first = range.begin();
		EXPECT_EQ(range.begin(), first) << "begin of a started range does not search again";
		auto parts = moved.split(TestFixture::t("bab"));
		static_cast<void>(parts.begin());
		EXPECT_EQ(*parts.begin(), TestFixture::s("b"));

		size_t heap_frames = 1;
		std::thread([&heap_frames]() -> void { heap_frames = TestFixture::regex_type::get_thread_heap_frames_size(); }).join();
		EXPECT_EQ(heap_frames, 0u) << "a new thread has no match data";
	}

	TYPED_TEST(edge_cases_tests, partial_soft_jit) {
		typename TestFixture::regex_type expression(TestFixture::s("abc"));
		static_cast<void>(expression.jit_compile(jit_options_bits::PartialSoft));
		typename TestFixture::result_type result;
		EXPECT_FALSE(expression.match(TestFixture::t("xab"), result, 0, match_options_bits::PartialSoft));
		EXPECT_EQ(result.get_error_code(), error_codes::Partial);
	}

	TYPED_TEST(edge_cases_tests, invalid_serialized_data) {
		std::vector<uint8_t> bytes(64, 0);
		EXPECT_FALSE(TestFixture::regex_type::get_serialized_patterns_count(bytes).has_value());
		EXPECT_FALSE(TestFixture::regex_type::deserialize(bytes).has_value());
	}
} // namespace pcre2cpp::test
