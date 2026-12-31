// Finds a match after a search offset and reads its value and offsets.
// Output:
// Match result: 2 at: 2 (relative to the search offset: 0)
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>

int main() {
	const pcre2cpp::regex expression("\\d+");

	pcre2cpp::match_result result;
		if (expression.match("aa2", result, 2)) {
			std::cout << "Match result: " << result.get_result_value() << " at: " << result.get_result_global_offset()
					  << " (relative to the search offset: " << result.get_result_relative_offset() << ")\n";
		}
	return 0;
}
