#include "includes.h"

namespace utils {
	DWORD GetProcessID(const std::wstring& processName);
	DWORD_PTR GetModuleBaseAddress(DWORD processID, const std::wstring& moduleName);
}

namespace useless_utils {
	void testRead(DWORD pid, HANDLE ourHijackedHandle);
}