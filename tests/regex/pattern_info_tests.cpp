// Information about a compiled pattern (pcre2_pattern_info): options, limits, first and last code units, lengths, names.
#include <pch.hpp>

#include <bitset>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace pcre2cpp::test {
	template<class T>
	class pattern_info_tests : public ::testing::Test {
	protected:
		static constexpr utf_type Utf = T::Value;
		using regex_type			  = basic_regex<Utf>;
		using string_type			  = string_t<Utf>;

		[[nodiscard]] static regex_type make(const std::string_view pattern,
		  const compile_options opts = compile_options_bits::None) {
			return regex_type(str<Utf>(pattern), opts);
		}

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<Utf>(ascii); }
	};

	TYPED_TEST_SUITE(pattern_info_tests, all_utf_types, utf_type_names);

	TYPED_TEST(pattern_info_tests, options) {
		const auto expression = TestFixture::make("(*UTF)a", compile_options_bits::Caseless);
		EXPECT_EQ(expression.get_compile_options().value(), PCRE2_CASELESS);
		EXPECT_TRUE(expression.get_all_compile_options().contains(compile_options_bits::UTF));
		EXPECT_TRUE(expression.get_all_compile_options().contains(compile_options_bits::Caseless));
		EXPECT_EQ(expression.get_extra_compile_options().value(), 0u);

		compile_context context;
		context.set_extra_options(extra_compile_options_bits::MatchWord).set_newline(newline_type::Cr).set_bsr(bsr_type::AnyCrLf);
		const typename TestFixture::regex_type with_context(TestFixture::s("a"), compile_options_bits::None, context);
		EXPECT_TRUE(with_context.get_extra_compile_options().contains(extra_compile_options_bits::MatchWord));
		EXPECT_EQ(with_context.get_newline(), newline_type::Cr);
		EXPECT_EQ(with_context.get_bsr(), bsr_type::AnyCrLf);
		EXPECT_EQ(TestFixture::make("(*LF)a").get_newline(), newline_type::Lf);
	}

	TYPED_TEST(pattern_info_tests, limits_set_in_the_pattern) {
		const auto expression = TestFixture::make("(*LIMIT_MATCH=100)(*LIMIT_DEPTH=50)(*LIMIT_HEAP=20)a");
		EXPECT_EQ(expression.get_match_limit(), 100u);
		EXPECT_EQ(expression.get_depth_limit(), 50u);
		EXPECT_EQ(expression.get_heap_limit(), 20u);
		const auto plain = TestFixture::make("a");
		EXPECT_FALSE(plain.get_match_limit().has_value());
		EXPECT_FALSE(plain.get_depth_limit().has_value());
		EXPECT_FALSE(plain.get_heap_limit().has_value());
	}

	TYPED_TEST(pattern_info_tests, first_and_last_code_units) {
		EXPECT_EQ(TestFixture::make("abc").get_first_code_unit(), static_cast<uint32_t>('a'));
		EXPECT_EQ(TestFixture::make("abc").get_last_code_unit(), static_cast<uint32_t>('c'));
		EXPECT_FALSE(TestFixture::make("[ab]c").get_first_code_unit().has_value());
		EXPECT_FALSE(TestFixture::make("a*").get_last_code_unit().has_value());
		EXPECT_TRUE(TestFixture::make("(?m)^a").is_start_of_line_anchored());
		EXPECT_FALSE(TestFixture::make("a").is_start_of_line_anchored());

		const auto table = TestFixture::make("[ab]c").get_first_code_units_table();
		ASSERT_TRUE(table.has_value());
		EXPECT_TRUE(table->test('a'));
		EXPECT_TRUE(table->test('b'));
		EXPECT_FALSE(table->test('c'));
		EXPECT_EQ(table->count(), 2u);
		EXPECT_FALSE(TestFixture::make("abc").get_first_code_units_table().has_value());
	}

	TYPED_TEST(pattern_info_tests, properties) {
		EXPECT_EQ(TestFixture::make("(a)(b)\\2").get_back_reference_max(), 2u);
		EXPECT_EQ(TestFixture::make("ab").get_back_reference_max(), 0u);
		EXPECT_TRUE(TestFixture::make("a\\Cb").has_backslash_c());
		EXPECT_FALSE(TestFixture::make("ab").has_backslash_c());
		EXPECT_TRUE(TestFixture::make("a\\nb").has_cr_or_lf());
		EXPECT_FALSE(TestFixture::make("ab").has_cr_or_lf());
		EXPECT_TRUE(TestFixture::make("(?J)(?<n>a)|(?<n>b)").has_dup_names_changed());
		EXPECT_FALSE(TestFixture::make("a").has_dup_names_changed());
		EXPECT_TRUE(TestFixture::make("a*").can_match_empty());
		EXPECT_FALSE(TestFixture::make("a+").can_match_empty());
		EXPECT_EQ(TestFixture::make("(?<=ab)c").get_max_lookbehind(), 2u);
		EXPECT_EQ(TestFixture::make("a{3}b?").get_min_length(), 3u);
		EXPECT_GT(TestFixture::make("abc").get_size(), 0u);
		EXPECT_GT(TestFixture::make("abc").get_frame_size(), 0u);
		EXPECT_EQ(TestFixture::make("abc").get_jit_size(), 0u);
	}

	TYPED_TEST(pattern_info_tests, named_sub_expressions) {
		const auto expression = TestFixture::make("(?<b>x)(y)(?<a>z)(?<b>w)", compile_options_bits::DupNames);
		const std::vector<std::pair<typename TestFixture::string_type, size_t>> expected {
			{ TestFixture::s("a"), 2 },
			   { TestFixture::s("b"), 0 },
			  { TestFixture::s("b"), 3 }
		};
		EXPECT_EQ(expression.get_named_sub_expressions(), expected);
		EXPECT_TRUE(TestFixture::make("(a)").get_named_sub_expressions().empty());
	}

	TYPED_TEST(pattern_info_tests, heap_frames_of_the_interpreter) {
		const auto expression = TestFixture::make("(a|b)*c");
		const auto subject	  = TestFixture::s(std::string(100, 'a') + "c");
		EXPECT_TRUE(expression.match(subject, 0, match_options_bits::NoJIT));
		EXPECT_GT(TestFixture::regex_type::get_thread_heap_frames_size(), 0u) << "kept by the match data of the thread";
	}

#if _PCRE2CPP_HAS_ASSERTS
	TYPED_TEST(pattern_info_tests, invalid_regex_has_default_values) {
		std::optional<typename TestFixture::regex_type> expression;
		static_cast<void>(capture_stderr([&]() -> void { expression.emplace(TestFixture::make("(")); }));
		ASSERT_TRUE(expression.has_value());
		EXPECT_EQ(expression->get_compile_options().value(), 0u);
		EXPECT_EQ(expression->get_size(), 0u);
		EXPECT_FALSE(expression->get_first_code_unit().has_value());
		EXPECT_FALSE(expression->get_first_code_units_table().has_value());
		EXPECT_FALSE(expression->get_match_limit().has_value());
		EXPECT_TRUE(expression->get_named_sub_expressions().empty());
		EXPECT_EQ(expression->get_jit_options().value(), 0u);
	}
#endif
} // namespace pcre2cpp::test
