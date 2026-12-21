// regex_cache: patterns read at run time (e.g. rules of a configuration) are compiled and JIT compiled only once, the
// cache returns copies of the compiled regexes (a copy does not compile again).
// Output:
// error: 2
// warning: 1
// patterns compiled: 2
#include <pcre2cpp/pcre2cpp.hpp>

#include <array>
#include <iostream>
#include <string_view>

int main() {
	const std::array<std::string_view, 4> lines = { "error: disk full", "warning: slow", "error: timeout", "info: ok" };
	const std::array<std::string_view, 2> rules = { "^error", "^warning" };

	pcre2cpp::regex_cache cache(16, pcre2cpp::jit_options_bits::Complete);
		for (const std::string_view rule : rules) {
			size_t count = 0;
				for (const std::string_view line : lines) {
						if (cache.get(rule).match(line)) { ++count; }
				}
			std::cout << rule.substr(1) << ": " << count << '\n';
		}
	std::cout << "patterns compiled: " << cache.size() << '\n';
	return 0;
}
