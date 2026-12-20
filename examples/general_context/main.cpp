// Custom memory allocation of PCRE2: every memory block of a regex is allocated by the allocator of the general
// context (raw functions or, like here, any standard allocator, e.g. std::pmr::polymorphic_allocator).
// Output:
// matched: 42
// memory in use: yes
// memory after the regex: 0 bytes
#include <pcre2cpp/pcre2cpp.hpp>

#include <cstddef>
#include <iostream>
#include <memory>
#include <string>

/// @brief Standard allocator which counts the bytes in use.
template<class T>
struct counting_allocator {
	using value_type = T;

	size_t* bytes	 = nullptr;

	explicit counting_allocator(size_t* const counter) noexcept : bytes(counter) {}

	template<class U>
	explicit counting_allocator(const counting_allocator<U>& other) noexcept : bytes(other.bytes) {}

	T* allocate(const size_t count) {
		*bytes += count * sizeof(T);
		return std::allocator<T>().allocate(count);
	}

	void deallocate(T* const pointer, const size_t count) noexcept {
		*bytes -= count * sizeof(T);
		std::allocator<T>().deallocate(pointer, count);
	}

	template<class U>
	bool operator==(const counting_allocator<U>& other) const noexcept {
		return bytes == other.bytes;
	}

	template<class U>
	bool operator!=(const counting_allocator<U>& other) const noexcept {
		return bytes != other.bytes;
	}
};

int main() {
	size_t bytes = 0;
	// the allocator is referenced: it has to outlive the regex
	counting_allocator<char> allocator(&bytes);
	{
		pcre2cpp::compile_context context;
		context.set_general_context(pcre2cpp::general_context(pcre2cpp::allocator(allocator)));

		// the compiled pattern, the match data and the match context use the allocator
		const pcre2cpp::regex expression("\\d+", pcre2cpp::compile_options_bits::None, context);
		const std::string text = "answer: 42";
		pcre2cpp::match_result result;
			if (expression.match(text, result)) { std::cout << "matched: " << result.get_result_value() << '\n'; }
		std::cout << "memory in use: " << (bytes != 0 ? "yes" : "no") << '\n';
	}
	std::cout << "memory after the regex: " << bytes << " bytes\n";
	return 0;
}
