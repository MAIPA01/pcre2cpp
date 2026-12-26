// utf_safe_string_view: the UTF of a long text is checked once, the searches do not check it again (in UTF mode PCRE2
// checks the text from the search offset to its end before every search).
// Output:
// valid: yes
// words: 3
// invalid at offset 2
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>
#include <string>

int main() {
	const pcre2cpp::regex word("\\w+", pcre2cpp::compile_options_bits::UTF | pcre2cpp::compile_options_bits::UCP);
	const std::string text = "zażółć gęślą jaźń";

	const auto safe		   = pcre2cpp::utf_safe_string_view::try_create(text);
	std::cout << "valid: " << (safe.has_value() ? "yes" : "no") << '\n';
		if (!safe.has_value()) { return 1; }

	// every search of the loop starts at a new offset and skips the UTF check
	size_t words  = 0;
	size_t offset = 0;
	pcre2cpp::match_result match;
		while (word.match(*safe, match, offset)) {
			++words;
			offset = match.get_result_global_offset() + match.get_result_size();
		}
	std::cout << "words: " << words << '\n';

	const pcre2cpp::utf_check_result result = pcre2cpp::utf_safe_string_view::check("ab\xC3");
		if (!result.is_valid()) { std::cout << "invalid at offset " << result.error_offset << '\n'; }
	return 0;
}
