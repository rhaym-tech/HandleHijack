/*
* We define some undocumented WinAPI structs and types here
* For ntdll routines you can either link ntdll.lib or your own syscall wrappers with assembly
* I will link the ntdll.lib here
* 
* AND I CHOOSE Zw FUNCTIONS CAUSE THEY SOUND COOLER TO ME (both of Nt and Zw have same behavior in usermode)
*/

#define ZwCurrentProcess ( (HANDLE)(LONG_PTR) -1 ) 
typedef SSIZE_T ssize_t;

// Constants
constexpr int SeDebugPrivilege = 20;
constexpr int ProcessHandleType = 0x7;

enum UndocumentedSystemInformationClass {
	SystemHandleInformation = 16,
};

// STRUCTURES NEEDED FOR HANDLE INFORMATION:
typedef struct SYSTEM_HANDLE_TABLE_ENTRY_INFO_T
{
    ULONG ProcessId;
    BYTE ObjectTypeNumber;
    BYTE Flags;
    USHORT Handle;
    PVOID Object;
    ACCESS_MASK GrantedAccess;
} SYSTEM_HANDLE, * PSYSTEM_HANDLE; // shortened it cause I ain't writing allat

typedef CLIENT_ID *PCLIENT_ID;

typedef struct SYSTEM_HANDLE_INFORMATION_T
{
    ULONG HandleCount;
    SYSTEM_HANDLE Handles[1];
} SYSTEM_HANDLE_INFORMATION, * PSYSTEM_HANDLE_INFORMATION;

// NTDLL FUNCTION PROTOTYPES:
extern "C" {
    NTSTATUS ZwReadVirtualMemory(
        HANDLE ProcessHandle,
        PVOID BaseAddress,
        PVOID Buffer,
        SIZE_T BufferSize,
        PSIZE_T NumberOfBytesRead
    );

    NTSTATUS ZwDuplicateObject(
        HANDLE SourceProcessHandle,
        HANDLE SourceHandle,
        HANDLE TargetProcessHandle,
        PHANDLE TargetHandle,
        ACCESS_MASK DesiredAccess,
        ULONG Attributes,
        ULONG Options
    );

    NTSTATUS ZwOpenProcess(
        PHANDLE ProcessHandle,
        ACCESS_MASK DesiredAccess,
        POBJECT_ATTRIBUTES ObjectAttributes,
        PCLIENT_ID ClientId
    );

    NTSTATUS ZwQuerySystemInformation(
        ULONG SystemInformationClass,
        PVOID SystemInformation,
        size_t SystemInformationLength,
        PULONG ReturnLength
    );

    NTSTATUS ZwAdjustPrivilegesToken(
        HANDLE TokenHandle,
        BOOLEAN DisableAllPrivileges,
        PTOKEN_PRIVILEGES NewState,
        ULONG BufferLength,
        PTOKEN_PRIVILEGES PreviousState,
        PULONG ReturnLength
    );

    NTSTATUS ZwOpenProcessToken(
        HANDLE ProcessHandle,
        ACCESS_MASK DesiredAccess,
        PHANDLE TokenHandle
    );

    NTSTATUS ZwClose(HANDLE Handle);
}