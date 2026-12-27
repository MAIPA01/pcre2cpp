// Lazy ranges: matches (live results without copies), split and replace with a function.
#include <pch.hpp>

#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#if _PCRE2CPP_HAS_CXX20
#include <algorithm>
#include <ranges>
#endif

namespace pcre2cpp::test {
	/// @brief True when matches(Text) can be called on a Regex (a temporary regex or string is deleted).
	template<class Regex, class Text, class = void>
	struct can_get_matches : std::false_type {};

	template<class Regex, class Text>
	struct can_get_matches<Regex, Text, std::void_t<decltype(std::declval<Regex>().matches(std::declval<Text>()))>>
		: std::true_type {};

	/// @brief True when split(Text) can be called on a Regex.
	template<class Regex, class Text, class = void>
	struct can_split : std::false_type {};

	template<class Regex, class Text>
	struct can_split<Regex, Text, std::void_t<decltype(std::declval<Regex>().split(std::declval<Text>()))>> : std::true_type {};

	using default_string = string_t<default_utf_type>;

	static_assert(can_get_matches<const regex&, const default_string&>::value);
	static_assert(!can_get_matches<regex, const default_string&>::value, "a temporary regex is deleted");
	static_assert(!can_get_matches<const regex&, default_string>::value, "a temporary string is deleted");
	static_assert(can_split<const regex&, regex::string_view_type>::value);
	static_assert(!can_split<regex, regex::string_view_type>::value);
	static_assert(!can_split<const regex&, default_string>::value);
	static_assert(std::is_same_v<std::iterator_traits<match_range::iterator>::iterator_category, std::input_iterator_tag>);
#if _PCRE2CPP_HAS_CXX20
	static_assert(std::ranges::view<match_range> && std::ranges::input_range<match_range>);
	static_assert(std::ranges::view<split_range> && std::ranges::input_range<split_range>);
#endif

	template<class T>
	class match_range_tests : public ::testing::Test {
	protected:
		static constexpr utf_type utf = T::value;
		using regex_type			  = basic_regex<utf>;
		using result_type			  = basic_match_result<utf>;
		using string_type			  = string_t<utf>;
		using view_type				  = typename regex_type::string_view_type;

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<utf>(ascii); }

		[[nodiscard]] static auto t(const std::string_view ascii) { return text<utf>(ascii); }

		/// @brief Strings of ASCII texts.
		template<class... Ascii>
		[[nodiscard]] static std::vector<string_type> list(const Ascii&... ascii) {
			return { str<utf>(ascii)... };
		}

		/// @brief Values of all matches of the range.
		[[nodiscard]] static std::vector<string_type> values(basic_match_range<utf> range) {
			std::vector<string_type> found;
				for (const result_type& match : range) { found.emplace_back(match.get_result_value()); }
			return found;
		}

