// Errors: a pattern of a user which cannot be compiled and the error code of a failed match.
// Output:
// the pattern "a(b" is wrong: error at 3 missing closing parenthesis
// no match: no match
// partial match: partial match
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>
#include <string_view>

int main() {
	// a constructor is for patterns written in the program (a wrong one fails an assert)
	const std::string_view user_pattern = "a(b";
	const auto compiled					= pcre2cpp::regex::try_compile(user_pattern);
		if (!compiled) {
			std::cout << "the pattern \"" << user_pattern << "\" is wrong: " << compiled.error().get_message() << '\n';
		}

	const pcre2cpp::regex expression("abc");
	pcre2cpp::match_result result;
		if (!expression.match("xyz", result) && result.get_error_code() == pcre2cpp::error_codes::NoMatch) {
			std::cout << "no match: " << result.get_error_message() << '\n';
		}
		if (!expression.match("xab", result, 0, pcre2cpp::match_options_bits::PartialHard)) {
			std::cout << "partial match: " << result.get_error_message() << '\n';
		}
	return 0;
}
