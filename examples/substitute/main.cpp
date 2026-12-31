// Replaces matches: groups in the replacement, all matches and extended replacements.
// Output:
// first: <1> and 22
// all: <1> and <22> (2 replacements)
// swapped: host@user
// upper: HELLO world
// error: error at 5 expected closing curly bracket in replacement string
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>

int main() {
	using pcre2cpp::substitute_options_bits;

	const pcre2cpp::regex numbers("\\d+");
	std::cout << "first: " << numbers.substitute("1 and 22", "<$0>")->value << '\n';

	const auto all = numbers.substitute("1 and 22", "<$0>", 0, substitute_options_bits::Global);
	std::cout << "all: " << all->value << " (" << all->substitutions_count << " replacements)\n";

	const pcre2cpp::regex email("(?<user>\\w+)@(?<host>\\w+)");
	std::cout << "swapped: " << email.substitute("user@host", "${host}@${user}")->value << '\n';

	const pcre2cpp::regex word("\\w+");
	std::cout << "upper: " << word.substitute("hello world", "\\U$0", 0, substitute_options_bits::Extended)->value << '\n';

	const auto wrong = word.substitute("hello", "ab${1");
		if (!wrong) { std::cout << "error: " << wrong.error().get_message() << '\n'; }
	return 0;
}
