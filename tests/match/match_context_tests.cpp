// basic_match_context: limits, callouts during a match (also DFA), callout enumeration and exceptions of callouts.
#include <pch.hpp>

#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace pcre2cpp::test {
	template<class T>
	class match_context_tests : public ::testing::Test {
	protected:
		static constexpr utf_type utf = T::value;
		using regex_type			  = basic_regex<utf>;
		using result_type			  = basic_match_result<utf>;
		using context_type			  = basic_match_context<utf>;
		using block_type			  = basic_callout_block<utf>;
		using string_type			  = string_t<utf>;

		[[nodiscard]] static regex_type make(const std::string_view pattern,
		  const compile_options opts = compile_options_bits::None) {
			return regex_type(str<utf>(pattern), opts);
		}

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<utf>(ascii); }

		/// @brief Regex with a callout which returns the value.
		[[nodiscard]] static regex_type with_callout(const std::string_view pattern, const int value) {
			auto expression = make(pattern);
			context_type context;
			context.set_callout([value](const block_type&) -> int { return value; });
			expression.set_match_context(context);
			return expression;
		}
	};

	TYPED_TEST_SUITE(match_context_tests, all_utf_types, utf_type_names);

	TEST(match_context, defaults_are_unset) {
		const match_context context;
		EXPECT_FALSE(context.get_match_limit().has_value());
		EXPECT_FALSE(context.get_depth_limit().has_value());
		EXPECT_FALSE(context.get_heap_limit().has_value());
		EXPECT_FALSE(context.get_offset_limit().has_value());
		EXPECT_EQ(context.get_jit_stack_start_size(), 0u);
		EXPECT_EQ(context.get_jit_stack_max_size(), 0u);
		EXPECT_FALSE(static_cast<bool>(context.get_callout()));
		EXPECT_FALSE(static_cast<bool>(context.get_substitute_callout()));
		EXPECT_FALSE(static_cast<bool>(context.get_substitute_case_callout()));
	}

	TEST(match_context, setters_chain) {
		match_context context;
		context.set_match_limit(1).set_depth_limit(2).set_heap_limit(3).set_offset_limit(4);
		EXPECT_EQ(context.get_match_limit(), 1u);
		EXPECT_EQ(context.get_depth_limit(), 2u);
		EXPECT_EQ(context.get_heap_limit(), 3u);
		EXPECT_EQ(context.get_offset_limit(), 4u);
	}

	TYPED_TEST(match_context_tests, regex_keeps_a_copy_of_the_context) {
		auto expression = TestFixture::make("a");
		EXPECT_EQ(expression.get_match_context(), nullptr);
		typename TestFixture::context_type context;
		context.set_match_limit(5);
		expression.set_match_context(context);
		context.set_match_limit(6);
		ASSERT_NE(expression.get_match_context(), nullptr);
		EXPECT_EQ(expression.get_match_context()->get_match_limit(), 5u);

		const auto copy = expression;
		ASSERT_NE(copy.get_match_context(), nullptr);
		EXPECT_EQ(copy.get_match_context(), expression.get_match_context()) << "copies share the settings";
		auto assigned = TestFixture::make("b");
		assigned	  = expression;
		EXPECT_EQ(assigned.get_match_context(), expression.get_match_context());

		expression.reset_match_context();
		EXPECT_EQ(expression.get_match_context(), nullptr);
		EXPECT_TRUE(expression.match(text<TestFixture::utf>("a")));
		EXPECT_TRUE(copy.match(text<TestFixture::utf>("a")));
	}

	TYPED_TEST(match_context_tests, match_limit) {
		// without start optimizations (they find that b is missing before matching)
		auto expression = TestFixture::make("(a+)+b", compile_options_bits::NoStartOptimize);
		typename TestFixture::context_type context;
		context.set_match_limit(100);
		expression.set_match_context(context);
		typename TestFixture::result_type result;
		EXPECT_FALSE(expression.match(text<TestFixture::utf>(std::string(30, 'a') + "c"), result));
		EXPECT_EQ(result.get_error_code(), error_codes::MatchLimit);
		EXPECT_TRUE(expression.match(text<TestFixture::utf>("ab")));
	}

	TYPED_TEST(match_context_tests, depth_limit) {
		auto expression = TestFixture::make("(a(?1)?)");
		typename TestFixture::context_type context;
		context.set_depth_limit(5);
		expression.set_match_context(context);
		typename TestFixture::result_type result;
		EXPECT_FALSE(expression.match(text<TestFixture::utf>(std::string(100, 'a')), result));
		EXPECT_EQ(result.get_error_code(), error_codes::DepthLimit);
	}

	TYPED_TEST(match_context_tests, heap_limit) {
		auto expression = TestFixture::make("(a(?1)?)");
		typename TestFixture::context_type context;
		context.set_heap_limit(1);
		expression.set_match_context(context);
		typename TestFixture::result_type result;
		EXPECT_FALSE(expression.match(text<TestFixture::utf>(std::string(10'000, 'a')), result));
		EXPECT_EQ(result.get_error_code(), error_codes::HeapLimit);
	}

	TYPED_TEST(match_context_tests, offset_limit) {
		auto expression = TestFixture::make("a", compile_options_bits::UseOffsetLimit);
		typename TestFixture::context_type context;
		context.set_offset_limit(2);
		expression.set_match_context(context);
		EXPECT_TRUE(expression.match(text<TestFixture::utf>("xxa")));
		EXPECT_FALSE(expression.match(text<TestFixture::utf>("xxxa")));

		// without UseOffsetLimit
		auto without = TestFixture::make("a");
		without.set_match_context(context);
		typename TestFixture::result_type result;
		EXPECT_FALSE(without.match(text<TestFixture::utf>("xxa"), result));
		EXPECT_EQ(result.get_error_code(), error_codes::BadOffsetLimit);
	}

	TYPED_TEST(match_context_tests, callout_gets_data_of_the_match) {
		auto expression = TestFixture::make("(a)(?C1)(b)?(*MARK:M)(?C\"hi\")c");
		std::vector<uint32_t> numbers;
		typename TestFixture::context_type context;
		context.set_callout([&](const typename TestFixture::block_type& block) -> int {
			numbers.push_back(block.get_callout_number());
			EXPECT_EQ(block.get_subject(), TestFixture::s("xabc"));
			EXPECT_EQ(block.get_start_match(), 1u);
			EXPECT_TRUE(block.has_sub_value(0));
			EXPECT_EQ(block.get_sub_result_global_offset(0), 1u);
			EXPECT_EQ(block.get_sub_result_size(0), 1u);
			EXPECT_EQ(block.get_sub_result_value(0), TestFixture::s("a"));
			EXPECT_EQ(block.get_native().callout_number, block.get_callout_number());
				if (block.get_callout_number() == 1) {
					EXPECT_EQ(block.get_current_position(), 2u);
					EXPECT_EQ(block.get_capture_top(), 2u);
					EXPECT_EQ(block.get_sub_results_count(), 1u) << "the groups set before the callout";
					EXPECT_EQ(block.get_capture_last(), 1u);
					EXPECT_FALSE(block.has_sub_value(1));
					EXPECT_EQ(block.get_sub_result_global_offset(1), TestFixture::block_type::bad_offset);
					EXPECT_EQ(block.get_sub_result_size(1), 0u);
					EXPECT_TRUE(block.get_sub_result_value(1).empty());
					EXPECT_TRUE(block.get_callout_string().empty());
					EXPECT_EQ(block.get_callout_string_offset(), 0u);
					EXPECT_TRUE(block.get_mark().empty());
					EXPECT_EQ(block.get_pattern_position(), 8u);
					EXPECT_EQ(block.get_next_item_length(), 1u) << "the opening parenthesis of (b)?";
				}
				else {
					EXPECT_EQ(block.get_current_position(), 3u);
					EXPECT_EQ(block.get_sub_result_value(1), TestFixture::s("b"));
					EXPECT_EQ(block.get_callout_string(), TestFixture::s("hi"));
					EXPECT_EQ(block.get_callout_string_offset(), 25u);
					EXPECT_EQ(block.get_mark(), TestFixture::s("M"));
				}
			EXPECT_FALSE(block.has_sub_value(5)) << "out of range";
			return 0;
		});
		expression.set_match_context(context);
		EXPECT_TRUE(expression.match(text<TestFixture::utf>("xabc")));
		const std::vector<uint32_t> expected_numbers { 1, 0 };
		EXPECT_EQ(numbers, expected_numbers);
	}

	TYPED_TEST(match_context_tests, callout_flags) {
		auto expression = TestFixture::make("(?C1)b|(?C2)a", compile_options_bits::NoStartOptimize);
		std::vector<callout_flags> flags;
		typename TestFixture::context_type context;
		context.set_callout([&](const typename TestFixture::block_type& block) -> int {
			flags.push_back(block.get_flags());
			return 0;
		});
		expression.set_match_context(context);
		EXPECT_TRUE(expression.match(text<TestFixture::utf>("a"), 0, match_options_bits::NoJIT));
		ASSERT_EQ(flags.size(), 2u);
		EXPECT_TRUE(flags[0].contains(callout_flags_bits::StartMatch));
		EXPECT_TRUE(flags[1].contains(callout_flags_bits::Backtrack));
	}

	TYPED_TEST(match_context_tests, callout_return_values) {
		typename TestFixture::result_type result;
		// positive: fail at this point, try other possibilities
		EXPECT_FALSE(TestFixture::with_callout("(?C1)a", 1).match(text<TestFixture::utf>("aaa")));
		EXPECT_TRUE(TestFixture::with_callout("(?C1)a|b", 1).match(text<TestFixture::utf>("ab")));
		// no match
		EXPECT_FALSE(TestFixture::with_callout("(?C1)a", PCRE2_ERROR_NOMATCH).match(text<TestFixture::utf>("a"), result));
		EXPECT_EQ(result.get_error_code(), error_codes::NoMatch);
#ifdef PCRE2_ERROR_CALLOUT_MAX // PCRE2 10.50 or newer, older versions return every negative value unchanged
		// application error codes
		EXPECT_FALSE(TestFixture::with_callout("(?C1)a", PCRE2_ERROR_CALLOUT_MAX - 5).match(text<TestFixture::utf>("a"), result));
		EXPECT_EQ(static_cast<int>(result.get_error_code()), PCRE2_ERROR_CALLOUT_MAX - 5);
		// other negative values
		EXPECT_FALSE(TestFixture::with_callout("(?C1)a", -5).match(text<TestFixture::utf>("a"), result));
		EXPECT_EQ(result.get_error_code(), error_codes::Callout);
#endif
	}

	TYPED_TEST(match_context_tests, auto_callouts) {
		auto expression = TestFixture::make("ab", compile_options_bits::AutoCallout);
		size_t calls	= 0;
		typename TestFixture::context_type context;
		context.set_callout([&](const typename TestFixture::block_type& block) -> int {
			EXPECT_EQ(block.get_callout_number(), 255u);
			++calls;
			return 0;
		});
		expression.set_match_context(context);
		EXPECT_TRUE(expression.match(text<TestFixture::utf>("ab"), 0, match_options_bits::NoJIT));
		EXPECT_EQ(calls, 3u);
	}

	TYPED_TEST(match_context_tests, exception_of_callout_is_rethrown) {
		auto expression = TestFixture::make("a(?C1)");
		typename TestFixture::context_type context;
		context.set_callout([](const typename TestFixture::block_type&) -> int { throw std::runtime_error("callout"); });
		expression.set_match_context(context);
		const auto text = TestFixture::s("aa");
		typename TestFixture::result_type result;
		std::vector<typename TestFixture::result_type> results;
		basic_dfa_match_result<TestFixture::utf> dfa_result;
		EXPECT_THROW(static_cast<void>(expression.match(text)), std::runtime_error);
		EXPECT_THROW(expression.match(text, result), std::runtime_error);
		EXPECT_THROW(static_cast<void>(expression.match_at(text)), std::runtime_error);
		EXPECT_THROW(expression.match_all(text, results), std::runtime_error);
		EXPECT_THROW(expression.dfa_match(text, dfa_result), std::runtime_error);
		EXPECT_THROW(static_cast<void>(expression.dfa_match(text)), std::runtime_error);
		EXPECT_THROW(static_cast<void>(expression.substitute(text, TestFixture::s("b"))), std::runtime_error);
		// the exception is not kept after it was rethrown
		expression.reset_match_context();
		EXPECT_TRUE(expression.match(text));
	}

	TYPED_TEST(match_context_tests, exception_of_callout_ends_a_range) {
		auto expression = TestFixture::make("a(?C1)");
		size_t calls	= 0;
		typename TestFixture::context_type context;
		context.set_callout([&](const typename TestFixture::block_type&) -> int {
			if (++calls % 2 == 0) { throw std::runtime_error("callout"); }
		return 0;
		});
		expression.set_match_context(context);
		const auto text = TestFixture::s("a,a,a");
		auto matches	= expression.matches(text);
		auto match		= matches.begin();
		EXPECT_THROW(++match, std::runtime_error);
		EXPECT_EQ(match, matches.end());
		EXPECT_EQ(calls, 2u);
	}

	TYPED_TEST(match_context_tests, callouts_of_copies_and_dfa) {
		size_t calls	= 0;
		auto expression = TestFixture::make("a(?C1)");
		typename TestFixture::context_type context;
		context.set_callout([&calls](const typename TestFixture::block_type&) -> int {
			++calls;
			return 0;
		});
		expression.set_match_context(context);
		const auto copy = expression;
		EXPECT_TRUE(copy.match(text<TestFixture::utf>("a")));
		EXPECT_TRUE(expression.dfa_match(text<TestFixture::utf>("a")));
		EXPECT_EQ(calls, 2u);
	}

	TYPED_TEST(match_context_tests, callouts_of_pattern) {
		const auto callouts = TestFixture::make("a(?C1)b(?C\"hi\")c(?C{x})").get_callouts();
		ASSERT_EQ(callouts.size(), 3u);
		EXPECT_EQ(callouts[0].callout_number, 1u);
		EXPECT_TRUE(callouts[0].callout_string.empty());
		EXPECT_EQ(callouts[0].callout_string_offset, 0u);
		EXPECT_EQ(callouts[0].pattern_position, 6u);
		EXPECT_EQ(callouts[0].next_item_length, 1u);
		EXPECT_EQ(callouts[1].callout_number, 0u);
		EXPECT_EQ(callouts[1].callout_string, TestFixture::s("hi"));
		EXPECT_EQ(callouts[1].callout_string_offset, 11u);
		EXPECT_EQ(callouts[2].callout_string, TestFixture::s("x"));
		EXPECT_TRUE(TestFixture::make("abc").get_callouts().empty());
	}

	TYPED_TEST(match_context_tests, never_callout_extra_option) {
		compile_context context;
		context.set_extra_options(extra_compile_options_bits::NeverCallout);
		EXPECT_FALSE(is_pattern_valid<TestFixture::utf>(TestFixture::s("a(?C1)"), compile_options_bits::None, context));
	}
} // namespace pcre2cpp::test
