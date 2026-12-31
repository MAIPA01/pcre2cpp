// Checks if a text contains a match of a pattern.
// Output:
// "2" matches
// "a" does not match
// "a2" matches
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>
#include <string_view>

int main() {
	const pcre2cpp::regex expression("\\d+");

		for (const std::string_view text : { "2", "a", "a2" }) {
			std::cout << '"' << text << "\" " << (expression.match(text) ? "matches" : "does not match") << '\n';
		}
	return 0;
}
