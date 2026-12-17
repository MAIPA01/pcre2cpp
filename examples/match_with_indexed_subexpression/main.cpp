// Reads the groups (subexpressions) of a match by their index (0 is the first group).
// Output:
// Sub match 0: 23 at: 2
// Sub match 1: a at: 4
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>

int main() {
	const pcre2cpp::regex expression("(\\d+)(a)");

	pcre2cpp::match_result result;
		if (expression.match("ab23a", result, 1)) {
				for (size_t i = 0; i != result.get_sub_results_count(); ++i) {
					std::cout << "Sub match " << i << ": " << result.get_sub_result_value(i)
							  << " at: " << result.get_sub_result_global_offset(i) << '\n';
				}
		}
	return 0;
}
