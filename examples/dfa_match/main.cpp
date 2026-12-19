// The DFA algorithm finds every match at the first matching offset, the longest first.
// Output:
// at 4: 3 matches
// <a> <b> <c>
// <a> <b>
// <a>
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>

int main() {
	const pcre2cpp::regex expression("<.*>");

	pcre2cpp::dfa_match_result result;
		if (expression.dfa_match("tag <a> <b> <c>", result)) {
			std::cout << "at " << result.get_result_global_offset() << ": " << result.get_matches_count() << " matches\n";
				for (const auto& value : result.get_matches_values()) { std::cout << value << '\n'; }
		}
	return 0;
}
