// JIT: compiling a pattern to machine code, the same results as the interpreter, JIT stack.
#include <pch.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace pcre2cpp::test {
	template<class T>
	class jit_tests : public ::testing::Test {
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

		void SetUp() override {
				if (!is_jit_available()) { GTEST_SKIP() << "JIT is not available"; }
		}
	};

	TYPED_TEST_SUITE(jit_tests, all_utf_types, utf_type_names);

	TEST(jit, is_available_on_supported_cpus) {
		// the PCRE2 of the project is built with JIT where SLJIT supports the CPU (x86, ARM, ...)
#if defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(_M_ARM64)
		EXPECT_TRUE(is_jit_available());
#else
		GTEST_SKIP() << "JIT support depends on the CPU";
#endif
	}

	TYPED_TEST(jit_tests, compiled_pattern_matches_like_interpreter) {
		auto expression		   = TestFixture::make("(\\d+)-(?<word>[a-z]+)");
		const auto interpreter = expression;
		EXPECT_FALSE(expression.is_jit_compiled());
		ASSERT_TRUE(expression.jit_compile());
		EXPECT_TRUE(expression.is_jit_compiled());
		EXPECT_FALSE(interpreter.is_jit_compiled()) << "a copy keeps its pattern";

		const auto text = TestFixture::s("x 12-ab 345-cde");
		std::vector<typename TestFixture::result_type> jit_results;
		std::vector<typename TestFixture::result_type> interpreter_results;
		EXPECT_TRUE(expression.match_all(text, jit_results));
		EXPECT_TRUE(interpreter.match_all(text, interpreter_results));
		ASSERT_EQ(jit_results.size(), 2u);
		ASSERT_EQ(interpreter_results.size(), 2u);
			for (size_t i = 0; i != jit_results.size(); ++i) {
				EXPECT_EQ(jit_results[i].get_result_value(), interpreter_results[i].get_result_value());
				EXPECT_EQ(jit_results[i].get_result_global_offset(), interpreter_results[i].get_result_global_offset());
				EXPECT_EQ(jit_results[i].get_sub_result_value(TestFixture::s("word")),
				  interpreter_results[i].get_sub_result_value(TestFixture::s("word")));
			}
		// NoJIT uses the interpreter
		EXPECT_TRUE(expression.match(text, 0, match_options_bits::NoJIT));
	}

	TYPED_TEST(jit_tests, copies_share_jit_code) {
		auto expression = TestFixture::make("a+");
		ASSERT_TRUE(expression.jit_compile());
		const auto copy = expression;
		EXPECT_TRUE(copy.is_jit_compiled());
		EXPECT_TRUE(copy.match(text<TestFixture::utf>("baa")));
	}

	TYPED_TEST(jit_tests, compiled_modes_are_kept) {
		auto expression = TestFixture::make("abc");
		ASSERT_TRUE(expression.jit_compile(jit_options_bits::Complete));
		ASSERT_TRUE(expression.jit_compile(jit_options_bits::PartialHard));
		EXPECT_EQ(expression.get_jit_options(), jit_options_bits::Complete | jit_options_bits::PartialHard);
	}

	TYPED_TEST(jit_tests, partial_modes) {
		auto expression = TestFixture::make("abc");
		ASSERT_TRUE(expression.jit_compile(jit_options_bits::Complete | jit_options_bits::PartialHard));
		typename TestFixture::result_type result;
		EXPECT_FALSE(expression.match(text<TestFixture::utf>("xab"), result, 0, match_options_bits::PartialHard));
		EXPECT_EQ(result.get_error_code(), error_codes::Partial);
		EXPECT_TRUE(expression.match(text<TestFixture::utf>("xabc"), result));
	}

	TYPED_TEST(jit_tests, none_and_invalid_regex_do_not_compile) {
		auto expression = TestFixture::make("a");
		EXPECT_FALSE(expression.jit_compile(jit_options_bits::None));
		EXPECT_FALSE(expression.is_jit_compiled());
	}

	TYPED_TEST(jit_tests, jit_stack_of_match_context) {
		// every repetition of a group with a capture needs space on the JIT stack
		auto expression = TestFixture::make("(?:(a)|b)*c");
		ASSERT_TRUE(expression.jit_compile());

		const auto text = TestFixture::s(std::string(100'000, 'a') + "c");
		typename TestFixture::result_type result;
		const bool default_stack = expression.match(text, result);
			if (!default_stack) { EXPECT_EQ(result.get_error_code(), error_codes::JITStackLimit); }

		basic_match_context<TestFixture::utf> context;
		context.set_jit_stack(32 * 1024, 64 * 1024 * 1024);
		EXPECT_EQ(context.get_jit_stack_start_size(), 32u * 1024);
		EXPECT_EQ(context.get_jit_stack_max_size(), 64u * 1024 * 1024);
		expression.set_match_context(context);
		EXPECT_TRUE(expression.match(text, result)) << utf8(result.get_error_message());
		EXPECT_EQ(result.get_result_size(), text.size());
	}

	TEST(jit, stack_sizes_are_ordered) {
		match_context context;
		context.set_jit_stack(1024, 10);
		EXPECT_EQ(context.get_jit_stack_max_size(), 1024u) << "the maximum is at least the start size";
		EXPECT_EQ(context.get_jit_stack_start_size(), 1024u);
	}
} // namespace pcre2cpp::test

namespace pcre2cpp::test {
	template<class T>
	class jit_fast_path_tests : public jit_tests<T> {};

	TYPED_TEST_SUITE(jit_fast_path_tests, all_utf_types, utf_type_names);

	// pcre2_jit_match is used only when the checks of pcre2_match cannot fail: the results are always the same
	TYPED_TEST(jit_fast_path_tests, same_results_and_errors_as_pcre2_match) {
		auto expression		   = TestFixture::make("(?<w>\\w)+");
		const auto interpreter = expression;
		ASSERT_TRUE(expression.jit_compile());
		EXPECT_EQ(expression.get_jit_options().value(), PCRE2_JIT_COMPLETE);

		const auto subject = TestFixture::s("ab cd");
		typename TestFixture::result_type jit_result;
		typename TestFixture::result_type result;
			for (size_t offset = 0; offset <= subject.size() + 1; ++offset) {
				const bool jit_found = expression.match(subject, jit_result, offset, match_options_bits::NotBOL);
				const bool found	 = interpreter.match(subject, result, offset, match_options_bits::NotBOL);
				EXPECT_EQ(jit_found, found);
				EXPECT_EQ(jit_result.get_error_code(), result.get_error_code()) << "offset " << offset;
				EXPECT_EQ(jit_result.get_result_global_offset(), result.get_result_global_offset());
			}

		// a partial mode which was not compiled uses the interpreter
		auto partial = TestFixture::make("abc");
		ASSERT_TRUE(partial.jit_compile());
		EXPECT_FALSE(partial.match(text<TestFixture::utf>("xab"), jit_result, 0, match_options_bits::PartialHard));
		EXPECT_EQ(jit_result.get_error_code(), error_codes::Partial);
	}

	TYPED_TEST(jit_fast_path_tests, invalid_utf_is_checked) {
		auto expression = TestFixture::make("a", compile_options_bits::UTF);
		ASSERT_TRUE(expression.jit_compile());
		typename TestFixture::string_type subject = TestFixture::s("xa");
		subject[0]								  = static_cast<typename TestFixture::string_type::value_type>(
		  sizeof(typename TestFixture::string_type::value_type) == 1 ? 0xFF : 0xD800
		);
		typename TestFixture::result_type result;
		EXPECT_FALSE(expression.match(subject, result));
		EXPECT_LT(static_cast<int>(result.get_error_code()), static_cast<int>(error_codes::NoMatch));
		EXPECT_NE(result.get_error_code(), error_codes::NoMatch);

		// with MATCH_INVALID_UTF the fast path is safe
		auto invalid = TestFixture::make("a", compile_options_bits::MatchInvalidUTF);
		ASSERT_TRUE(invalid.jit_compile());
		EXPECT_TRUE(invalid.match(subject, result));
		EXPECT_EQ(result.get_result_global_offset(), 1u);

		// match_all checks the UTF only once and finds the same matches
		const auto text = TestFixture::s("a\xC3\xA9 a");
		std::vector<typename TestFixture::result_type> results;
		auto utf				   = TestFixture::make("\\w", compile_options_bits::UTF | compile_options_bits::UCP);
		const auto utf_interpreter = utf;
		ASSERT_TRUE(utf.jit_compile());
		std::vector<typename TestFixture::result_type> expected;
			if constexpr (sizeof(typename TestFixture::string_type::value_type) == 1) {
				utf.match_all(text, results);
				utf_interpreter.match_all(text, expected);
				EXPECT_EQ(results.size(), expected.size());
				EXPECT_EQ(results.size(), 3u);
			}
	}

	TYPED_TEST(jit_fast_path_tests, offset_limit_is_checked) {
		auto expression = TestFixture::make("a");
		ASSERT_TRUE(expression.jit_compile());
		basic_match_context<TestFixture::utf> context;
		context.set_offset_limit(1);
		expression.set_match_context(context);
		const auto subject = TestFixture::s("xa");
		typename TestFixture::result_type result;
		EXPECT_FALSE(expression.match(subject, result));
		EXPECT_EQ(result.get_error_code(), error_codes::BadOffsetLimit);

		auto limited = TestFixture::make("a", compile_options_bits::UseOffsetLimit);
		ASSERT_TRUE(limited.jit_compile());
		limited.set_match_context(context);
		EXPECT_TRUE(limited.match(subject));
#ifdef PCRE2_ERROR_BADOFFSETLIMITVALUE // older versions of PCRE2 accept a limit after the end of the text
		context.set_offset_limit(10);
		limited.set_match_context(context);
		EXPECT_FALSE(limited.match(subject, result));
		EXPECT_EQ(result.get_error_code(), error_codes::BadOffsetLimitValue);
#endif
	}
} // namespace pcre2cpp::test
