// utf_safe_string_view: the UTF is checked once by PCRE2, the regex functions do not check it again.
#include <pch.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace pcre2cpp::test {
	static_assert(!std::is_constructible_v<utf_safe_string_view, string_t<default_utf_type>>, "a temporary string is deleted");
	static_assert(std::is_constructible_v<utf_safe_string_view, const string_t<default_utf_type>&>);
	static_assert(!std::is_convertible_v<const string_t<default_utf_type>&, utf_safe_string_view>, "the check is explicit");
	static_assert(std::is_convertible_v<utf_safe_string_view, regex::string_view_type>);

	template<class T>
	class utf_safe_string_view_tests : public ::testing::Test {
	protected:
		static constexpr utf_type utf = T::value;
		using regex_type			  = basic_regex<utf>;
		using result_type			  = basic_match_result<utf>;
		using view_type				  = basic_utf_safe_string_view<utf>;
		using string_type			  = string_t<utf>;

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<utf>(ascii); }

		/// @brief "ab" and an invalid character of the UTF type (a truncated, a lone surrogate or a too large one).
		[[nodiscard]] static const string_type& invalid() {
			using char_type				  = typename string_type::value_type;
			static const string_type text = []() -> string_type {
				string_type value = str<utf>("ab");
					if constexpr (sizeof(char_type) == 1) { value.push_back(static_cast<char_type>(0xC3)); }
					else if constexpr (sizeof(char_type) == 2) { value.push_back(static_cast<char_type>(0xD800)); }
					else { value.push_back(static_cast<char_type>(0x110000)); }
				return value;
			}();
			return text;
		}
	};

	TYPED_TEST_SUITE(utf_safe_string_view_tests, all_utf_types, utf_type_names);

	TYPED_TEST(utf_safe_string_view_tests, check_is_the_check_of_pcre2) {
		const auto valid = TestFixture::s("abc");
		EXPECT_TRUE(TestFixture::view_type::check(valid).is_valid());
		EXPECT_TRUE(TestFixture::view_type::check({}).is_valid());

		const utf_check_result result = TestFixture::view_type::check(TestFixture::invalid());
		EXPECT_FALSE(result.is_valid());
		EXPECT_EQ(result.error_offset, 2u);
		// the same error as a search in UTF mode
		const typename TestFixture::regex_type expression(TestFixture::s("a"), compile_options_bits::UTF);
		typename TestFixture::result_type match;
		EXPECT_FALSE(expression.match(TestFixture::invalid(), match));
		EXPECT_EQ(static_cast<int>(match.get_error_code()), result.error_code);
	}

	TYPED_TEST(utf_safe_string_view_tests, view_of_a_valid_text) {
		const auto text = TestFixture::s("a1b22");
		const typename TestFixture::view_type safe(text);
		EXPECT_EQ(safe.view(), text);
		EXPECT_EQ(safe.data(), text.data());
		EXPECT_EQ(safe.size(), text.size());
		EXPECT_FALSE(safe.empty());
		EXPECT_TRUE(typename TestFixture::view_type().empty());

		typename TestFixture::regex_type expression(TestFixture::s("\\d+"), compile_options_bits::UTF);
		static_cast<void>(expression.jit_compile());
		std::vector<typename TestFixture::result_type> all;
		EXPECT_TRUE(expression.match_all(safe, all));
		ASSERT_EQ(all.size(), 2u);
		EXPECT_EQ(all[1].get_result_value(), TestFixture::s("22"));
		typename TestFixture::result_type match;
		EXPECT_TRUE(expression.match(safe, match, 2));
		EXPECT_TRUE(expression.match(safe));
		EXPECT_TRUE(expression.match_at(safe, 1));
		EXPECT_TRUE(expression.match_at(safe, match, 3));
		EXPECT_EQ(expression.substitute(safe, TestFixture::s("#"), 0, substitute_options_bits::Global).get_result_value(),
		  TestFixture::s("a#b#"));
		EXPECT_TRUE(expression.dfa_match(safe));
		size_t matches = 0;
			for (const auto& value : expression.matches(safe)) { matches += value.has_value() ? 1 : 0; }
		EXPECT_EQ(matches, 2u);
		EXPECT_EQ(expression.replace(safe, [](const auto&) { return TestFixture::s("-"); }), TestFixture::s("a-b-"));
	}

	TYPED_TEST(utf_safe_string_view_tests, try_create) {
		EXPECT_TRUE(TestFixture::view_type::try_create(TestFixture::s("abc")).has_value());
		EXPECT_FALSE(TestFixture::view_type::try_create(TestFixture::invalid()).has_value());
	}

	TYPED_TEST(utf_safe_string_view_tests, invalid_text) {
#if _PCRE2CPP_HAS_EXCEPTIONS
		EXPECT_THROW(typename TestFixture::view_type { TestFixture::invalid() }, basic_pcre2cpp_exception<TestFixture::utf>);
#else
		std::optional<typename TestFixture::view_type> safe;
		const std::string message = capture_stderr([&]() -> void { safe.emplace(TestFixture::invalid()); });
			if constexpr (asserts_log) { EXPECT_NE(message.find("Invalid UTF at offset 2"), std::string::npos) << message; }
		ASSERT_TRUE(safe.has_value());
		EXPECT_TRUE(safe->empty()) << "an invalid text is never searched without a check";
#endif
	}
} // namespace pcre2cpp::test
