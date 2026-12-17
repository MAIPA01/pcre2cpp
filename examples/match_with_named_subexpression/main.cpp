// Reads named groups of a match; an optional group can have no value.
// Output:
// <number>: 23 at: 2
// <letter> has value: false
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>

int main() {
	const pcre2cpp::regex expression("(?<number>\\d+)(?<letter>[a-z])?");

	pcre2cpp::match_result result;
		if (expression.match("ab23", result, 1)) {
			std::cout << "<number>: " << result.get_sub_result_value("number")
					  << " at: " << result.get_sub_result_global_offset("number") << '\n';
			std::cout << "<letter> has value: " << std::boolalpha << result.has_sub_value("letter") << '\n';
		}
	return 0;
}
