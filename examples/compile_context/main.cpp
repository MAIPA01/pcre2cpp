// Compile context: newline, extra options (PCRE2_EXTRA_*) and limits of compiling.
// Output:
// lines: 2
// whole word: yes, inside a word: no
// too long pattern: pattern string is longer than the limit set by the application
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>
#include <vector>

int main() {
	using pcre2cpp::compile_options_bits;

	// only LF is a newline: ^ does not match after CR
	pcre2cpp::compile_context lf;
	lf.set_newline(pcre2cpp::newline_type::Lf);
	const pcre2cpp::regex lines("^\\w", compile_options_bits::Multiline, lf);
	std::vector<pcre2cpp::match_result> results;
	lines.match_all("a\nb\rc", results);
	std::cout << "lines: " << results.size() << '\n';

	// the pattern matches only whole words
	pcre2cpp::compile_context words;
	words.set_extra_options(pcre2cpp::extra_compile_options_bits::MatchWord);
	const pcre2cpp::regex cat("cat", compile_options_bits::None, words);
	std::cout << "whole word: " << (cat.match("a cat") ? "yes" : "no")
			  << ", inside a word: " << (cat.match("concatenate") ? "yes" : "no") << '\n';

	// limits are compile errors
	pcre2cpp::compile_context limits;
	limits.set_max_pattern_length(10);
		if (!pcre2cpp::is_pattern_valid("a very long pattern", compile_options_bits::None, limits)) {
			std::cout << "too long pattern: "
					  << pcre2cpp::generate_error_message<pcre2cpp::default_utf_type>(PCRE2_ERROR_PATTERN_STRING_TOO_LONG)
					  << '\n';
		}
	return 0;
}
