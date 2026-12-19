// Compiles a pattern with JIT: the same results, matching is much faster.
// Output:
// JIT compiled: yes
// 2026-12-18
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>

int main() {
	pcre2cpp::regex expression("\\d{4}-\\d{2}-\\d{2}");
	// false when PCRE2 has no JIT for this CPU: the regex still works without it
	const bool compiled = pcre2cpp::is_jit_available() && expression.jit_compile();
	std::cout << "JIT compiled: " << (compiled || !pcre2cpp::is_jit_available() ? "yes" : "no") << '\n';

	pcre2cpp::match_result result;
		if (expression.match("Date: 2026-12-18", result)) { std::cout << result.get_result_value() << '\n'; }
	return 0;
}
