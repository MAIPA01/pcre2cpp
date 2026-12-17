// Errors: checking a pattern before compiling it and reading the error code of a failed match.
// Output:
// pattern "a(b" is valid: false
// no match: no match
// partial match: partial match
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>

int main() {
	std::cout << "pattern \"a(b\" is valid: " << std::boolalpha << pcre2cpp::is_pattern_valid("a(b") << '\n';

	const pcre2cpp::regex expression("abc");
	pcre2cpp::match_result result;
		if (!expression.match("xyz", result) && result.get_error_code() == pcre2cpp::match_error_codes::NoMatch) {
			std::cout << "no match: " << result.get_error_message() << '\n';
		}
		if (!expression.match("xab", result, 0, pcre2cpp::match_options_bits::PartialHard)) {
			std::cout << "partial match: " << result.get_error_message() << '\n';
		}
	return 0;
}
