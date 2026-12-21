// Comparisons of match results: the same match of the same text, an error code, a text.
#include <pch.hpp>

#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace pcre2cpp::test {
	template<class T>
	class result_comparison_tests : public ::testing::Test {
	protected:
		static constexpr utf_type Utf = T::Value;
		using regex_type			  = basic_regex<Utf>;
		using result_type			  = basic_match_result<Utf>;
		using dfa_result_type		  = basic_dfa_match_result<Utf>;
		using string_type			  = string_t<Utf>;

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<Utf>(ascii); }
	};

	TYPED_TEST_SUITE(result_comparison_tests, all_utf_types, utf_type_names);

	TYPED_TEST(result_comparison_tests, match_results) {
		const typename TestFixture::regex_type expression(TestFixture::s("(\\d)(x)?"));
		const auto subject = text<TestFixture::Utf>("a1 2");
		const auto same	   = text<TestFixture::Utf>("a1 2");
		typename TestFixture::result_type first;
		typename TestFixture::result_type again;
		ASSERT_TRUE(expression.match(subject, first));
		ASSERT_TRUE(expression.match(subject, again, 1));
		EXPECT_EQ(first, again) << "the same match found by another search";
		std::vector<typename TestFixture::result_type> all;
		ASSERT_TRUE(expression.match_all(subject, all));
		EXPECT_EQ(all[0], first);
		EXPECT_NE(all[1], first);
		typename TestFixture::result_type other_text;
		ASSERT_TRUE(expression.match(same, other_text));
		EXPECT_NE(other_text, first) << "an equal value of another text";
		size_t live = 0;
			for (const auto& match : expression.matches(subject)) { live += match == all[live] ? 1 : 0; }
		EXPECT_EQ(live, 2u);

		// a text and an error code
		EXPECT_EQ(first, TestFixture::s("1"));
		EXPECT_EQ(TestFixture::s("1"), first);
		EXPECT_NE(first, TestFixture::s("2"));
		EXPECT_NE(TestFixture::s("2"), first);
		EXPECT_EQ(first, match_error_codes::None);
		typename TestFixture::result_type failed;
		EXPECT_FALSE(expression.match(text<TestFixture::Utf>("x"), failed));
		EXPECT_EQ(failed, match_error_codes::NoMatch);
		EXPECT_EQ(match_error_codes::NoMatch, failed);
		EXPECT_NE(failed, match_error_codes::None);
		EXPECT_NE(match_error_codes::None, failed);
		EXPECT_NE(failed, TestFixture::s("")) << "a result without a match has no value";
		EXPECT_NE(failed, first);
		EXPECT_EQ(failed, typename TestFixture::result_type(match_error_codes::NoMatch));
		EXPECT_EQ(typename TestFixture::result_type(), typename TestFixture::result_type());

		// equal results have equal hashes
		const std::hash<typename TestFixture::result_type> hash;
		EXPECT_EQ(hash(first), hash(again));
		EXPECT_EQ(hash(first), first.get_hash());
		EXPECT_NE(hash(first), hash(all[1]));
		EXPECT_EQ(hash(failed), hash(typename TestFixture::result_type(match_error_codes::NoMatch)));
		const std::unordered_set<typename TestFixture::result_type> unique { first, again, all[0], all[1] };
		EXPECT_EQ(unique.size(), 2u);
	}

	TYPED_TEST(result_comparison_tests, dfa_results) {
		const typename TestFixture::regex_type expression(TestFixture::s("a+"));
		const auto subject = text<TestFixture::Utf>("baa");
		typename TestFixture::dfa_result_type first;
		typename TestFixture::dfa_result_type again;
		ASSERT_TRUE(expression.dfa_match(subject, first));
		ASSERT_TRUE(expression.dfa_match(subject, again, 1));
		EXPECT_EQ(first, again);
		EXPECT_EQ(first, TestFixture::s("aa"));
		EXPECT_EQ(first, match_error_codes::None);
		typename TestFixture::dfa_result_type later;
		ASSERT_TRUE(expression.dfa_match(subject, later, 2));
		EXPECT_NE(later, first) << "a match at another offset";
		typename TestFixture::dfa_result_type failed;
		EXPECT_FALSE(expression.dfa_match(text<TestFixture::Utf>("b"), failed));
		EXPECT_EQ(failed, match_error_codes::NoMatch);
		EXPECT_NE(failed, first);
		EXPECT_EQ(typename TestFixture::dfa_result_type(), typename TestFixture::dfa_result_type());

		const std::hash<typename TestFixture::dfa_result_type> hash;
		EXPECT_EQ(hash(first), hash(again));
		EXPECT_NE(hash(first), hash(later));
		EXPECT_EQ(hash(failed), failed.get_hash());
	}
} // namespace pcre2cpp::test
