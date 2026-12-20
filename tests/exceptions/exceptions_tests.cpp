// Exceptions of pcre2cpp (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS): compile errors, missing groups and errors of matches.
#include <pch.hpp>

#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>

#if _PCRE2CPP_HAS_EXCEPTIONS
namespace pcre2cpp::test {
	static_assert(std::is_base_of_v<std::runtime_error, pcre2cpp_exception>);
	static_assert(std::is_base_of_v<pcre2cpp_exception, regex_exception>);
	static_assert(std::is_base_of_v<pcre2cpp_exception, match_result_exception>);

	template<class T>
	class exceptions : public ::testing::Test {
	protected:
		static constexpr utf_type Utf = T::Value;
		using regex_type			  = basic_regex<Utf>;
		using result_type			  = basic_match_result<Utf>;
	};

	TYPED_TEST_SUITE(exceptions, all_utf_types, utf_type_names);

	TYPED_TEST(exceptions, invalid_pattern_throws_regex_exception) {
			try {
				const typename TestFixture::regex_type expression(str<TestFixture::Utf>("a(b"));
				FAIL() << "no exception";
			}
			catch (const basic_regex_exception<TestFixture::Utf>& exception) {
				EXPECT_STREQ(exception.what(), "error at 3 missing closing parenthesis");
				EXPECT_EQ(exception.get_error(), str<TestFixture::Utf>("error at 3 missing closing parenthesis"));
			}
	}

	TYPED_TEST(exceptions, unknown_group_name_throws) {
		const typename TestFixture::regex_type expression(str<TestFixture::Utf>("(?<number>\\d+)"));
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(text<TestFixture::Utf>("42"), result));

			try {
				std::ignore = result.get_sub_result_value(str<TestFixture::Utf>("letter"));
				FAIL() << "no exception";
			}
			catch (const basic_match_result_exception<TestFixture::Utf>& exception) {
				EXPECT_STREQ(exception.what(), "Subexpression with provided name 'letter' not found");
			}
		EXPECT_THROW(std::ignore = result.get_sub_result(str<TestFixture::Utf>("letter")),
		  basic_match_result_exception<TestFixture::Utf>);
		EXPECT_NO_THROW(std::ignore = result.has_sub_value(str<TestFixture::Utf>("letter")));
	}

	TYPED_TEST(exceptions, group_without_value_throws) {
		const typename TestFixture::regex_type expression(str<TestFixture::Utf>("(a)|(b)"));
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(text<TestFixture::Utf>("b"), result));

		EXPECT_THROW(std::ignore = result.get_sub_result(0), basic_match_result_exception<TestFixture::Utf>);
		EXPECT_THROW(std::ignore = result.get_sub_result(5), basic_match_result_exception<TestFixture::Utf>);
		EXPECT_EQ(result.get_sub_result(1).size, 1u);
	}

	TYPED_TEST(exceptions, throw_error_throws_only_for_errors) {
		const typename TestFixture::regex_type expression(str<TestFixture::Utf>("a"));
		typename TestFixture::result_type result;

		EXPECT_FALSE(expression.match(text<TestFixture::Utf>("b"), result));
			try {
				result.throw_error();
				FAIL() << "no exception";
			}
			catch (const basic_match_result_exception<TestFixture::Utf>& exception) {
				EXPECT_STREQ(exception.what(), "no match");
			}

		EXPECT_TRUE(expression.match(text<TestFixture::Utf>("a"), result));
		EXPECT_NO_THROW(result.throw_error());
	}

#if _PCRE2CPP_HAS_UTF16
	TEST(exceptions_messages, what_is_utf8_for_utf16) {
		const u16pcre2cpp_exception exception(u"\x0142\x0105ka");
		EXPECT_STREQ(exception.what(), "\xC5\x82\xC4\x85ka");
		EXPECT_EQ(exception.get_error(), u"\x0142\x0105ka");
	}
#endif
} // namespace pcre2cpp::test
#endif
