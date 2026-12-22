// Named groups read into the members of a struct (reflection of C++26, the file is empty without it).
#include <pch.hpp>

#include <pcre2cpp/match/to_struct.hpp>

#if _PCRE2CPP_HAS_REFLECTION
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace pcre2cpp::test {
	/// @brief Member without a group.
	struct unknown {
		int missing = 3;
	};

	template<class T>
	class to_struct_tests : public ::testing::Test {
	protected:
		static constexpr utf_type Utf = T::Value;
		using regex_type			  = basic_regex<Utf>;
		using result_type			  = basic_match_result<Utf>;
		using string_type			  = string_t<Utf>;

		/// @brief Members of every supported kind.
		struct entry {
			int year	  = 0;
			uint8_t month = 7;
			std::optional<double> price;
			std::optional<typename result_type::string_view_type> note;
			string_type name = str<Utf>("default");
		};

		static string_type s(const std::string_view ascii) { return str<Utf>(ascii); }
	};

	TYPED_TEST_SUITE(to_struct_tests, all_utf_types, utf_type_names);

	TYPED_TEST(to_struct_tests, reads_named_groups) {
		using entry = typename TestFixture::entry;
		const typename TestFixture::regex_type expression(
		  TestFixture::s("(?<year>-?\\d+)-(?<month>\\d+)?(?: (?<price>[0-9.]+))?(?<note>!+)?(?<name>[a-z]*)$")
		);
		const auto text = TestFixture::s("2026-12 1.5!!abc");
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(text, result));
		std::optional<entry> read = to_struct<entry>(result);
		ASSERT_TRUE(read.has_value());
		EXPECT_EQ(read->year, 2026);
		EXPECT_EQ(read->month, 12);

		const auto short_text = TestFixture::s("-5-");
		ASSERT_TRUE(expression.match(short_text, result));
		read = to_struct<entry>(result);
		ASSERT_TRUE(read.has_value());
		EXPECT_EQ(read->year, -5);
		EXPECT_EQ(read->month, 7) << "a group without value keeps the default value";
		EXPECT_FALSE(read->price.has_value());
		EXPECT_FALSE(read->note.has_value());
		EXPECT_TRUE(read->name.empty()) << "an empty group is a value";

		const auto wrong_month = TestFixture::s("1-256");
		ASSERT_TRUE(expression.match(wrong_month, result));
		EXPECT_FALSE(to_struct<entry>(result).has_value()) << "256 is not a value of uint8_t";
		EXPECT_FALSE(to_struct<entry>(typename TestFixture::result_type()).has_value()) << "no match";
	}

	TYPED_TEST(to_struct_tests, reads_texts_and_optional_values) {
		using entry = typename TestFixture::entry;
		const typename TestFixture::regex_type expression(
		  TestFixture::s("(?<year>\\d)(?<month>\\d) (?<price>[0-9.x]+) (?<note>!+)(?<name>[a-z]*)")
		);
		const auto text = TestFixture::s("12 2.5 !!abc");
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(text, result));
		const std::optional<entry> read = to_struct<entry>(result);
		ASSERT_TRUE(read.has_value());
		EXPECT_EQ(read->price, 2.5);
		EXPECT_EQ(read->note, TestFixture::s("!!"));
		EXPECT_EQ(read->name, TestFixture::s("abc"));

		const auto wrong_price = TestFixture::s("12 2x !");
		ASSERT_TRUE(expression.match(wrong_price, result));
		EXPECT_FALSE(to_struct<entry>(result).has_value()) << "the whole text has to be a number";
	}

#if _PCRE2CPP_HAS_ASSERTS
	TYPED_TEST(to_struct_tests, a_member_without_a_group_is_a_wrong_use) {
		const auto text = TestFixture::s("a");
		typename TestFixture::result_type result;
		ASSERT_TRUE(typename TestFixture::regex_type(TestFixture::s("a")).match(text, result));
		std::optional<unknown> read;
		PCRE2CPP_EXPECT_MISUSE(read = to_struct<unknown>(result), std::exception,
		  "Subexpression with provided name 'missing' not found");
		ASSERT_TRUE(read.has_value());
		EXPECT_EQ(read->missing, 3);
	}
#endif
} // namespace pcre2cpp::test
#endif
