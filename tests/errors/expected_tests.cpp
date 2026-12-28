// expected: a value or an error with the functions of std::expected.
#include <pch.hpp>

#include <memory>
#include <string>
#include <type_traits>
#include <utility>

namespace pcre2cpp::test {
	using number_or_error = expected<int, std::string>;

	// constant expressions
	constexpr expected<int, error_codes> constant_value(3);
	constexpr expected<int, error_codes> constant_error = unexpected(error_codes::Null);
	static_assert(*constant_value == 3);
	static_assert(!constant_error);
	static_assert(std::is_nothrow_move_constructible_v<number_or_error>);
	static_assert(!std::is_default_constructible_v<expected<regex, error>>, "a regex has no default constructor");

	TEST(expected, value) {
		number_or_error result;
		ASSERT_TRUE(result.has_value()) << "the default value";
		EXPECT_EQ(result.value(), 0);
		result = 5;
		EXPECT_TRUE(result);
		EXPECT_EQ(*result, 5);
		EXPECT_EQ(result.value_or(7), 5);
		*result = 6;
		++result.value();
		EXPECT_EQ(std::as_const(result).value(), 7);
		EXPECT_EQ(*std::as_const(result), 7);
	}

	TEST(expected, error) {
		const number_or_error result = unexpected(std::string("wrong"));
		EXPECT_FALSE(result.has_value());
		EXPECT_FALSE(result);
		EXPECT_EQ(result.error(), "wrong");
		EXPECT_EQ(result.value_or(7), 7);
		EXPECT_EQ(unexpected(std::string("wrong")).error(), "wrong");
		const unexpected<std::string> kept(result.error());
		EXPECT_EQ(kept.error(), "wrong");
	}

	TEST(expected, moves_the_value) {
		using pointer_or_error		   = expected<std::unique_ptr<int>, error_codes>;
		pointer_or_error result		   = std::make_unique<int>(1);
		const std::unique_ptr<int> one = *std::move(result);
		EXPECT_EQ(*one, 1);
		EXPECT_EQ(*pointer_or_error(std::make_unique<int>(2)).value(), 2);
		EXPECT_EQ(*pointer_or_error(std::make_unique<int>(3)).value_or(nullptr), 3);
		EXPECT_EQ(pointer_or_error(unexpected(error_codes::Null)).value_or(nullptr), nullptr);

		expected<std::string, error_codes> text("abc");
		EXPECT_EQ(text->size(), 3u);
		EXPECT_EQ(std::as_const(text)->size(), 3u);
	}

	// there is nothing to return: a failed assert and then std::abort also in release builds, never an exception
	TEST(expected_death, wrong_access_stops_the_program) {
		GTEST_FLAG_SET(death_test_style, "threadsafe");
		number_or_error value(1);
		number_or_error error			= unexpected(std::string("wrong"));
		const number_or_error& constant = error;
		static_assert(noexcept(constant.value()) && noexcept(constant.error()));
		EXPECT_DEATH(static_cast<void>(value.error()), asserts_log ? "The result has a value, not an error" : "");
		EXPECT_DEATH(static_cast<void>(error.value()), asserts_log ? "The result has an error, not a value" : "");
		EXPECT_DEATH(static_cast<void>(constant.value()), asserts_log ? "The result has an error, not a value" : "");
		EXPECT_DEATH(static_cast<void>(std::move(error).value()), asserts_log ? "The result has an error, not a value" : "");
	}
} // namespace pcre2cpp::test
