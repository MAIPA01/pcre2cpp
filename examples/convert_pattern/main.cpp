// Converts a glob and a POSIX pattern to PCRE2 patterns.
// Output:
// notes.txt: yes
// dir/notes.txt: no
// src/a/main.cpp: yes
// posix: yes
// error: error at 2 missing terminating ] for character class
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>

int main() {
	using pcre2cpp::convert_options_bits;

	// paths separated by /: * does not match the separator, ** does
	pcre2cpp::convert_context context;
	context.set_glob_separator('/');

	const pcre2cpp::regex text_files(pcre2cpp::convert_pattern("*.txt", convert_options_bits::Glob, context).get_pattern());
	std::cout << "notes.txt: " << (text_files.match("notes.txt") ? "yes" : "no") << '\n';
	std::cout << "dir/notes.txt: " << (text_files.match("dir/notes.txt") ? "yes" : "no") << '\n';

	const pcre2cpp::regex sources(pcre2cpp::convert_pattern("src/**/*.cpp", convert_options_bits::Glob, context).get_pattern());
	std::cout << "src/a/main.cpp: " << (sources.match("src/a/main.cpp") ? "yes" : "no") << '\n';

	const pcre2cpp::regex posix(pcre2cpp::convert_pattern("a\\{2\\}", convert_options_bits::PosixBasic).get_pattern());
	std::cout << "posix: " << (posix.match("baab") ? "yes" : "no") << '\n';

	const pcre2cpp::convert_result error = pcre2cpp::convert_pattern("[a", convert_options_bits::Glob);
		if (error.has_error()) { std::cout << "error: " << error.get_error_message() << '\n'; }
	return 0;
}
