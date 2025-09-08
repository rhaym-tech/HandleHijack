#include <utils.h>

/*
* The ultimate insane function that retrieves the Process ID of a given process name in a very cool way.
* Big thanks to lad2334 for sending me the 14 minutes tutorial about how to get a process ID.
* This has changed my life as I was a corny guy who use documented stuff like CreateToolhelp32Snapshot and Process32First/Next to find the PID.
*/
DWORD utils::GetProcessID(const std::wstring& processName) {
	ULONG returnLength = sizeof(SYSTEM_PROCESS_INFORMATION);
	std::vector<BYTE> buffer(returnLength);
	NTSTATUS status = STATUS_SUCCESS;

	do {
		if(buffer.size() != returnLength) buffer.resize(returnLength);
		status = ZwQuerySystemInformation(SystemProcessInformation, buffer.data(), buffer.size(), &returnLength);
	} while (status == STATUS_INFO_LENGTH_MISMATCH);

	SYSTEM_PROCESS_INFORMATION* procInfo = reinterpret_cast<SYSTEM_PROCESS_INFORMATION*>(buffer.data());

	if (!NT_SUCCESS(status)) {
		std::cerr << "[ERROR] ZwQuerySystemInformation failed" << std::endl;
		return 0;
	}

	while (true) {
		if (procInfo->ImageName.Buffer && wcscmp(procInfo->ImageName.Buffer, processName.c_str()) == 0) {
			return reinterpret_cast<DWORD>(procInfo->UniqueProcessId);
		}

		if (procInfo->NextEntryOffset == 0) return 0;

		procInfo = reinterpret_cast<SYSTEM_PROCESS_INFORMATION*>(reinterpret_cast<BYTE*>(procInfo) + procInfo->NextEntryOffset);
	}
}

#include <tlhelp32.h>
DWORD_PTR utils::GetModuleBaseAddress(DWORD processID, const std::wstring& moduleName) {
    std::wcout << L"[INFO] Searching for module: " << moduleName << std::endl;

    MODULEENTRY32 me32 = { sizeof(MODULEENTRY32) };
    HANDLE hModuleSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, processID);
    if (hModuleSnap == INVALID_HANDLE_VALUE) {
        std::wcout << L"[ERROR] Failed to create module snapshot." << std::endl;
        return 0;
    }

    if (Module32First(hModuleSnap, &me32)) {
        do {
            if (!_wcsicmp(me32.szModule, moduleName.c_str())) {
                std::wcout << L"[INFO] Found module: " << me32.szModule << L" with base address: Ox"
                    << reinterpret_cast<void*>(me32.modBaseAddr) << std::endl;
                CloseHandle(hModuleSnap);
                return reinterpret_cast<DWORD_PTR>(me32.modBaseAddr);
            }
        } while (Module32Next(hModuleSnap, &me32));
    }

    std::wcout << L"[ERROR] Module not found." << std::endl;
    CloseHandle(hModuleSnap);
    return 0;
}

void useless_utils::testRead(DWORD pid, HANDLE ourHijackedHandle) {
	constexpr std::ptrdiff_t dwLocalPlayerPawn = 0x1BF2490;
	const PVOID address = reinterpret_cast<PVOID>(utils::GetModuleBaseAddress(pid, L"client.dll") + dwLocalPlayerPawn);

	uintptr_t localPlayer{};
	NTSTATUS status = ZwReadVirtualMemory(ourHijackedHandle, address, &localPlayer, sizeof(uintptr_t), nullptr);

	std::cout << "[READ] dwLocalPlayerPawn from 0x" << std::hex << address
		<< " Size= 8 bytes"
		<< " Status=" << (NT_SUCCESS(status) ? "OK" : "FAIL")
		<< " NTSTATUS=0x" << std::hex << status << std::endl;
	std::cout << "[VALUE] LocalPlayerPawn=0x" << localPlayer << std::endl;
}