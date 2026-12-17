// Matches exactly at an offset and reads the result; without a match at the offset the result has no value.
// Output:
// Match result: 2 at: 2
// No match at 1, has value: false
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>

int main() {
	const pcre2cpp::regex expression("\\d+");

	pcre2cpp::match_result result;
		if (expression.match_at("aa2", result, 2)) {
			std::cout << "Match result: " << result.get_result_value() << " at: " << result.get_result_global_offset() << '\n';
		}
		if (!expression.match_at("aa2", result, 1)) {
			std::cout << "No match at 1, has value: " << std::boolalpha << result.has_value() << '\n';
		}
	return 0;
}
