// basic_match_result: states (default, error, no value, value), group accessors, misuse and lifetime.
#include <pch.hpp>

#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <type_traits>
#include <vector>

namespace pcre2cpp::test {
	static_assert(std::is_nothrow_default_constructible_v<match_result>);
	static_assert(std::is_nothrow_move_constructible_v<match_result>);
	static_assert(std::is_copy_constructible_v<match_result>);
	static_assert(std::is_aggregate_v<sub_match_value>);
	static_assert(std::is_aggregate_v<match_value>);

	template<class T>
	class match_result_tests : public ::testing::Test {
	protected:
		static constexpr utf_type utf = T::value;
		using regex_type			  = basic_regex<utf>;
		using result_type			  = basic_match_result<utf>;
		static constexpr size_t Bad	  = result_type::bad_offset;

		[[nodiscard]] static string_t<utf> s(const std::string_view ascii) { return str<utf>(ascii); }

		[[nodiscard]] static result_type match(const std::string_view pattern, const std::string_view text,
		  const size_t offset = 0) {
			result_type result;
			EXPECT_TRUE(regex_type(s(pattern)).match(pcre2cpp::test::text<utf>(text), result, offset));
			return result;
		}
	};

	TYPED_TEST_SUITE(match_result_tests, all_utf_types, utf_type_names);

	TYPED_TEST(match_result_tests, default_result_has_no_error_and_no_value) {
		const typename TestFixture::result_type result;
		EXPECT_FALSE(result.has_error());
		EXPECT_TRUE(result.has_result());
		EXPECT_FALSE(result.has_value());
		EXPECT_EQ(result.get_error_code(), match_error_codes::None);
		EXPECT_TRUE(result.get_error_message().empty());
		EXPECT_EQ(result.get_search_offset(), TestFixture::Bad);
		EXPECT_EQ(result.get_result().relative_offset, TestFixture::Bad);
		EXPECT_TRUE(result.get_result().value.empty());
		EXPECT_EQ(result.get_result_global_offset(), TestFixture::Bad);
		EXPECT_EQ(result.get_result_relative_offset(), TestFixture::Bad);
		EXPECT_EQ(result.get_result_size(), 0u);
		EXPECT_TRUE(result.get_result_value().empty());
		EXPECT_TRUE(result.get_sub_results().empty());
		EXPECT_EQ(result.get_sub_results_count(), 0u);
		EXPECT_TRUE(result.get_sub_results_global_offsets().empty());
		EXPECT_TRUE(result.get_sub_results_relative_offsets().empty());
		EXPECT_TRUE(result.get_sub_results_in_result_offsets().empty());
		EXPECT_TRUE(result.get_sub_results_sizes().empty());
		EXPECT_TRUE(result.get_sub_results_values().empty());
		EXPECT_FALSE(result.has_sub_value(0));
		// regression: a result without pattern crashed on names (null table)
		EXPECT_FALSE(result.has_sub_value(TestFixture::s("name")));
	}

	TYPED_TEST(match_result_tests, error_result_has_only_error) {
		const typename TestFixture::result_type result(match_error_codes::MatchLimit);
		EXPECT_TRUE(result.has_error());
		EXPECT_FALSE(result.has_result());
		EXPECT_FALSE(result.has_value());
		EXPECT_EQ(result.get_error_code(), match_error_codes::MatchLimit);
		EXPECT_EQ(utf8(result.get_error_message()), "match limit exceeded");
		EXPECT_EQ(result.get_search_offset(), TestFixture::Bad);
		EXPECT_TRUE(result.get_result_value().empty());
		EXPECT_FALSE(result.has_sub_value(0));
		// regression: names of an error result threw std::bad_variant_access in a noexcept function
		EXPECT_FALSE(result.has_sub_value(TestFixture::s("name")));
	}

