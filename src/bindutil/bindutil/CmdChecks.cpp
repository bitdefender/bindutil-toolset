/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "pch.h"
#include "Commands.hpp"
#include "WindowsUtils.hpp"

EXTERN_C_START

NTSYSCALLAPI
NTSTATUS
NTAPI
ZwCreateSection(
    _Out_ PHANDLE SectionHandle,
    _In_ ACCESS_MASK DesiredAccess,
    _In_opt_ POBJECT_ATTRIBUTES ObjectAttributes,
    _In_opt_ PLARGE_INTEGER MaximumSize,
    _In_ ULONG SectionPageProtection,
    _In_ ULONG AllocationAttributes,
    _In_opt_ HANDLE FileHandle
);

typedef enum _SECTION_INHERIT {
    ViewShare = 1,
    ViewUnmap = 2
} SECTION_INHERIT;

NTSYSCALLAPI
NTSTATUS
NTAPI
ZwMapViewOfSection(
    _In_ HANDLE SectionHandle,
    _In_ HANDLE ProcessHandle,
    _Inout_ _At_(*BaseAddress, _Readable_bytes_(*ViewSize) _Writable_bytes_(*ViewSize) _Post_readable_byte_size_(*ViewSize)) PVOID* BaseAddress,
    _In_ ULONG_PTR ZeroBits,
    _In_ SIZE_T CommitSize,
    _Inout_opt_ PLARGE_INTEGER SectionOffset,
    _Inout_ PSIZE_T ViewSize,
    _In_ SECTION_INHERIT InheritDisposition,
    _In_ ULONG AllocationType,
    _In_ ULONG PageProtection
);

NTSYSCALLAPI
NTSTATUS
NTAPI
ZwUnmapViewOfSection(
    _In_ HANDLE ProcessHandle,
    _In_opt_ PVOID BaseAddress
);

typedef enum _MEMORY_INFORMATION_CLASS
{
    MemoryBasicInformation,                     // q: MEMORY_BASIC_INFORMATION
    MemoryWorkingSetInformation,                // q: MEMORY_WORKING_SET_INFORMATION
    MemoryMappedFilenameInformation,            // q: UNICODE_STRING
    MemoryRegionInformation,                    // q: MEMORY_REGION_INFORMATION
    MemoryWorkingSetExInformation,              // q: MEMORY_WORKING_SET_EX_INFORMATION // since VISTA
    MemorySharedCommitInformation,              // q: MEMORY_SHARED_COMMIT_INFORMATION // since WIN8
    MemoryImageInformation,                     // q: MEMORY_IMAGE_INFORMATION
    MemoryRegionInformationEx,                  // q: MEMORY_REGION_INFORMATION
    MemoryPrivilegedBasicInformation,           // q: MEMORY_BASIC_INFORMATION
    MemoryEnclaveImageInformation,              // q: MEMORY_ENCLAVE_IMAGE_INFORMATION // since REDSTONE3
    MemoryBasicInformationCapped,               // q: 10
    MemoryPhysicalContiguityInformation,        // q: MEMORY_PHYSICAL_CONTIGUITY_INFORMATION // since 20H1
    MemoryBadInformation,                       // q: MEMORY_BAD_INFORMATION // since WIN11
    MemoryBadInformationAllProcesses,           // qs: not implemented // since 22H1
    MemoryImageExtensionInformation,            // q: MEMORY_IMAGE_EXTENSION_INFORMATION // since 24H2
    MaxMemoryInfoClass
} MEMORY_INFORMATION_CLASS;

NTSYSCALLAPI
NTSTATUS
NTAPI
ZwQueryVirtualMemory(
    _In_ HANDLE ProcessHandle,
    _In_opt_ PVOID BaseAddress,
    _In_ MEMORY_INFORMATION_CLASS MemoryInformationClass,
    _Out_writes_bytes_(MemoryInformationLength) PVOID MemoryInformation,
    _In_ SIZE_T MemoryInformationLength,
    _Out_opt_ PSIZE_T ReturnLength
);

EXTERN_C_END

bool CheckLinkUsingSection(CommandArguments Args)
{
    if (Args.size() != 2)
    {
        return false;
    }

    auto path = Args[1];
    auto handle = make_handle(CreateFileW(path.data(),
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr));
    if (INVALID_HANDLE_VALUE == handle.get())
    {
        LOG_ERR(L"CreateFileW failed with status {:d}", GetLastError());
        return false;
    }

    HANDLE sectionHandle = nullptr;
    OBJECT_ATTRIBUTES objectAttributes = { 0 };
    InitializeObjectAttributes(&objectAttributes, nullptr, 0, nullptr, nullptr);
    auto status = ZwCreateSection(&sectionHandle,
        SECTION_QUERY | SECTION_MAP_READ,
        &objectAttributes,
        nullptr,
        PAGE_READONLY,
        SEC_COMMIT,
        handle.get());
    if (!NT_SUCCESS(status))
    {
        LOG_ERR(L"ZwCreateSection failed with status {:#010x}", (ULONG)status);
        return false;
    }
    unique_handle section = make_handle(sectionHandle);

    PVOID sectionBase = nullptr;
    SIZE_T sectionSize = 0;
    status = ZwMapViewOfSection(sectionHandle,
        GetCurrentProcess(),
        &sectionBase,
        0,
        0,
        nullptr,
        &sectionSize,
        ViewUnmap,
        0,
        PAGE_READONLY);
    if (!NT_SUCCESS(status))
    {
        LOG_ERR(L"ZwMapViewOfSection failed with status {:#010x}", (ULONG)status);
        return false;
    }

    SIZE_T objectNameLen = 0;
    status = ZwQueryVirtualMemory(GetCurrentProcess(),
        sectionBase,
        MemoryMappedFilenameInformation,
        nullptr,
        objectNameLen,
        &objectNameLen);
    if (0 == objectNameLen)
    {
        LOG_ERR(L"ZwQueryVirtualMemory returned 0 length");
        ZwUnmapViewOfSection(sectionHandle, sectionBase);
        return false;
    }

    std::unique_ptr<BYTE[]> buff{ new BYTE[objectNameLen]{0} };
    PUNICODE_STRING objectName = reinterpret_cast<PUNICODE_STRING>(buff.get());

    status = ZwQueryVirtualMemory(GetCurrentProcess(),
        sectionBase,
        MemoryMappedFilenameInformation,
        objectName,
        objectNameLen,
        &objectNameLen);
    ZwUnmapViewOfSection(sectionHandle, sectionBase);
    if (!NT_SUCCESS(status))
    {
        LOG_ERR(L"ZwQueryVirtualMemory failed with status {:#010x}", (ULONG)status);
        return false;
    }

    std::wstring_view mappingPath(objectName->Buffer, MBYTE_TO_WCHAR(objectName->Length));
    LOG_MSG(L"{:s} -> {:s}", path, mappingPath);
    return true;
}
