// Conversions of messages between UTF-8, UTF-16 and UTF-32.
#include <pch.hpp>

#include <string>
#include <string_view>

namespace pcre2cpp::test {
	TEST(string_utils, append_utf8_encodes_every_length) {
		std::string out;
		utils::append_utf8(out, U'A');
		utils::append_utf8(out, U'\x00E9');	 // é, 2 bytes
		utils::append_utf8(out, U'\x20AC');	 // €, 3 bytes
		utils::append_utf8(out, U'\x1F600'); // 😀, 4 bytes
		EXPECT_EQ(out, "A\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80");
	}

	TEST(string_utils, append_utf8_encodes_boundaries) {
		std::string out;
		utils::append_utf8(out, U'\x7F');
		utils::append_utf8(out, U'\x80');
		utils::append_utf8(out, U'\x7FF');
		utils::append_utf8(out, U'\x800');
		utils::append_utf8(out, U'\xFFFF');
		utils::append_utf8(out, U'\x10000');
		utils::append_utf8(out, U'\x10FFFF');
		EXPECT_EQ(out, "\x7F\xC2\x80\xDF\xBF\xE0\xA0\x80\xEF\xBF\xBF\xF0\x90\x80\x80\xF4\x8F\xBF\xBF");
	}

	TEST(string_utils, append_utf8_replaces_invalid_code_points) {
		std::string out;
		utils::append_utf8(out, static_cast<char32_t>(0x11'0000));
		utils::append_utf8(out, static_cast<char32_t>(0xD800));
		utils::append_utf8(out, static_cast<char32_t>(0xDFFF));
		EXPECT_EQ(out, "\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD");
	}

	TEST(string_utils, to_utf8_copies_utf8) {
		EXPECT_EQ(utils::to_utf8(std::string_view("za\xC5\xBC\xC3\xB3\xC5\x82\xC4\x87")), "za\xC5\xBC\xC3\xB3\xC5\x82\xC4\x87");
		EXPECT_EQ(utils::to_utf8(std::string_view()), "");
	}

	TEST(string_utils, to_utf8_converts_utf16_with_surrogate_pairs) {
		EXPECT_EQ(utils::to_utf8(std::u16string_view(u"a\x00E9\x20AC")), "a\xC3\xA9\xE2\x82\xAC");
		EXPECT_EQ(utils::to_utf8(std::u16string_view(u"\xD83D\xDE00")), "\xF0\x9F\x98\x80");
	}

	TEST(string_utils, to_utf8_replaces_unpaired_surrogates) {
		const char16_t high_only[] = { 0xD83D, u'a', 0 };
		const char16_t low_only[]  = { 0xDE00, 0 };
		const char16_t high_last[] = { u'a', 0xD83D, 0 };
		EXPECT_EQ(utils::to_utf8(std::u16string_view(high_only)), "\xEF\xBF\xBD"
																  "a");
		EXPECT_EQ(utils::to_utf8(std::u16string_view(low_only)), "\xEF\xBF\xBD");
		EXPECT_EQ(utils::to_utf8(std::u16string_view(high_last)), "a\xEF\xBF\xBD");
	}

	TEST(string_utils, to_utf8_converts_utf32) {
		EXPECT_EQ(utils::to_utf8(std::u32string_view(U"a\x1F600")), "a\xF0\x9F\x98\x80");
		const char32_t invalid[] = { 0x11'0000, 0 };
		EXPECT_EQ(utils::to_utf8(std::u32string_view(invalid)), "\xEF\xBF\xBD");
	}

	TEST(string_utils, widen_ascii_keeps_characters) {
		EXPECT_EQ(utils::widen_ascii<char>("abc"), "abc");
		EXPECT_EQ(utils::widen_ascii<char16_t>("abc 123"), u"abc 123");
		EXPECT_EQ(utils::widen_ascii<char32_t>(""), U"");
		EXPECT_EQ(str<default_utf_type>("x").size(), 1u);
	}
} // namespace pcre2cpp::test
