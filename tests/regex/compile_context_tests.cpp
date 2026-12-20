// compile_context: newline, \R, limits, extra options, optimization directives and the recursion guard.
#include <pch.hpp>

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace pcre2cpp::test {
	template<class T>
	class compile_context_tests : public ::testing::Test {
	protected:
		static constexpr utf_type Utf = T::Value;
		using regex_type			  = basic_regex<Utf>;
		using result_type			  = basic_match_result<Utf>;
		using string_type			  = string_t<Utf>;

		[[nodiscard]] static regex_type make(const std::string_view pattern, const compile_context& context,
		  const compile_options opts = compile_options_bits::None) {
			return regex_type(str<Utf>(pattern), opts, context);
		}

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<Utf>(ascii); }
	};

	TYPED_TEST_SUITE(compile_context_tests, all_utf_types, utf_type_names);

	TEST(compile_context, defaults_are_unset) {
		const compile_context context;
		EXPECT_FALSE(context.get_newline().has_value());
		EXPECT_FALSE(context.get_bsr().has_value());
		EXPECT_FALSE(context.get_max_pattern_length().has_value());
		EXPECT_FALSE(context.get_max_pattern_compiled_length().has_value());
		EXPECT_FALSE(context.get_max_varlookbehind().has_value());
		EXPECT_FALSE(context.get_parens_nest_limit().has_value());
		EXPECT_EQ(context.get_extra_options().value(), 0u);
		EXPECT_TRUE(context.get_optimize_directives().empty());
		EXPECT_FALSE(static_cast<bool>(context.get_recursion_guard()));
	}

	TEST(compile_context, setters_chain_and_getters_return_values) {
		compile_context context;
		context.set_newline(newline_type::Lf)
		  .set_bsr(bsr_type::AnyCrLf)
		  .set_max_pattern_length(100)
		  .set_max_pattern_compiled_length(4096)
		  .set_max_varlookbehind(10)
		  .set_parens_nest_limit(20)
		  .set_extra_options(extra_compile_options_bits::MatchWord)
		  .set_optimize(optimize_directive::AutoPossessOff)
		  .set_optimize(optimize_directive::StartOptimizeOff)
		  .set_recursion_guard([](uint32_t) -> bool { return true; });
		EXPECT_EQ(context.get_newline(), newline_type::Lf);
		EXPECT_EQ(context.get_bsr(), bsr_type::AnyCrLf);
		EXPECT_EQ(context.get_max_pattern_length(), 100u);
		EXPECT_EQ(context.get_max_pattern_compiled_length(), 4096u);
		EXPECT_EQ(context.get_max_varlookbehind(), 10u);
		EXPECT_EQ(context.get_parens_nest_limit(), 20u);
		EXPECT_EQ(context.get_extra_options().value(), PCRE2_EXTRA_MATCH_WORD);
		const std::vector<optimize_directive> expected_directives { optimize_directive::AutoPossessOff,
			optimize_directive::StartOptimizeOff };
		EXPECT_EQ(context.get_optimize_directives(), expected_directives);
		EXPECT_TRUE(static_cast<bool>(context.get_recursion_guard()));
	}

	TYPED_TEST(compile_context_tests, newline_changes_dollar) {
		compile_context context;
		context.set_newline(newline_type::Cr);
		const auto cr = TestFixture::make("^b$", context, compile_options_bits::Multiline);
		EXPECT_TRUE(cr.match(text<TestFixture::Utf>("a\rb\rc")));
		EXPECT_FALSE(cr.match(text<TestFixture::Utf>("a\nb\nc")));

		context.set_newline(newline_type::Lf);
		const auto lf = TestFixture::make("^b$", context, compile_options_bits::Multiline);
		EXPECT_TRUE(lf.match(text<TestFixture::Utf>("a\nb\nc")));
		EXPECT_FALSE(lf.match(text<TestFixture::Utf>("a\rb\rc")));
	}

	TYPED_TEST(compile_context_tests, crlf_newline_is_skipped_together_by_match_all) {
		compile_context context;
		context.set_newline(newline_type::CrLf);
		const auto expression = TestFixture::make("(?m)^", context);
		std::vector<typename TestFixture::result_type> results;
		EXPECT_TRUE(expression.match_all(text<TestFixture::Utf>("a\r\nb"), results));
		ASSERT_EQ(results.size(), 2u);
		EXPECT_EQ(results[1].get_result_global_offset(), 3u);
	}

	TYPED_TEST(compile_context_tests, bsr_limits_backslash_r) {
		compile_context context;
		context.set_bsr(bsr_type::AnyCrLf);
		const auto expression = TestFixture::make("a\\Rb", context);
		EXPECT_TRUE(expression.match(text<TestFixture::Utf>("a\r\nb")));
		EXPECT_FALSE(expression.match(text<TestFixture::Utf>("a\fb")));
		context.set_bsr(bsr_type::Unicode);
		EXPECT_TRUE(TestFixture::make("a\\Rb", context).match(text<TestFixture::Utf>("a\fb")));
	}

	TYPED_TEST(compile_context_tests, extra_options_match_word_and_line) {
		compile_context context;
		context.set_extra_options(extra_compile_options_bits::MatchWord);
		const auto word = TestFixture::make("cat", context);
		EXPECT_TRUE(word.match(text<TestFixture::Utf>("a cat here")));
		EXPECT_FALSE(word.match(text<TestFixture::Utf>("concatenate")));

		context.set_extra_options(extra_compile_options_bits::MatchLine);
		const auto line = TestFixture::make("cat", context, compile_options_bits::Multiline);
		EXPECT_TRUE(line.match(text<TestFixture::Utf>("dog\ncat\nbird")));
		EXPECT_FALSE(line.match(text<TestFixture::Utf>("a cat")));
	}

	TYPED_TEST(compile_context_tests, extra_option_bad_escape_is_literal) {
		EXPECT_FALSE(is_pattern_valid<TestFixture::Utf>(TestFixture::s("\\j")));
		compile_context context;
		context.set_extra_options(extra_compile_options_bits::BadEscapeIsLiteral);
		EXPECT_TRUE(is_pattern_valid<TestFixture::Utf>(TestFixture::s("\\j"), compile_options_bits::None, context));
		EXPECT_TRUE(TestFixture::make("\\j", context).match(text<TestFixture::Utf>("j")));
	}

	TYPED_TEST(compile_context_tests, limits_are_compile_errors) {
		compile_context context;
		context.set_max_pattern_length(3);
		EXPECT_TRUE(is_pattern_valid<TestFixture::Utf>(TestFixture::s("abc"), compile_options_bits::None, context));
		EXPECT_FALSE(is_pattern_valid<TestFixture::Utf>(TestFixture::s("abcd"), compile_options_bits::None, context));

		compile_context nest;
		nest.set_parens_nest_limit(2);
		EXPECT_TRUE(is_pattern_valid<TestFixture::Utf>(TestFixture::s("((a))"), compile_options_bits::None, nest));
		EXPECT_FALSE(is_pattern_valid<TestFixture::Utf>(TestFixture::s("(((a)))"), compile_options_bits::None, nest));

		compile_context compiled;
		compiled.set_max_pattern_compiled_length(64);
		EXPECT_FALSE(is_pattern_valid<TestFixture::Utf>(TestFixture::s(std::string(200, 'a')), compile_options_bits::None,
		  compiled));

		compile_context lookbehind;
		lookbehind.set_max_varlookbehind(2);
		EXPECT_TRUE(is_pattern_valid<TestFixture::Utf>(TestFixture::s("(?<=a{1,2})b"), compile_options_bits::None, lookbehind));
		EXPECT_FALSE(is_pattern_valid<TestFixture::Utf>(TestFixture::s("(?<=a{1,3})b"), compile_options_bits::None, lookbehind));
	}

	TYPED_TEST(compile_context_tests, optimize_directives_keep_results) {
		compile_context context;
		context.set_optimize(optimize_directive::None).set_optimize(optimize_directive::AutoPossess);
		const auto expression = TestFixture::make("a+b", context);
		EXPECT_TRUE(expression.match(text<TestFixture::Utf>("xaab")));
		context.set_optimize(optimize_directive::Full);
		EXPECT_TRUE(TestFixture::make("a+b", context).match(text<TestFixture::Utf>("xaab")));
	}

	TYPED_TEST(compile_context_tests, recursion_guard_stops_compiling) {
		std::vector<uint32_t> depths;
		compile_context context;
		context.set_recursion_guard([&depths](const uint32_t depth) -> bool {
			depths.push_back(depth);
			return depth < 2;
		});
		EXPECT_TRUE(is_pattern_valid<TestFixture::Utf>(TestFixture::s("(a)"), compile_options_bits::None, context));
		EXPECT_FALSE(depths.empty());
		EXPECT_FALSE(is_pattern_valid<TestFixture::Utf>(TestFixture::s("((a))"), compile_options_bits::None, context));
	}

	TYPED_TEST(compile_context_tests, exception_of_recursion_guard_is_rethrown) {
		compile_context context;
		context.set_recursion_guard([](uint32_t) -> bool { throw std::runtime_error("guard"); });
		EXPECT_THROW(static_cast<void>(TestFixture::make("(a)", context)), std::runtime_error);
		EXPECT_THROW(static_cast<void>(is_pattern_valid<TestFixture::Utf>(TestFixture::s("(a)"), compile_options_bits::None,
					   context)),
		  std::runtime_error);
	}

#if _PCRE2CPP_HAS_ASSERTS
	TYPED_TEST(compile_context_tests, error_of_compile_context_is_reported) {
		compile_context context;
		context.set_max_pattern_length(1);
		std::optional<typename TestFixture::regex_type> expression;
		PCRE2CPP_EXPECT_MISUSE(expression.emplace(TestFixture::make("ab", context)), std::exception, "pattern string is longer");
		ASSERT_TRUE(expression.has_value());
		EXPECT_FALSE(expression->is_valid());
		EXPECT_EQ(expression->get_error_code(), PCRE2_ERROR_PATTERN_STRING_TOO_LONG);
	}
#else
	TYPED_TEST(compile_context_tests, error_of_compile_context_is_reported) {
		compile_context context;
		context.set_max_pattern_length(1);
		EXPECT_THROW(static_cast<void>(TestFixture::make("ab", context)), basic_regex_exception<TestFixture::Utf>);
	}
#endif
} // namespace pcre2cpp::test
