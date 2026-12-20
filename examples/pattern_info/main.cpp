// Information about a compiled pattern (pcre2_pattern_info) and about the PCRE2 library (pcre2_config).
// Output:
// groups: 3
// names: day=2 month=1 year=0
// min length: 10
// first code unit: yes
// can match empty: no
// unicode: yes
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>

int main() {
	const pcre2cpp::regex date("(?<year>\\d{4})-(?<month>\\d\\d)-(?<day>\\d\\d)");
	std::cout << "groups: " << date.get_sub_expressions_count() << '\n';
	std::cout << "names:";
		for (const auto& [name, idx] : date.get_named_sub_expressions()) { std::cout << ' ' << name << '=' << idx; }
	std::cout << '\n';
	std::cout << "min length: " << date.get_min_length() << '\n';
	std::cout << "first code unit: " << (date.get_first_code_units_table().has_value() ? "yes" : "no") << '\n';
	std::cout << "can match empty: " << (date.can_match_empty() ? "yes" : "no") << '\n';

	// the library: version, Unicode, JIT and default limits
	std::cout << "unicode: " << (pcre2cpp::is_pcre2_unicode_supported() ? "yes" : "no") << '\n';
	std::clog << "PCRE2 " << pcre2cpp::get_pcre2_version() << ", Unicode " << pcre2cpp::get_pcre2_unicode_version()
			  << ", JIT: " << (pcre2cpp::is_pcre2_jit_supported() ? pcre2cpp::get_pcre2_jit_target() : "no") << '\n';
	return 0;
}
