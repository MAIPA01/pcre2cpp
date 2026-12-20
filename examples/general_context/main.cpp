// Custom memory allocation of PCRE2: every memory block of a regex is allocated by the functions of the general context.
// Output:
// matched: 42
// memory blocks in use: yes
// memory blocks after the regex: 0
#include <pcre2cpp/pcre2cpp.hpp>

#include <cstddef>
#include <iostream>
#include <new>

int main() {
	size_t live_blocks = 0;
	{
		pcre2cpp::compile_context context;
		context.set_general_context(pcre2cpp::general_context(
		  [&live_blocks](const size_t size) -> void* {
			  ++live_blocks;
			  return ::operator new(size, std::nothrow);
		  },
		  [&live_blocks](void* const pointer) -> void {
			  --live_blocks;
			  ::operator delete(pointer);
		  }
		));

		// the compiled pattern, the match data and the match context use the allocator
		const pcre2cpp::regex expression("\\d+", pcre2cpp::compile_options_bits::None, context);
		const std::string text = "answer: 42";
		pcre2cpp::match_result result;
			if (expression.match(text, result)) { std::cout << "matched: " << result.get_result_value() << '\n'; }
		std::cout << "memory blocks in use: " << (live_blocks != 0 ? "yes" : "no") << '\n';
	}
	std::cout << "memory blocks after the regex: " << live_blocks << '\n';
	return 0;
}