	TYPED_TEST(match_result_tests, all_sub_results_of_groups_with_and_without_value) {
		const auto result = TestFixture::match("(a)?(b)(c)?", "xbc");
		EXPECT_EQ(result.get_result_value(), TestFixture::s("bc"));
		ASSERT_EQ(result.get_sub_results_count(), 3u);

		const auto& sub_results = result.get_sub_results();
		EXPECT_FALSE(sub_results[0].has_value());
		ASSERT_TRUE(sub_results[1].has_value());
		EXPECT_EQ(sub_results[1]->relative_offset, 0u);
		EXPECT_EQ(sub_results[1]->size, 1u);

		using offsets																  = std::vector<size_t>;
		const size_t bad															  = TestFixture::Bad;
		const offsets global_offsets												  = { bad, 1, 2 };
		const offsets in_result_offsets												  = { bad, 0, 1 };
		const offsets sizes															  = { 0, 1, 1 };
		const std::vector<typename TestFixture::result_type::string_view_type> values = { text<TestFixture::utf>(""),
			text<TestFixture::utf>("b"), text<TestFixture::utf>("c") };
		EXPECT_EQ(result.get_sub_results_global_offsets().to_vector(), global_offsets);
		EXPECT_EQ(result.get_sub_results_relative_offsets().to_vector(), global_offsets);
		EXPECT_EQ(result.get_sub_results_in_result_offsets().to_vector(), in_result_offsets);
		EXPECT_EQ(result.get_sub_results_sizes().to_vector(), sizes);
		EXPECT_EQ(result.get_sub_results_values().to_vector(), values);
	}

	TYPED_TEST(match_result_tests, offsets_relative_to_search_offset) {
		const auto result = TestFixture::match("(\\d)(\\d)", "ab12", 1);
		EXPECT_EQ(result.get_search_offset(), 1u);
		EXPECT_EQ(result.get_result_relative_offset(), 1u);
		EXPECT_EQ(result.get_result_global_offset(), 2u);
		EXPECT_EQ(result.get_result_size(), 2u);
		EXPECT_EQ(result.get_result().value, TestFixture::s("12"));
		const std::vector<size_t> global_offsets   = { 2, 3 };
		const std::vector<size_t> relative_offsets = { 1, 2 };
		EXPECT_EQ(result.get_sub_results_global_offsets().to_vector(), global_offsets);
		EXPECT_EQ(result.get_sub_results_relative_offsets().to_vector(), relative_offsets);
		EXPECT_EQ(result.get_sub_result_size(1), 1u);
	}

	TYPED_TEST(match_result_tests, groups_without_value_by_index) {
		const auto result = TestFixture::match("(a)|(b)", "b");
		EXPECT_FALSE(result.has_sub_value(0));
		EXPECT_TRUE(result.has_sub_value(1));
		EXPECT_FALSE(result.has_sub_value(2));
		EXPECT_EQ(result.get_sub_result_global_offset(0), TestFixture::Bad);
		EXPECT_EQ(result.get_sub_result_relative_offset(0), TestFixture::Bad);
		EXPECT_EQ(result.get_sub_result_in_result_offset(0), TestFixture::Bad);
		EXPECT_EQ(result.get_sub_result_size(0), 0u);
		EXPECT_TRUE(result.get_sub_result_value(0).empty());
		EXPECT_EQ(result.get_sub_result_global_offset(7), TestFixture::Bad);
		EXPECT_EQ(result.get_sub_result_value(1), TestFixture::s("b"));
		EXPECT_EQ(result.get_sub_result(1).relative_offset, 0u);
	}

#if _PCRE2CPP_HAS_ASSERTS
	TYPED_TEST(match_result_tests, missing_group_is_reported) {
		const auto result = TestFixture::match("(a)|(b)", "b");
		sub_match_value sub { 0, 0 };
		PCRE2CPP_EXPECT_MISUSE(sub = result.get_sub_result(0), std::exception,
		  "Subexpression index 0 out of bounds or has no value");
		EXPECT_EQ(sub.relative_offset, TestFixture::Bad);
		EXPECT_EQ(sub.size, 0u);
		PCRE2CPP_EXPECT_MISUSE(sub = result.get_sub_result(9), std::exception,
		  "Subexpression index 9 out of bounds or has no value");
		EXPECT_EQ(sub.relative_offset, TestFixture::Bad);

		const typename TestFixture::result_type empty;
		PCRE2CPP_EXPECT_MISUSE(std::ignore = empty.get_sub_result(0), std::exception, "out of bounds");
	}

