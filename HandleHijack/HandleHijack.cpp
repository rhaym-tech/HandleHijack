/*
* HandleHijack - Example of hijacking a handle to another process and with desired access rights.
* Author: rhaym 2024 - 2025
*/

#include <includes.h>
#include <utils.h>
#include <HandleHijacker.hpp>

int main() {
	DWORD pid = utils::GetProcessID(L"cs2.exe");

	if (pid == 0) {
		std::cerr << "[ERROR] Could not find cs2.exe process" << std::endl;
		return 1;
	}

	std::cout << "[INFO] Found cs2.exe with PID: " << pid << std::endl;

	HANDLE hijackedHandle = HandleHijacker::hijackExitingHandle(pid, PROCESS_ALL_ACCESS);

	if (!hijackedHandle) {
		std::cerr << "[ERROR] Failed to hijack a handle to cs2.exe" << std::endl;
		return 1;
	}

	std::cout << "[INFO] Successfully hijacked a handle to cs2.exe! 0x" << hijackedHandle << std::endl;

	useless_utils::testRead(pid, hijackedHandle);
}