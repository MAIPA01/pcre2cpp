// Finds every match in a text (like the /g modifier of Perl).
// Output:
// 23 at: 7
// 3 at: 17
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>
#include <vector>

int main() {
	const pcre2cpp::regex expression("\\d+");

	std::vector<pcre2cpp::match_result> results;
		if (expression.match_all("Ala ma 23 lata i 3 koty", results)) {
				for (const auto& result : results) {
					std::cout << result.get_result_value() << " at: " << result.get_result_global_offset() << '\n';
				}
		}
	return 0;
}