	TYPED_TEST(match_result_tests, unknown_group_name_is_reported) {
		const auto result = TestFixture::match("(?<number>\\d+)", "42");
		const auto name	  = TestFixture::s("letter");

		size_t offset	  = 0;
		PCRE2CPP_EXPECT_MISUSE(offset = result.get_sub_result_global_offset(name), std::exception,
		  "Subexpression with provided name 'letter' not found");
		EXPECT_EQ(offset, TestFixture::Bad);
		PCRE2CPP_EXPECT_MISUSE(offset = result.get_sub_result_relative_offset(name), std::exception, "'letter'");
		EXPECT_EQ(offset, TestFixture::Bad);
		PCRE2CPP_EXPECT_MISUSE(offset = result.get_sub_result_in_result_offset(name), std::exception, "'letter'");
		EXPECT_EQ(offset, TestFixture::Bad);
		PCRE2CPP_EXPECT_MISUSE(offset = result.get_sub_result_size(name), std::exception, "'letter'");
		EXPECT_EQ(offset, 0u);

		string_t<TestFixture::utf> value = TestFixture::s("x");
		PCRE2CPP_EXPECT_MISUSE(value = result.get_sub_result_value(name), std::exception, "'letter'");
		EXPECT_TRUE(value.empty());

		sub_match_value sub { 0, 0 };
		PCRE2CPP_EXPECT_MISUSE(sub = result.get_sub_result(name), std::exception, "'letter'");
		EXPECT_EQ(sub.relative_offset, TestFixture::Bad);
	}

	TYPED_TEST(match_result_tests, valid_use_reports_nothing) {
		const auto result		= TestFixture::match("(?<number>\\d+)", "42");
		const std::string error = capture_stderr([&]() -> void {
			EXPECT_EQ(result.get_sub_result(0).size, 2u);
			EXPECT_EQ(result.get_sub_result(TestFixture::s("number")).size, 2u);
		});
		EXPECT_TRUE(error.empty()) << error;
	}
#endif

	TYPED_TEST(match_result_tests, group_by_index_or_any_text_of_its_name) {
		const auto result					  = TestFixture::match("(?<year>\\d{4})-(?<day>x)?", "on 2024-");
		const string_t<TestFixture::utf> name = TestFixture::s("year");
		EXPECT_EQ(result.get_sub_result_value(name), TestFixture::s("2024")) << "a string";
		EXPECT_EQ(
		  result.get_sub_result_value(typename utils::pcre2_data<TestFixture::utf>::string_view_type(name)),
		  TestFixture::s("2024")
		) << "a view";
		EXPECT_EQ(result.get_sub_result_value(name.c_str()), TestFixture::s("2024")) << "a pointer";
		EXPECT_EQ(result.get_sub_result_value(0u), TestFixture::s("2024")) << "an index";
		EXPECT_EQ(result.get_sub_result_relative_offset(name), 3u);
		EXPECT_EQ(result.get_sub_result_in_result_offset(name), 0u);
		EXPECT_TRUE(result.has_sub_value(name));
		EXPECT_FALSE(result.has_sub_value(TestFixture::s("day")));
		EXPECT_FALSE(result.has_sub_value(TestFixture::s("unknown"))) << "no assert for an unknown name";
		EXPECT_EQ(result.get_sub_results_count(), 2u);
	}

	TYPED_TEST(match_result_tests, result_outlives_regex) {
		auto expression = std::make_unique<typename TestFixture::regex_type>(TestFixture::s("(?<number>\\d+)"));
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression->match(text<TestFixture::utf>("2"), result));
		expression.reset();

		EXPECT_EQ(result.get_search_offset(), 0u);
		EXPECT_EQ(result.get_result_value(), TestFixture::s("2"));
		EXPECT_EQ(result.get_sub_result_value(TestFixture::s("number")), TestFixture::s("2"));
		EXPECT_EQ(result.get_sub_result_global_offset(TestFixture::s("number")), 0u);
		EXPECT_EQ(result.get_sub_results().size(), 1u);
	}

	TYPED_TEST(match_result_tests, copies_are_independent) {
		auto first			 = TestFixture::match("(\\d)", "1");
		const auto copy		 = first;
		const auto& expected = copy.get_result_value();
		first				 = TestFixture::match("(\\d)", "9");
		EXPECT_EQ(copy.get_result_value(), expected);
		EXPECT_EQ(first.get_result_value(), TestFixture::s("9"));
	}
} // namespace pcre2cpp::test
