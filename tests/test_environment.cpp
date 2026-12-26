// Environment of every test program: failed asserts of pcre2cpp must not open a dialog or stop in the debugger in MSVC
// debug builds (_DEBUG), the tests check the messages written to stderr.
#include <pch.hpp>

#if defined(_WIN32) && defined(_DEBUG)
#include <crtdbg.h>

namespace {
	/// @brief Writes failed asserts of the CRT to the debugger.
	bool set_report_mode() noexcept {
		_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_DEBUG);
		return true;
	}

	[[maybe_unused]] const bool report_mode_set = set_report_mode();
} // namespace
#endif