		/// @brief Parts of a split text.
		[[nodiscard]] static std::vector<string_type> parts(basic_split_range<utf> range) {
			std::vector<string_type> found;
				for (const view_type part : range) { found.emplace_back(part); }
			return found;
		}
	};

	TYPED_TEST_SUITE(match_range_tests, all_utf_types, utf_type_names);

	TYPED_TEST(match_range_tests, finds_the_matches_of_match_all) {
		const typename TestFixture::regex_type expression(TestFixture::s("(\\w)\\w*|x*"));
		const auto subject = TestFixture::t("ab, c\r\nd");
		std::vector<typename TestFixture::result_type> all;
		EXPECT_TRUE(expression.match_all(subject, all, 1));
		size_t idx = 0;
			for (const auto& match : expression.matches(subject, 1)) {
				ASSERT_LT(idx, all.size());
				EXPECT_EQ(match.get_result_global_offset(), all[idx].get_result_global_offset()) << idx;
				EXPECT_EQ(match.get_result_value(), all[idx].get_result_value()) << idx;
				EXPECT_EQ(match.get_sub_result_value(0), all[idx].get_sub_result_value(0)) << idx;
				EXPECT_EQ(match.get_search_offset(), 1u);
				++idx;
			}
		EXPECT_EQ(idx, all.size());
	}

	TYPED_TEST(match_range_tests, values_and_live_data) {
		typename TestFixture::regex_type expression(TestFixture::s("a(*MARK:A)\\Kb|c(*MARK:C)"));
		static_cast<void>(expression.jit_compile());
		auto range = expression.matches(TestFixture::t("ab c"));
		auto match = range.begin();
		ASSERT_NE(match, range.end());
		EXPECT_EQ(match->get_result_value(), TestFixture::s("b"));
		EXPECT_EQ(match->get_start_char_global_offset(), 0u);
		EXPECT_EQ(match->get_mark(), TestFixture::s("A"));
		++match;
		ASSERT_NE(match, range.end());
		EXPECT_EQ(match->get_result_value(), TestFixture::s("c"));
		EXPECT_EQ(match->get_mark(), TestFixture::s("C"));
		match++;
		EXPECT_EQ(match, range.end());
		EXPECT_EQ(range.end(), match);
		EXPECT_EQ(range.get_error_code(), match_error_codes::None);
		++match;
		EXPECT_EQ(match, range.end()) << "advancing the end does nothing";
	}

	TYPED_TEST(match_range_tests, copy_of_a_result_keeps_its_value) {
		const typename TestFixture::regex_type expression(TestFixture::s("\\d+"));
		std::vector<typename TestFixture::result_type> kept;
			for (const auto& match : expression.matches(TestFixture::t("1 22 333"))) { kept.push_back(match); }
		ASSERT_EQ(kept.size(), 3u);
		EXPECT_EQ(kept[0].get_result_value(), TestFixture::s("1"));
		EXPECT_EQ(kept[1].get_result_value(), TestFixture::s("22"));
		EXPECT_EQ(kept[2].get_result_value(), TestFixture::s("333"));
		EXPECT_EQ(TestFixture::values(expression.matches(TestFixture::t("4 5"))), TestFixture::list("4", "5"));
	}

	TYPED_TEST(match_range_tests, empty_and_failed_searches) {
		const typename TestFixture::regex_type expression(TestFixture::s("a"));
		EXPECT_TRUE(TestFixture::values(expression.matches(TestFixture::t("bbb"))).empty());
		EXPECT_TRUE(TestFixture::values(expression.matches(TestFixture::t("a"), 2)).empty());

		auto bad_offset = expression.matches(TestFixture::t("a"), 2);
		EXPECT_EQ(bad_offset.begin(), bad_offset.end());
		EXPECT_EQ(bad_offset.get_error_code(), match_error_codes::BadOffset);

		basic_match_range<TestFixture::utf> empty;
		EXPECT_EQ(empty.begin(), empty.end());
		EXPECT_EQ(empty.get_error_code(), match_error_codes::Null);
	}

	TYPED_TEST(match_range_tests, split) {
		const typename TestFixture::regex_type comma(TestFixture::s(",\\s*"));
		EXPECT_EQ(TestFixture::parts(comma.split(TestFixture::t("a, b,,c"))), TestFixture::list("a", "b", "", "c"));
		EXPECT_EQ(TestFixture::parts(comma.split(TestFixture::t(",a,"))), TestFixture::list("", "a", ""));
		EXPECT_EQ(TestFixture::parts(comma.split(TestFixture::t("abc"))), TestFixture::list("abc"));
		EXPECT_EQ(TestFixture::parts(comma.split(TestFixture::t(""))), TestFixture::list(""));
		// an empty match splits too (like re.split of Python)
		const typename TestFixture::regex_type empty_matches(TestFixture::s("x*"));
		EXPECT_EQ(TestFixture::parts(empty_matches.split(TestFixture::t("abc"))), TestFixture::list("", "a", "b", "c", ""));

		// a limit of splits, the groups of the separators and skipped empty parts
		EXPECT_EQ(TestFixture::parts(comma.split(TestFixture::t("a, b, c"), 1)), TestFixture::list("a", "b, c"));
		EXPECT_EQ(TestFixture::parts(comma.split(TestFixture::t("a,,b"), 0, split_options_bits::SkipEmpty)),
		  TestFixture::list("a", "b"));
		const typename TestFixture::regex_type operators(TestFixture::s("([+*])|(-)"));
		EXPECT_EQ(TestFixture::parts(operators.split(TestFixture::t("1+2-3"))), TestFixture::list("1", "2", "3"))
		  << "the groups are not read without KeepGroups";
		EXPECT_EQ(TestFixture::parts(operators.split(TestFixture::t("1+2-3"), 0, split_options_bits::KeepGroups)),
		  TestFixture::list("1", "+", "", "2", "", "-", "3"));
		EXPECT_EQ(TestFixture::parts(operators.split(TestFixture::t("+1-"), 1,
					split_options_bits::KeepGroups | split_options_bits::SkipEmpty)),
		  TestFixture::list("+", "1-"));
		const typename TestFixture::regex_type spaces(TestFixture::s(" "));
		EXPECT_TRUE(TestFixture::parts(spaces.split(TestFixture::t("  "), 0, split_options_bits::SkipEmpty)).empty());

		auto range = comma.split(TestFixture::t("a"));
		auto part  = range.begin();
		EXPECT_EQ(*part, TestFixture::s("a"));
		EXPECT_EQ(part->size(), 1u);
		EXPECT_EQ(range.get_error_code(), match_error_codes::None);
		EXPECT_NE(part, range.end());
		++part;
		EXPECT_EQ(part, range.end());

		basic_split_range<TestFixture::utf> empty;
		EXPECT_EQ(empty.begin(), empty.end()) << "no parts without a regex";
		EXPECT_EQ(empty.get_error_code(), match_error_codes::Null);
	}

	TYPED_TEST(match_range_tests, replace_with_a_function) {
		const typename TestFixture::regex_type expression(TestFixture::s("(\\w)(\\w*)"));
		const auto subject = TestFixture::t("ab cd e");
		EXPECT_EQ(expression.replace(subject,
					[](const typename TestFixture::result_type& match) -> typename TestFixture::string_type {
						return typename TestFixture::string_type(match.get_sub_result_value(1)) +
							   typename TestFixture::string_type(match.get_sub_result_value(0));
					}),
		  TestFixture::s("ba dc e"));
		// the text before the offset is kept, a function can return a view
		EXPECT_EQ(expression.replace(
					subject, [](const typename TestFixture::result_type& match) { return match.get_sub_result_value(0); }, 2
				  ),
		  TestFixture::s("ab c e"));
		EXPECT_EQ(expression.replace(TestFixture::t("!?"), [](const auto&) { return TestFixture::s("x"); }),
		  TestFixture::s("!?"));
	}

	TYPED_TEST(match_range_tests, callout_exception_ends_the_range) {
		typename TestFixture::regex_type expression(TestFixture::s("a(?C1)"));
		basic_match_context<TestFixture::utf> context;
		size_t calls = 0;
		context.set_callout([&calls](const auto&) -> int {
			if (++calls == 2) { throw std::runtime_error("stop"); }
		return 0;
		});
		expression.set_match_context(context);
		auto range = expression.matches(TestFixture::t("aaa"));
		auto match = range.begin();
		EXPECT_EQ(match->get_result_global_offset(), 0u);
		EXPECT_THROW(++match, std::runtime_error);
		EXPECT_EQ(match, range.end());
		EXPECT_EQ(range.get_error_code(), match_error_codes::Callout);
	}

	TYPED_TEST(match_range_tests, lazy_views_of_groups) {
		const typename TestFixture::regex_type expression(TestFixture::s("(\\d+)-(x)?(\\d+)"));
		const auto subject = TestFixture::t("a 12-34");
		auto values		   = [&]() -> auto {
			// the view keeps the result: it is valid after the result is destroyed
			typename TestFixture::result_type result;
			EXPECT_TRUE(expression.match(subject, result));
			return result.get_sub_results_values();
		}();
		ASSERT_EQ(values.size(), 3u);
		EXPECT_FALSE(values.empty());
		EXPECT_EQ(values[0], TestFixture::s("12"));
		EXPECT_TRUE(values[1].empty()) << "a group without value";
		std::vector<typename TestFixture::string_type> copied;
			for (const auto value : values) { copied.emplace_back(value); }
		EXPECT_EQ(copied, TestFixture::list("12", "", "34"));
		EXPECT_EQ(values.to_vector().size(), 3u);
		auto first = values.begin();
		EXPECT_EQ(*first++, TestFixture::s("12"));
		EXPECT_NE(first, values.end());
		const auto other = values;
		EXPECT_NE(values.begin(), other.begin()) << "iterators of different views";
		EXPECT_EQ(other.begin(), other.begin());

		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(subject, result));
		EXPECT_FALSE(result.get_sub_results()[1].has_value());
		EXPECT_EQ(result.get_sub_results()[2]->relative_offset, 3u);
		EXPECT_EQ(result.get_sub_results_sizes()[2], 2u);
		EXPECT_TRUE(typename TestFixture::result_type().get_sub_results_values().empty());
		EXPECT_TRUE(typename TestFixture::result_type::template sub_results_view<size_t>().empty());
