// Errors: a pattern which cannot be compiled and the error code of a failed match.
// Output:
// wrong pattern: error at 3 missing closing parenthesis
// no match: no match
// partial match: partial match
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>

int main() {
	const pcre2cpp::regex wrong("a(b");
		if (!wrong.is_valid()) { std::cout << "wrong pattern: " << wrong.get_error_message() << '\n'; }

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
