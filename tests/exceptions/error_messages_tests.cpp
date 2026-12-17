// Messages of PCRE2 error codes in every UTF type and the conversion of messages to UTF-8.
#include <pch.hpp>

#include <string>

namespace pcre2cpp::test {
	template<class T>
	class error_messages : public ::testing::Test {
	protected:
		static constexpr utf_type Utf = T::Value;
	};

	TYPED_TEST_SUITE(error_messages, all_utf_types, utf_type_names);

	// regression: the message had always 120 code units (the rest of the buffer were zeros)
	TYPED_TEST(error_messages, has_exact_length) {
		const auto message = generate_error_message<TestFixture::Utf>(PCRE2_ERROR_NOMATCH);
		EXPECT_EQ(message, str<TestFixture::Utf>("no match"));
		EXPECT_EQ(message.find(typename string_t<TestFixture::Utf>::value_type()), string_t<TestFixture::Utf>::npos);
	}

	TYPED_TEST(error_messages, describes_compile_errors) {
		const auto message = generate_error_message<TestFixture::Utf>(PCRE2_ERROR_MISSING_CLOSING_PARENTHESIS);
		EXPECT_EQ(utf8(message), "missing closing parenthesis");
	}

	TYPED_TEST(error_messages, is_empty_for_unknown_code) {
		EXPECT_TRUE(generate_error_message<TestFixture::Utf>(12'345).empty());
		EXPECT_TRUE(generate_error_message<TestFixture::Utf>(-12'345).empty());
	}

	TYPED_TEST(error_messages, adds_offset) {
		const auto message = generate_error_message<TestFixture::Utf>(PCRE2_ERROR_MISSING_CLOSING_PARENTHESIS, 17);
		EXPECT_EQ(utf8(message), "error at 17 missing closing parenthesis");
	}

	TYPED_TEST(error_messages, converts_to_utf8) {
		const auto text = str<TestFixture::Utf>("pattern error");
		EXPECT_EQ(convert_any_utf_to_utf8<TestFixture::Utf>(text), "pattern error");
	}

#if _PCRE2CPP_HAS_UTF16
	// regression: characters outside ASCII were cut to one byte
	TEST(error_messages_conversion, keeps_non_ascii_utf16) {
		EXPECT_EQ(convert_any_utf_to_utf8<utf_type::Utf16>(u"\x0142\xD83D\xDE00"), "\xC5\x82\xF0\x9F\x98\x80");
	}
#endif

#if _PCRE2CPP_HAS_UTF32
	TEST(error_messages_conversion, keeps_non_ascii_utf32) {
		EXPECT_EQ(convert_any_utf_to_utf8<utf_type::Utf32>(U"\x0142\x1F600"), "\xC5\x82\xF0\x9F\x98\x80");
	}
#endif
} // namespace pcre2cpp::test
