// Environment of every test program: failed asserts of pcre2cpp must not open a dialog or stop in the debugger in MSVC
// debug builds (_DEBUG), the tests check the messages written to stderr.
#include <pch.hpp>

#if defined(_WIN32) && defined(_DEBUG)
#include <crtdbg.h>

namespace {
	[[maybe_unused]] const bool ReportModeSet = []() -> bool {
		_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_DEBUG);
		return true;
	}();
} // namespace
#endif
