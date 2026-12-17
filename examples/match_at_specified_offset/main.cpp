// Checks if a match starts exactly at an offset (anchored match).
// Output:
// match at 2: yes
// match at 1: no
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>

int main() {
	const pcre2cpp::regex expression("\\d+");

	std::cout << "match at 2: " << (expression.match_at("aa2", 2) ? "yes" : "no") << '\n';
	std::cout << "match at 1: " << (expression.match_at("aa2", 1) ? "yes" : "no") << '\n';
	return 0;
}
