// Callouts: (?C) items of a pattern call a function during matching, it can also reject a match.
// Output:
// callouts: 1 "even"
// callout 1 at 4, group: 1234
// callout 0 (even) at 4
// even number: 1234
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>
#include <string>

int main() {
	// (?C1) is a numbered callout, (?C"even") a callout with a string
	pcre2cpp::regex expression("(\\d+)(?C1)(?C\"even\")");

	std::cout << "callouts:";
		for (const auto& callout : expression.get_callouts()) {
				if (callout.callout_string.empty()) { std::cout << ' ' << callout.callout_number; }
				else { std::cout << " \"" << callout.callout_string << '"'; }
		}
	std::cout << '\n';

	pcre2cpp::match_context context;
	context.set_callout([](const pcre2cpp::callout_block& block) -> int {
		if (block.get_callout_number() == 1) {
			// called for every length of the group which is tried, print only the first one
				if (block.get_sub_result_size(0) == 4) {
					std::cout << "callout 1 at " << block.get_current_position() << ", group: " << block.get_sub_result_value(0)
							  << '\n';
				}
			return 0;
		}
	const auto group   = block.get_sub_result_value(0);
	const bool is_even = (group.back() - '0') % 2 == 0;
		if (is_even) {
			std::cout << "callout 0 (" << block.get_callout_string() << ") at " << block.get_current_position() << '\n';
		}
	// a positive value fails the match here: an odd number is not accepted
	return is_even ? 0 : 1;
	});
	expression.set_match_context(context);

	pcre2cpp::match_result result;
		if (expression.match("1234", result)) { std::cout << "even number: " << result.get_result_value() << '\n'; }
	return 0;
}
