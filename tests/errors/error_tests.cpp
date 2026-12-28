// basic_error: the code, the offset and the message of an error.
#include <pch.hpp>

#include <string>
#include <type_traits>

namespace pcre2cpp::test {
	static_assert(std::is_trivially_copyable_v<error>, "the message is created only by get_message()");

	template<class T>
	class error_tests : public ::testing::Test {};

	TYPED_TEST_SUITE(error_tests, all_utf_types, utf_type_names);

	TYPED_TEST(error_tests, message) {
		using error_type = basic_error<TypeParam::value>;
		EXPECT_TRUE(error_type().get_message().empty());
		EXPECT_EQ(error_type().offset, error_type::bad_offset);
		EXPECT_EQ(utf8(error_type { error_codes::NoMatch }.get_message()), "no match");
		EXPECT_EQ(utf8(error_type { error_codes::MissingClosingParenthesis, 3 }.get_message()),
		  "error at 3 missing closing parenthesis");
	}

	TYPED_TEST(error_tests, comparison) {
		using error_type = basic_error<TypeParam::value>;
		const error_type null { error_codes::Null };
		const error_type with_offset { error_codes::Null, 0 };
		EXPECT_EQ(null, error_type { error_codes::Null });
		EXPECT_NE(null, with_offset);
		EXPECT_NE(null, error_type());
	}
} // namespace pcre2cpp::test
