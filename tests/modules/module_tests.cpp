// pcre2cpp through import pcre2cpp; (PCRE2CPP_BUILD_MODULES): the names of namespace pcre2cpp are exported, macros
// come from the headers.
#include <fmt/format.h>
#include <gtest/gtest.h>

#include <memory>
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
	EXPECT_NE(result.get_result_global_offset(), pcre2cpp::match_result::bad_offset);
}

TEST(module, match_all_and_options) {
	const pcre2cpp::u16regex expression(u"\\d");
	std::vector<pcre2cpp::u16match_result> results;
	EXPECT_TRUE(expression.match_all(u"1a2b3", results));
	EXPECT_EQ(results.size(), 3u);
	EXPECT_FALSE(expression.match_at(u"a1", 0, pcre2cpp::match_options_bits::NotEmpty | pcre2cpp::match_options_bits::NotBOL));
	EXPECT_TRUE(pcre2cpp::is_pattern_valid<pcre2cpp::utf_type::Utf32>(U"\\w+"));
	EXPECT_EQ(pcre2cpp::default_utf_type, pcre2cpp::utf_type::Utf8);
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

	std::vector<pcre2cpp::match_result> results;
	EXPECT_TRUE(expression.match_all("1 22", results));
	ASSERT_EQ(results.size(), 2u);
	EXPECT_EQ(results[1].get_sub_result_value("d"), "22");
	EXPECT_FALSE(expression.get_named_sub_expressions().empty());

	// the rest of the PCRE2 API
	const pcre2cpp::convert_result glob = pcre2cpp::convert_pattern("*.txt", pcre2cpp::convert_options_bits::Glob);
	EXPECT_FALSE(glob.has_error());
	EXPECT_FALSE(pcre2cpp::get_pcre2_version().empty());
	pcre2cpp::compile_context tables;
	tables.set_character_tables(pcre2cpp::character_tables::from_current_locale())
	  .set_general_context(pcre2cpp::general_context(pcre2cpp::allocator::of<std::allocator<char>>()));
	EXPECT_TRUE(pcre2cpp::regex("a", pcre2cpp::compile_options_bits::None, tables).match("a"));
	pcre2cpp::jit_free_unused_memory();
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

TEST(module, ranges_text_and_format) {
	const pcre2cpp::regex expression("(?<n>\\d+)");
	const std::string text = "a1 b22";
	size_t found		   = 0;
		for (const pcre2cpp::match_result& match : expression.matches(text)) { found += match.get_result_size(); }
	EXPECT_EQ(found, 3u);
	std::vector<std::string_view> parts;
		for (const std::string_view part : expression.split(text)) { parts.push_back(part); }
	EXPECT_EQ(parts.size(), 3u);
	EXPECT_EQ(expression.replace(text, [](const pcre2cpp::match_result&) { return std::string("#"); }), "a# b#");

	const pcre2cpp::utf_safe_string_view safe(text);
	pcre2cpp::match_result result;
	EXPECT_TRUE(expression.match(safe, result));
	EXPECT_EQ(fmt::format("{:n:>3}", result), "  1");
	EXPECT_TRUE(pcre2cpp::standard_allocator<std::allocator<int>>);

	EXPECT_EQ(expression, pcre2cpp::regex("(?<n>\\d+)"));
	EXPECT_EQ(std::hash<pcre2cpp::regex>()(expression), expression.get_hash());
	EXPECT_EQ(result, "1");
	EXPECT_EQ(to_string(result.get_error_code()), "None");
	EXPECT_EQ(pcre2cpp::to_string(pcre2cpp::newline_type::MaxNum), "Nul");
	const auto [number] = result.get_sub_results_values<1>();
	EXPECT_EQ(number, "1");
	EXPECT_EQ(expression.substitute(result, "#").get_result_value(), "a# b22");
	size_t parts_count = 0;
		for (const std::string_view part : expression.split(text, 1, pcre2cpp::split_options_bits::KeepGroups)) {
			parts_count += part.empty() ? 0 : 1;
		}
	EXPECT_EQ(parts_count, 3u);
	pcre2cpp::release_thread_match_data();
}
