// pcre2cpp through import pcre2cpp; (PCRE2CPP_BUILD_MODULES): the names of namespace pcre2cpp are exported, macros
// come from the headers.
#include <gtest/gtest.h>

#include <string>
#include <string_view>
#include <vector>

import pcre2cpp;

TEST(module, match_with_groups) {
	const pcre2cpp::regex expression("(?<number>\\d+)(?<letter>[a-z])?", pcre2cpp::compile_options_bits::Caseless);
	ASSERT_TRUE(expression.is_valid());

	pcre2cpp::match_result result;
	ASSERT_TRUE(expression.match("ab23C", result, 1));
	EXPECT_EQ(result.get_result_value(), "23C");
	EXPECT_EQ(result.get_sub_result_value("number"), "23");
	EXPECT_EQ(result.get_sub_result_global_offset("letter"), 4u);
	EXPECT_NE(result.get_result_global_offset(), pcre2cpp::match_result::BadOffset);
}

TEST(module, match_all_and_options) {
	const pcre2cpp::u16regex expression(u"\\d");
	std::vector<pcre2cpp::u16match_result> results;
	EXPECT_TRUE(expression.match_all(u"1a2b3", results));
	EXPECT_EQ(results.size(), 3u);
	EXPECT_FALSE(expression.match_at(u"a1", 0, pcre2cpp::match_options_bits::NotEmpty | pcre2cpp::match_options_bits::NotBOL));
	EXPECT_TRUE(pcre2cpp::is_pattern_valid<pcre2cpp::utf_type::Utf32>(U"\\w+"));
	EXPECT_EQ(pcre2cpp::DefaultUtfType, pcre2cpp::utf_type::Utf8);
}

TEST(module, errors) {
	const pcre2cpp::regex expression("abc");
	pcre2cpp::match_result result;
	EXPECT_FALSE(expression.match("xyz", result));
	EXPECT_EQ(result.get_error_code(), pcre2cpp::match_error_codes::NoMatch);
	EXPECT_EQ(pcre2cpp::generate_error_message<pcre2cpp::utf_type::Utf8>(-1), "no match");
}

TEST(module, features_of_pcre2) {
	pcre2cpp::compile_context compile;
	compile.set_newline(pcre2cpp::newline_type::Lf).set_extra_options(pcre2cpp::extra_compile_options_bits::MatchWord);
	pcre2cpp::regex expression("(?<d>\\d+)(?C1)", pcre2cpp::compile_options_bits::None, compile);
	static_cast<void>(expression.jit_compile(pcre2cpp::jit_options_bits::Complete));

	size_t callouts = 0;
	pcre2cpp::match_context context;
	context.set_match_limit(1000).set_callout([&callouts](const pcre2cpp::callout_block&) -> int {
		++callouts;
		return 0;
	});
	expression.set_match_context(context);

	const pcre2cpp::match_views views = expression.match_all_views("1 22");
	EXPECT_EQ(views.size(), 2u);
	EXPECT_EQ(views[1].get_sub_result_value("d"), "22");
	EXPECT_GT(callouts, 0u);
	EXPECT_EQ(expression.get_callouts().size(), 1u);

	const pcre2cpp::substitute_result replaced =
	  expression.substitute("1 22", "<$0>", 0, pcre2cpp::substitute_options_bits::Global);
	EXPECT_EQ(replaced.get_result_value(), "<1> <22>");

	pcre2cpp::dfa_match_result dfa;
	EXPECT_TRUE(expression.dfa_match("x 7", dfa, 0, pcre2cpp::dfa_match_options_bits::Shortest));
	EXPECT_EQ(dfa.get_result_value(), "7");

	const auto regexes = pcre2cpp::regex::deserialize(expression.serialize());
	ASSERT_EQ(regexes.size(), 1u);
	EXPECT_TRUE(regexes[0].match("5"));
}
