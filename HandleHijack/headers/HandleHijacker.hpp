#pragma once
#include <includes.h>
#include <HandleGuard.h>

#define max_handles_for_leak_detection 100 // Defines a threshold for maximum handles allowed to be open in the current process. Comment this to disable this check.

class HandleHijacker {
public:
    static HANDLE hijackExitingHandle(DWORD targetPID, ACCESS_MASK desiredAccess) {

        if (!HandleHijacker::EnableSeDebugPrivilege()) {
            HandleHijacker::LogStatus(PRIVILEGE_ADJUSTMENT_FAILURE);
            return nullptr;
        }

        OBJECT_ATTRIBUTES Obj_Attribute{ sizeof(OBJECT_ATTRIBUTES), nullptr, nullptr, 0L, nullptr };
        CLIENT_ID clientID{ nullptr, nullptr };
		ULONG returnLength = sizeof(SYSTEM_HANDLE_INFORMATION);
        std::vector<BYTE> buffer(returnLength);
        NTSTATUS status = STATUS_SUCCESS;

        do {
            buffer.resize(returnLength);
			status = ZwQuerySystemInformation(SystemHandleInformation, buffer.data(), static_cast<ULONG>(buffer.size()), &returnLength);
        } while (status == STATUS_INFO_LENGTH_MISMATCH);

        if (!NT_SUCCESS(status)) {
            LogStatus(NT_QUERY_SYSTEM_INFORMATION_FAILURE);
            return nullptr;
        }

        PSYSTEM_HANDLE_INFORMATION hInfo = reinterpret_cast<PSYSTEM_HANDLE_INFORMATION>(buffer.data());

        HandleGuard procHandle;
        HandleGuard hijackedHandle;
        bool handleFound = false;

        for (unsigned int i = 0; i < hInfo->HandleCount; ++i) {

#ifdef max_handles_for_leak_detection
            if (CheckHandleLeakage()) {
                CleanUpHandle(procHandle.h);
                CleanUpHandle(hijackedHandle.h);
                CleanUpHandleInfo(hInfo);
                LogStatus(HANDLE_LEAKAGE_DETECTED);
                return nullptr;
            }
#endif

            if (!IsHandleValid((HANDLE)hInfo->Handles[i].Handle)) continue;
            if (hInfo->Handles[i].ObjectTypeNumber != ProcessHandleType) continue;

            clientID.UniqueProcess = (HANDLE)(ULONG_PTR)hInfo->Handles[i].ProcessId;
            clientID.UniqueThread = nullptr;

            status = ZwOpenProcess(procHandle.put(), PROCESS_DUP_HANDLE, &Obj_Attribute, &clientID);
            if (!IsHandleValid(procHandle.get()) || !NT_SUCCESS(status)) continue;

            status = ZwDuplicateObject(procHandle.get(), reinterpret_cast<HANDLE>(static_cast<uintptr_t>(hInfo->Handles[i].Handle)),
                ZwCurrentProcess, hijackedHandle.put(),
                desiredAccess, 0, 0);

            if (!IsHandleValid(hijackedHandle.get()) || !NT_SUCCESS(status)) continue;
            if (GetProcessId(hijackedHandle.get()) != targetPID) {
                hijackedHandle.reset();
                continue;
            }

            handleFound = true;
            break;
        }
        if (handleFound) {
            LogStatus(SUCCESS);
            return hijackedHandle.release();
        }
        else {
            LogStatus(NO_HANDLES_TO_HIJACK);
            return nullptr;
        }
    }
private:
    static bool EnableSeDebugPrivilege() {
        HANDLE hToken;
        if (ZwOpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &hToken) == 0) {
            TOKEN_PRIVILEGES tp;
            tp.PrivilegeCount = 1;
            tp.Privileges[0].Luid.LowPart = SeDebugPrivilege;
            tp.Privileges[0].Luid.HighPart = 0;
            tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
            ZwAdjustPrivilegesToken(hToken, FALSE, &tp, sizeof(tp), nullptr, nullptr);
            ZwClose(hToken);
            return true;
        }

        return false;
    }

#ifdef max_handles_for_leak_detection
    static bool CheckHandleLeakage() {
        DWORD numOfOpenHandles = 0;
        GetProcessHandleCount(GetCurrentProcess(), &numOfOpenHandles);
        return max_handles_for_leak_detection > 0 && numOfOpenHandles > max_handles_for_leak_detection;
    }
#endif

    static bool IsHandleValid(HANDLE handle) {
        return handle && handle != INVALID_HANDLE_VALUE;
    }

    static void CleanUpHandle(HANDLE& handle) {
        if (handle && handle != INVALID_HANDLE_VALUE) {
            CloseHandle(handle);
        }
        handle = nullptr;
    }

    static void CleanUpHandleInfo(SYSTEM_HANDLE_INFORMATION*& hInfo) {
        delete[] hInfo;
        hInfo = nullptr;
    }

    static void LogStatus(HandleHijackExitStatus status) {
        switch (status) {
        case SUCCESS:
            std::cout << "[INFO] Successfully hijacked a handle" << std::endl;
            return;
        case PRIVILEGE_ADJUSTMENT_FAILURE:
            std::cout << "[ERROR] Failed to hijack handle: ZwAdjustPrivilegesToken failed" << std::endl;
            break;
        case BAD_HEAP_ALLOCATION:
            std::cout << "[ERROR] Failed to hijack handle: bad heap allocation" << std::endl;
            break;
        case NT_QUERY_SYSTEM_INFORMATION_FAILURE:
            std::cout << "[ERROR] Failed to hijack handle: ZwQuerySystemInformation failed" << std::endl;
            break;
        case HANDLE_LEAKAGE_DETECTED:
            std::cout << "[ERROR] Failed to hijack handle: Handle leakage detected!" << std::endl;
            break;
        case NO_HANDLES_TO_HIJACK:
            std::cout << "[ERROR] Failed to hijack handle: no suitable handles found" << std::endl;
            break;
        }
    }
};