#if _PCRE2CPP_HAS_CXX20
		static_assert(std::ranges::view<typename TestFixture::result_type::template sub_results_view<size_t>>);
		static_assert(std::ranges::forward_range<typename TestFixture::result_type::sub_match_values>);
		EXPECT_EQ(std::ranges::count_if(values, [](const auto value) { return !value.empty(); }), 2);
#endif
	}

	TYPED_TEST(match_range_tests, groups_in_structured_bindings) {
		const typename TestFixture::regex_type expression(TestFixture::s("(\\d+)-(x)?(\\d+)"));
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(TestFixture::t("a 12-34"), result));
		const auto [first, none, last, out_of_range] = result.template get_sub_results_values<4>();
		EXPECT_EQ(first, TestFixture::s("12"));
		EXPECT_TRUE(none.empty()) << "a group without value";
		EXPECT_EQ(last, TestFixture::s("34"));
		EXPECT_TRUE(out_of_range.empty()) << "the pattern has 3 groups";
		EXPECT_TRUE(static_cast<bool>(result.template get_sub_results_values<1>()));
		const typename TestFixture::result_type empty;
		EXPECT_FALSE(static_cast<bool>(empty.template get_sub_results_values<1>()));
		static_assert(noexcept(result.template get_sub_results_values<2>()), "no allocation");
