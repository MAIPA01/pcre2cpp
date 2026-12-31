// UTF-16 (u16regex) and UTF-32 (u32regex) work like UTF-8 with their string types; offsets are in code units.
// Output:
// UTF-16 match at: 4 (size: 3)
// UTF-32 match at: 4 (size: 3)
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>

int main() {
	using pcre2cpp::compile_options_bits;

	const pcre2cpp::u16regex utf16(u"\\p{L}+", compile_options_bits::UTF);
	pcre2cpp::u16match_result utf16_result;
		if (utf16.match(u"123 \x017C\x00F3\x0142", utf16_result)) {
			std::cout << "UTF-16 match at: " << utf16_result.get_result_global_offset()
					  << " (size: " << utf16_result.get_result_size() << ")\n";
		}

	const pcre2cpp::u32regex utf32(U"\\p{L}+", compile_options_bits::UTF);
	pcre2cpp::u32match_result utf32_result;
		if (utf32.match(U"123 \x017C\x00F3\x0142", utf32_result)) {
			std::cout << "UTF-32 match at: " << utf32_result.get_result_global_offset()
					  << " (size: " << utf32_result.get_result_size() << ")\n";
		}
	return 0;
}
