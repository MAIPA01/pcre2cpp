// basic_match_view, basic_match_views, match_all_views and for_each_match: the same matches as match_all without copies.
#include <pch.hpp>

#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace pcre2cpp::test {
	static_assert(std::is_same_v<std::iterator_traits<match_views::const_iterator>::value_type, match_view>);
	static_assert(std::is_nothrow_move_constructible_v<match_views>);

	template<class T>
	class match_view_tests : public ::testing::Test {
	protected:
		static constexpr utf_type Utf = T::Value;
		using regex_type			  = basic_regex<Utf>;
		using result_type			  = basic_match_result<Utf>;
		using view_type				  = basic_match_view<Utf>;
		using views_type			  = basic_match_views<Utf>;
		using string_type			  = string_t<Utf>;

		[[nodiscard]] static regex_type make(const std::string_view pattern,
		  const compile_options opts = compile_options_bits::None) {
			return regex_type(str<Utf>(pattern), opts);
		}

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<Utf>(ascii); }

		/// @brief Expects that the view and the result are the same match.
		static void expect_same(const view_type& view, const result_type& result) {
			EXPECT_EQ(view.get_search_offset(), result.get_search_offset());
			EXPECT_EQ(view.get_result_global_offset(), result.get_result_global_offset());
			EXPECT_EQ(view.get_result_relative_offset(), result.get_result_relative_offset());
			EXPECT_EQ(view.get_result_size(), result.get_result_size());
			EXPECT_EQ(string_type(view.get_result_value()), result.get_result_value());
			ASSERT_EQ(view.get_sub_results_count(), result.get_sub_results_count());
				for (size_t i = 0; i != view.get_sub_results_count() + 1; ++i) {
					EXPECT_EQ(view.has_sub_value(i), result.has_sub_value(i));
					EXPECT_EQ(view.get_sub_result_global_offset(i), result.get_sub_result_global_offset(i));
					EXPECT_EQ(view.get_sub_result_relative_offset(i), result.get_sub_result_relative_offset(i));
					EXPECT_EQ(view.get_sub_result_in_result_offset(i), result.get_sub_result_in_result_offset(i));
					EXPECT_EQ(view.get_sub_result_size(i), result.get_sub_result_size(i));
					EXPECT_EQ(string_type(view.get_sub_result_value(i)), result.get_sub_result_value(i));
				}
			const result_type copy = view.to_match_result();
			EXPECT_EQ(copy.get_result_value(), result.get_result_value());
			EXPECT_EQ(copy.get_result_global_offset(), result.get_result_global_offset());
			EXPECT_EQ(copy.get_sub_results_values(), result.get_sub_results_values());
			EXPECT_EQ(copy.get_sub_results_global_offsets(), result.get_sub_results_global_offsets());
		}

		/// @brief Expects that match_all_views and for_each_match find the same matches as match_all.
		static void expect_same_matches(const regex_type& expression, const std::string_view text, const size_t offset = 0) {
			const string_type subject = s(text);
			std::vector<result_type> results;
			expression.match_all(subject, results, offset);
			const views_type views = expression.match_all_views(subject, offset);
			ASSERT_EQ(views.size(), results.size());
			EXPECT_EQ(views.empty(), results.empty());
			EXPECT_EQ(views.get_search_offset(), offset);
			EXPECT_EQ(views.get_text().data(), subject.data());
				for (size_t i = 0; i != results.size(); ++i) { expect_same(views[i], results[i]); }

			size_t idx		   = 0;
			const size_t count = expression.for_each_match(
			  subject, [&](const view_type& view) -> void { expect_same(view, results[idx++]); }, offset
			);
			EXPECT_EQ(count, results.size());
		}
	};

	TYPED_TEST_SUITE(match_view_tests, all_utf_types, utf_type_names);

	TYPED_TEST(match_view_tests, same_matches_as_match_all) {
		TestFixture::expect_same_matches(TestFixture::make("(\\d+)(?:-(\\w+))?"), "12-ab 3 45-c");
		TestFixture::expect_same_matches(TestFixture::make("(\\d+)(?:-(\\w+))?"), "12-ab 3 45-c", 4);
		TestFixture::expect_same_matches(TestFixture::make("a*"), "baaac");
		TestFixture::expect_same_matches(TestFixture::make(""), "abc");
		TestFixture::expect_same_matches(TestFixture::make("x"), "abc");
		TestFixture::expect_same_matches(TestFixture::make("(?m)^"), "a\r\nb\nc");
		// \K: groups before the start of the match have no value, a match ending before its start stops the search
		TestFixture::expect_same_matches(TestFixture::make("(a)\\Kb"), "abab");
		compile_context context;
		context.set_extra_options(extra_compile_options_bits::AllowLookaroundBSK);
		const typename TestFixture::regex_type lookahead(TestFixture::s("(?=ab\\K)"), compile_options_bits::None, context);
		TestFixture::expect_same_matches(lookahead, "ab");
		// one match: \K in the lookahead sets the start after the end, the result is empty at the start
		typename TestFixture::result_type result;
		ASSERT_TRUE(lookahead.match(TestFixture::s("ab"), result));
		EXPECT_EQ(result.get_result_global_offset(), 2u);
		EXPECT_EQ(result.get_result_size(), 0u);
	}

	TYPED_TEST(match_view_tests, named_groups) {
		const auto expression = TestFixture::make("(?<num>\\d+)(?<word>[a-z])?");
		const auto text		  = TestFixture::s("1a 2");
		const auto views	  = expression.match_all_views(text);
		ASSERT_EQ(views.size(), 2u);
		const auto first = views[0];
		EXPECT_TRUE(first.has_sub_value(TestFixture::s("num")));
		EXPECT_EQ(first.get_sub_result_value(TestFixture::s("word")), TestFixture::s("a"));
		EXPECT_EQ(first.get_sub_result_global_offset(TestFixture::s("word")), 1u);
		EXPECT_EQ(first.get_sub_result_relative_offset(TestFixture::s("word")), 1u);
		EXPECT_EQ(first.get_sub_result_in_result_offset(TestFixture::s("word")), 1u);
		EXPECT_EQ(first.get_sub_result_size(TestFixture::s("num")), 1u);
		EXPECT_FALSE(views[1].has_sub_value(TestFixture::s("word")));
		EXPECT_FALSE(views[1].has_sub_value(TestFixture::s("missing")));
		EXPECT_TRUE(views[1].get_sub_result_value(TestFixture::s("word")).empty());
		EXPECT_EQ(views[1].get_sub_result_global_offset(TestFixture::s("word")), TestFixture::view_type::BadOffset);
	}

	TYPED_TEST(match_view_tests, unknown_name_is_reported) {
		const auto expression = TestFixture::make("(?<num>\\d)");
		const auto text		  = TestFixture::s("1");
		const auto views	  = expression.match_all_views(text);
		ASSERT_EQ(views.size(), 1u);
		PCRE2CPP_EXPECT_MISUSE(static_cast<void>(views[0].get_sub_result_value(TestFixture::s("missing"))),
		  basic_match_result_exception<TestFixture::Utf>, "Subexpression with provided name 'missing' not found");
	}

	TYPED_TEST(match_view_tests, iteration) {
		const auto expression = TestFixture::make("\\d");
		const auto text		  = TestFixture::s("1a2b3");
		const auto views	  = expression.match_all_views(text);
		std::vector<typename TestFixture::string_type> values;
			for (const auto view : views) { values.emplace_back(view.get_result_value()); }
		const std::vector<typename TestFixture::string_type> expected_values { TestFixture::s("1"), TestFixture::s("2"),
			TestFixture::s("3") };
		EXPECT_EQ(values, expected_values);

		auto it = views.begin();
		EXPECT_EQ((*it++).get_result_value(), TestFixture::s("1"));
		EXPECT_EQ((*it).get_result_value(), TestFixture::s("2"));
		EXPECT_NE(it, views.end());
		++it;
		++it;
		EXPECT_EQ(it, views.end());
		EXPECT_EQ(typename TestFixture::views_type::const_iterator(), typename TestFixture::views_type::const_iterator());
		const auto other_views = expression.match_all_views(text);
		EXPECT_NE(views.begin(), other_views.begin()) << "iterators of different views";

		const auto results = views.to_match_results();
		ASSERT_EQ(results.size(), 3u);
		EXPECT_EQ(results[2].get_result_global_offset(), 4u);
	}

	TYPED_TEST(match_view_tests, for_each_match_can_stop) {
		const auto expression = TestFixture::make("\\d");
		size_t calls		  = 0;
		const size_t count	  = expression.for_each_match(TestFixture::s("1234"), [&](const auto& view) -> bool {
			++calls;
			return view.get_result_value() != TestFixture::s("2");
		});
		EXPECT_EQ(count, 2u);
		EXPECT_EQ(calls, 2u);
	}

	TYPED_TEST(match_view_tests, views_outlive_regex) {
		const auto text = TestFixture::s("x1");
		typename TestFixture::views_type views;
		EXPECT_TRUE(views.empty());
		EXPECT_EQ(views.size(), 0u);
		EXPECT_EQ(views.begin(), views.end());
		{
			const auto expression = TestFixture::make("(?<d>\\d)");
			views				  = expression.match_all_views(text);
		}
		ASSERT_EQ(views.size(), 1u);
		EXPECT_EQ(views[0].get_sub_result_value(TestFixture::s("d")), TestFixture::s("1"));
	}

#if _PCRE2CPP_HAS_ASSERTS
	TYPED_TEST(match_view_tests, invalid_regex_has_no_matches) {
		std::optional<typename TestFixture::regex_type> expression;
		static_cast<void>(capture_stderr([&]() -> void { expression.emplace(TestFixture::make("(")); }));
		ASSERT_TRUE(expression.has_value());
		EXPECT_TRUE(expression->match_all_views(TestFixture::s("a")).empty());
		EXPECT_EQ(expression->for_each_match(TestFixture::s("a"), [](const auto&) -> void {}), 0u);
	}
#endif
} // namespace pcre2cpp::test
