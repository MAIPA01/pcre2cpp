// basic_regex::substitute and basic_substitute_result: replacements, options, errors and substitution callouts.
#include <pch.hpp>

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace pcre2cpp::test {
	template<class T>
	class substitute_tests : public ::testing::Test {
	protected:
		static constexpr utf_type utf = T::value;
		using regex_type			  = basic_regex<utf>;
		using context_type			  = basic_match_context<utf>;
		using string_type			  = string_t<utf>;

		[[nodiscard]] static regex_type make(const std::string_view pattern,
		  const compile_options opts = compile_options_bits::None) {
			return regex_type(str<utf>(pattern), opts);
		}

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<utf>(ascii); }

		/// @brief Substitutes and returns the new text as UTF-8 (or "error: <message>").
		[[nodiscard]] static std::string sub(const std::string_view pattern, const std::string_view text,
		  const std::string_view replacement, const substitute_options sopts = substitute_options_bits::None) {
			const auto result = make(pattern).substitute(s(text), s(replacement), 0, sopts);
			return result ? utf8(result->value) : "error: " + utf8(result.error().get_message());
		}
	};

	TYPED_TEST_SUITE(substitute_tests, all_utf_types, utf_type_names);

	TYPED_TEST(substitute_tests, first_and_all_matches) {
		const auto expression = TestFixture::make("\\d+");
		const auto first	  = expression.substitute(TestFixture::s("a1b22c"), TestFixture::s("#"));
		ASSERT_TRUE(first.has_value());
		EXPECT_EQ(first->value, TestFixture::s("a#b22c"));
		EXPECT_EQ(first->substitutions_count, 1u);

		const auto all = expression.substitute(TestFixture::s("a1b22c"), TestFixture::s("#"), 0, substitute_options_bits::Global);
		EXPECT_EQ(all->value, TestFixture::s("a#b#c"));
		EXPECT_EQ(all->substitutions_count, 2u);

		const auto from_offset =
		  expression.substitute(TestFixture::s("1a2"), TestFixture::s("#"), 1, substitute_options_bits::Global);
		EXPECT_EQ(from_offset->value, TestFixture::s("1a#"));

		const auto anchored = expression.substitute(TestFixture::s("a1"), TestFixture::s("#"), 0, substitute_options_bits::None,
		  match_options_bits::Anchored);
		EXPECT_EQ(anchored->value, TestFixture::s("a1"));
		EXPECT_EQ(anchored->substitutions_count, 0u);
	}

	TYPED_TEST(substitute_tests, groups_in_replacement) {
		EXPECT_EQ(TestFixture::sub("(\\w+)@(\\w+)", "me@host", "$2 at $1"), "host at me");
		EXPECT_EQ(TestFixture::sub("(?<user>\\w+)@(?<host>\\w+)", "me@host", "${host}/${user}"), "host/me");
		EXPECT_EQ(TestFixture::sub("b", "abc", "[$&]"), "a[b]c");
		EXPECT_EQ(TestFixture::sub("b", "abc", "$$"), "a$c");
		EXPECT_EQ(TestFixture::sub("x", "abc", "y"), "abc") << "no match: the text is unchanged";
		EXPECT_EQ(TestFixture::sub("", "", "y"), "y");
	}

	TYPED_TEST(substitute_tests, options) {
		EXPECT_EQ(TestFixture::sub("(\\w+)", "ab cd", "\\U$1", substitute_options_bits::Extended), "AB cd");
		EXPECT_EQ(TestFixture::sub("(a)|b", "b", "${1:+yes:no}", substitute_options_bits::Extended), "no");
		EXPECT_EQ(TestFixture::sub("(a)|b", "b", "[$1]", substitute_options_bits::UnsetEmpty), "[]");
		EXPECT_EQ(TestFixture::sub("a", "a", "[$9]", substitute_options_bits::UnknownUnset | substitute_options_bits::UnsetEmpty),
		  "[]");
		EXPECT_EQ(TestFixture::sub("(a)", "a", "$1$$", substitute_options_bits::Literal), "$1$$");
		EXPECT_EQ(TestFixture::sub("\\d", "a1b2", "<$0>",
					substitute_options_bits::Global | substitute_options_bits::ReplacementOnly),
		  "<1><2>");
	}

	TYPED_TEST(substitute_tests, errors) {
		EXPECT_EQ(TestFixture::sub("(a)|b", "b", "[$1]").rfind("error: ", 0), 0u);
		const auto unset = TestFixture::make("(a)|b").substitute(TestFixture::s("b"), TestFixture::s("[$1]"));
		ASSERT_FALSE(unset.has_value());
		EXPECT_EQ(unset.error().code, error_codes::Unset);

		const auto unknown = TestFixture::make("a").substitute(TestFixture::s("a"), TestFixture::s("$9"));
		EXPECT_EQ(unknown.error().code, error_codes::NoSubstring);

		// syntax errors have the offset in the replacement
		const auto syntax = TestFixture::make("a").substitute(TestFixture::s("a"), TestFixture::s("ab${1"));
		ASSERT_FALSE(syntax.has_value());
		EXPECT_EQ(syntax.error().code, error_codes::RepMissingBrace);
		EXPECT_EQ(syntax.error().offset, 5u);
		EXPECT_EQ(utf8(syntax.error().get_message()).rfind("error at 5 ", 0), 0u) << utf8(syntax.error().get_message());

		const auto bad_offset = TestFixture::make("a").substitute(TestFixture::s("a"), TestFixture::s("b"), 5);
		EXPECT_EQ(bad_offset.error().code, error_codes::BadOffset);
		EXPECT_EQ(bad_offset.error().offset, basic_error<TestFixture::utf>::bad_offset);
	}

	TYPED_TEST(substitute_tests, output_grows) {
		const auto replacement = std::string(50, 'x');
		const auto result = TestFixture::make(".").substitute(TestFixture::s(std::string(100, 'a')), TestFixture::s(replacement),
		  0, substitute_options_bits::Global);
		EXPECT_EQ(result->substitutions_count, 100u);
		EXPECT_EQ(result->value.size(), 5000u);
	}

	TYPED_TEST(substitute_tests, empty_views) {
		const typename TestFixture::regex_type::string_view_type null_view;
		const auto result = TestFixture::make("^").substitute(null_view, null_view);
		ASSERT_TRUE(result.has_value());
		EXPECT_TRUE(result->value.empty());
		EXPECT_EQ(result->substitutions_count, 1u);
	}

	// a regex keeps no match: substitute_options_bits::Matched is a wrong use
	TYPED_TEST(substitute_tests, matched_option_is_a_wrong_use) {
		const auto expression = TestFixture::make("\\d+");
		const auto text		  = TestFixture::s("a12b3");
		const auto substitute = [&]() -> auto {
			return expression.substitute(text, TestFixture::s("<$0>"), 2, substitute_options_bits::Matched);
		};
		typename TestFixture::regex_type::substitute_result_type result;
		PCRE2CPP_EXPECT_MISUSE(result = substitute(), "Matched needs a match");
		EXPECT_EQ(result.error().code, error_codes::Null);
	}

	// substitute with a match: like substitute_options_bits::Matched of the C API
	TYPED_TEST(substitute_tests, match_found_before) {
		auto expression	   = TestFixture::make("(\\d+)");
		const auto subject = text<TestFixture::utf>("a1 b22 c333");
		std::vector<typename TestFixture::regex_type::match_result_type> all;
		ASSERT_TRUE(expression.match_all(subject, all));
		EXPECT_EQ(expression.substitute(all[1], TestFixture::s("<$1>"))->value, TestFixture::s("a1 b<22> c333"));
		const auto global = expression.substitute(all[1], TestFixture::s("<$1>"), substitute_options_bits::Global);
		EXPECT_EQ(global->value, TestFixture::s("a1 b<22> c<333>"));
		EXPECT_EQ(global->substitutions_count, 2u);
			for (const auto& match : expression.matches(subject)) {
					if (match == TestFixture::s("333")) {
						EXPECT_EQ(expression.substitute(match, TestFixture::s("[$0]"))->value, TestFixture::s("a1 b22 c[333]"));
					}
			}
		typename TestFixture::regex_type::match_result_type at;
		ASSERT_TRUE(expression.match_at(subject, at, 1));
		EXPECT_EQ(expression.substitute(at, TestFixture::s("#"))->value, TestFixture::s("a# b22 c333"));

		// the same pattern after JIT compiling, another pattern, a result without a match
		static_cast<void>(expression.jit_compile());
		EXPECT_EQ(expression.substitute(all[0], TestFixture::s("#"))->value, TestFixture::s("a# b22 c333"));
		EXPECT_EQ(TestFixture::make("\\d").substitute(all[0], TestFixture::s("#")).error().code, error_codes::DiffSubsPattern);
		typename TestFixture::regex_type::match_result_type failed;
		EXPECT_FALSE(expression.match(text<TestFixture::utf>("x"), failed));
		EXPECT_EQ(expression.substitute(failed, TestFixture::s("#")).error().code, error_codes::NoMatch);
		EXPECT_EQ(expression.substitute(typename TestFixture::regex_type::match_result_type(), TestFixture::s("#")).error().code,
		  error_codes::NoMatch);
	}

	TYPED_TEST(substitute_tests, substitute_callout) {
		auto expression = TestFixture::make("(\\d)(x)?");
		std::vector<uint32_t> numbers;
		typename TestFixture::context_type context;
		context.set_substitute_callout([&](const basic_substitute_callout_block<TestFixture::utf>& block) -> int {
			numbers.push_back(block.get_substitution_number());
			EXPECT_EQ(block.get_input(), TestFixture::s("a1b2c3d4"));
			EXPECT_EQ(block.get_replacement(), TestFixture::s(std::string(40, '#')));
			EXPECT_EQ(block.get_output().size(), block.get_replacement_offset() + 40);
			EXPECT_EQ(block.get_result_value().size(), 1u);
			EXPECT_EQ(block.get_result_global_offset(), (2 * static_cast<size_t>(block.get_substitution_number())) - 1);
			EXPECT_TRUE(block.has_sub_value(0));
			EXPECT_EQ(block.get_sub_result_value(0), block.get_result_value());
			EXPECT_EQ(block.get_sub_result_global_offset(0), block.get_result_global_offset());
			EXPECT_FALSE(block.has_sub_value(1));
			EXPECT_EQ(block.get_sub_result_global_offset(1), basic_substitute_callout_block<TestFixture::utf>::bad_offset);
			EXPECT_TRUE(block.get_sub_result_value(1).empty());
			EXPECT_LE(block.get_sub_results_count(), 2u);
			EXPECT_EQ(block.get_native().subscount, block.get_substitution_number());
			// 2: keep the match, 3: stop
			return block.get_substitution_number() == 2 ? 1 : block.get_substitution_number() == 3 ? -1 : 0;
		});
		expression.set_match_context(context);
		const std::string replacement(40, '#');
		const auto result =
		  expression.substitute(TestFixture::s("a1b2c3d4"), TestFixture::s(replacement), 0, substitute_options_bits::Global);
		ASSERT_TRUE(result.has_value());
		const std::vector<uint32_t> expected_numbers { 1, 2, 3 };
		EXPECT_EQ(numbers, expected_numbers) << "every callout is called once";
		EXPECT_EQ(result->value, TestFixture::s("a1b2c3d4").replace(1, 1, TestFixture::s(replacement)));
		EXPECT_EQ(result->substitutions_count, 3u);
	}

	TYPED_TEST(substitute_tests, substitute_case_callout) {
		auto expression = TestFixture::make("(\\w+)");
		typename TestFixture::context_type context;
		std::vector<substitute_case> operations;
		context.set_substitute_case_callout(
		  [&](const typename TestFixture::regex_type::string_view_type input,
			const substitute_case operation) -> std::optional<typename TestFixture::string_type> {
			  operations.push_back(operation);
				  if (input == TestFixture::s("bad")) { return std::nullopt; }
			  return TestFixture::s("<") + typename TestFixture::string_type(input) + TestFixture::s(">");
		  }
		);
		expression.set_match_context(context);
		const auto result =
		  expression.substitute(TestFixture::s("ab"), TestFixture::s("\\U$1"), 0, substitute_options_bits::Extended);
		EXPECT_EQ(result->value, TestFixture::s("<ab>"));
		ASSERT_FALSE(operations.empty());
		EXPECT_EQ(operations.front(), substitute_case::Upper);

		const auto error =
		  expression.substitute(TestFixture::s("bad"), TestFixture::s("\\L$1"), 0, substitute_options_bits::Extended);
		EXPECT_EQ(error.error().code, error_codes::ReplaceCase);
	}

	TYPED_TEST(substitute_tests, exception_of_substitute_callouts_is_rethrown) {
		auto expression = TestFixture::make("a");
		typename TestFixture::context_type context;
		context.set_substitute_callout([](const basic_substitute_callout_block<TestFixture::utf>&) -> int {
			throw std::runtime_error("callout");
		});
		expression.set_match_context(context);
		EXPECT_THROW(static_cast<void>(expression.substitute(TestFixture::s("a"), TestFixture::s("b"))), std::runtime_error);

		typename TestFixture::context_type case_context;
		case_context.set_substitute_case_callout([](typename TestFixture::regex_type::string_view_type,
												   substitute_case) -> std::optional<typename TestFixture::string_type> {
			throw std::runtime_error("case");
		});
		expression.set_match_context(case_context);
		EXPECT_THROW(static_cast<void>(expression.substitute(TestFixture::s("a"), TestFixture::s("\\U$0"), 0,
					   substitute_options_bits::Extended)),
		  std::runtime_error);
	}
} // namespace pcre2cpp::test