#if _PCRE2CPP_HAS_CXX26 && __cpp_structured_bindings >= 202'403l
			if (const auto [number] = empty.template get_sub_results_values<1>()) { ADD_FAILURE() << "no match"; }
			else { EXPECT_TRUE(number.empty()); }
#endif
	}

#if _PCRE2CPP_HAS_CXX20
	TYPED_TEST(match_range_tests, ranges_algorithms) {
		const typename TestFixture::regex_type expression(TestFixture::s("\\d"));
		EXPECT_EQ(std::ranges::distance(expression.matches(TestFixture::t("1a2b3"))), 3);
		std::vector<size_t> offsets;
			for (const auto& match : expression.matches(TestFixture::t("1a2b3")) | std::views::take(2)) {
				offsets.push_back(match.get_result_global_offset());
			}
		const std::vector<size_t> expected { 0, 2 };
		EXPECT_EQ(offsets, expected);
		const typename TestFixture::regex_type comma(TestFixture::s(","));
		EXPECT_EQ(std::ranges::count_if(comma.split(TestFixture::t("a,,b")), [](const auto part) { return part.empty(); }), 1);
	}
#endif

// the lazy ranges with the views of C++26
#ifdef __cpp_lib_ranges_concat
	TYPED_TEST(match_range_tests, concat_view) {
		const typename TestFixture::regex_type comma(TestFixture::s(","));
		std::vector<typename TestFixture::string_type> parts;
			for (const auto part : std::views::concat(comma.split(TestFixture::t("a,b")), comma.split(TestFixture::t("c")))) {
				parts.emplace_back(part);
			}
		EXPECT_EQ(parts, TestFixture::list("a", "b", "c"));

		const typename TestFixture::regex_type digits(TestFixture::s("(\\d)(\\d)"));
		typename TestFixture::result_type first;
		typename TestFixture::result_type second;
		ASSERT_TRUE(digits.match(TestFixture::t("12"), first));
		ASSERT_TRUE(digits.match(TestFixture::t("34"), second));
		const auto groups = std::views::concat(first.get_sub_results_values(), second.get_sub_results_values());
		EXPECT_EQ(groups.size(), 4u);
		EXPECT_EQ(std::ranges::count(groups, TestFixture::s("3")), 1);
	}
#endif
#ifdef __cpp_lib_ranges_cache_latest
	TYPED_TEST(match_range_tests, cache_latest_view) {
		// the filter and the loop read the same value: the function is called once for every match
		const typename TestFixture::regex_type expression(TestFixture::s("\\d"));
		size_t calls		= 0;
		const auto position = [&calls](const typename TestFixture::result_type& match) -> size_t {
			++calls;
			return match.get_result_global_offset();
		};
		std::vector<size_t> offsets;
			for (const size_t offset : expression.matches(TestFixture::t("1a2b3")) | std::views::transform(position) |
										 std::views::cache_latest | std::views::filter([](const size_t at) { return at != 2; })) {
				offsets.push_back(offset);
			}
		const std::vector<size_t> expected { 0, 4 };
		EXPECT_EQ(offsets, expected);
		EXPECT_EQ(calls, 3u);
	}
#endif
} // namespace pcre2cpp::test
