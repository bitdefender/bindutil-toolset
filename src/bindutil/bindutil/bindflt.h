#ifndef _BINDFLT_H_INCLUDED_
#define _BINDFLT_H_INCLUDED_
/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <windows.h>

#pragma warning(push)
#pragma warning(disable: 4200)  // C4200:  nonstandard extension used: zero-sized array in struct/union

EXTERN_C_START

//
// References:
//  https://github.com/microsoft/hcsshim/tree/main
//  https://github.com/Nukem9/BindFltAPI
//
typedef enum _BINDFLT_SETUP_FILTER_FLAGS
{
    BINDFLT_FLAG_NONE = 0x00000000,
    BINDFLT_FLAG_READ_ONLY_MAPPING = 0x00000001,
    BINDFLT_FLAG_MERGED_BIND_MAPPING = 0x00000002,
    BINDFLT_FLAG_USE_CURRENT_SILO_MAPPING = 0x00000004,
    BINDFLT_FLAG_REPARSE_ON_FILES = 0x00000008,
    BINDFLT_FLAG_SKIP_SHARING_CHECK = 0x00000010,
    BINDFLT_FLAG_CLOUD_FILES_ECPS = 0x00000020,
    BINDFLT_FLAG_NO_MULTIPLE_TARGETS = 0x00000040,
    BINDFLT_FLAG_IMMUTABLE_BACKING = 0x00000080,
    BINDFLT_FLAG_PREVENT_CASE_SENSITIVE_BINDING = 0x00000100,
    BINDFLT_FLAG_EMPTY_VIRT_ROOT = 0x00000200,
    BINDFLT_FLAG_NO_REPARSE_ON_ROOT = 0x10000000,
    BINDFLT_FLAG_BATCHED_REMOVE_MAPPINGS = 0x20000000,
} BINDFLT_SETUP_FILTER_FLAGS;

typedef enum _BINDFLT_GET_MAPPINGS_FLAGS
{
    BINDFLT_GET_MAPPINGS_FLAG_VOLUME = 0x00000001,
    BINDFLT_GET_MAPPINGS_FLAG_SILO = 0x00000002,
    BINDFLT_GET_MAPPINGS_FLAG_USER = 0x00000004,
} BINDFLT_GET_MAPPINGS_FLAGS;

typedef struct _BINDFLT_GET_MAPPINGS_TARGET_ENTRY
{
    UINT32 TargetRootLength;
    UINT32 TargetRootOffset;
} BINDFLT_GET_MAPPINGS_TARGET_ENTRY, * PBINDFLT_GET_MAPPINGS_TARGET_ENTRY;

typedef struct _BINDFLT_GET_MAPPINGS_ENTRY
{
    UINT32 VirtRootLength;
    UINT32 VirtRootOffset;
    UINT32 Flags;
    UINT32 NumberOfTargets;
    UINT32 TargetEntriesOffset;
} BINDFLT_GET_MAPPINGS_ENTRY, * PBINDFLT_GET_MAPPINGS_ENTRY;

typedef struct _BINDFLT_GET_MAPPINGS_INFO
{
    UINT32 Size;                // Returned size of this output structure
    NTSTATUS Status;            // NTSTATUS result
    UINT32 MappingCount;        // Number of BINDFLT_GET_MAPPINGS_ENTRY elements
    BINDFLT_GET_MAPPINGS_ENTRY Entries[0];
} BINDFLT_GET_MAPPINGS_INFO, * PBINDFLT_GET_MAPPINGS_INFO;

//
// Commands and reply codes extracted from bindflt!BfPortMessage
//
typedef enum _BINDFLT_COMMAND_CODE
{
    BFC_STORE_MAPPING = 0,
    BFC_STORE_MAPPING_REPLY = 1,
    BFC_REMOVE_MAPPING = 2,
    BFC_REMOVE_MAPPING_REPLY = 3,
    BFC_STORE_MAPPING_BATCHED = 4,
    BFC_STORE_MAPPING_BATCHED_REPLY = 5,
    BFC_REMOVE_MAPPING_BATCHED = 6,
    BFC_REMOVE_MAPPING_BATCHED_REPLY = 7,
    BFC_GET_MAPPINGS = 8,
    BFC_GET_MAPPINGS_REPLY = 9,
    BFC_TRACK_SILO_WRITES = 10,
    BFC_TRACK_SILO_WRITES_REPLY = 11,
} BINDFLT_COMMAND_CODE, * PBINDFLT_COMMAND_CODE;

//
// The following structures represent paths normalized by bindflt via FSCTL_SET_LAYER_ROOT (bindflt!BfFsctlSetLayerRoot)
//
typedef struct _BINDFLT_NORMALIZED_PATH
{
    UINT16 CbSize;
    UINT16 VolumeNameSize;
    UINT16 FullNameSize;
    WCHAR  Name[];
} BINDFLT_NORMALIZED_PATH, * PBINDFLT_NORMALIZED_PATH;

//
// Message header common for all commands sent on the filter port
//
typedef struct _BINDFLT_MSG_HEADER
{
    BINDFLT_COMMAND_CODE Command;
    UINT32 CbSize;                       // sizeof(BINDFLT_MSG_HEADER) + sizeof following message
} BINDFLT_MSG_HEADER, * PBINDFLT_MSG_HEADER;

//
// command sent by bindfltapi!bfraw::BfSetupFilterInternal
//
typedef struct _BINDFLT_STORE_MAPPING_MSG
{
    UINT32 CbSize;                      // sizeof(BINDFLT_SETUP_FILTER_MSG) + sizeof data
    UINT32 ExceptionsArrayCount;
    UINT32 Flags;
    UINT32 Unk1_MaybePadding;
    UINT64 JobHandle;                   // Actual type is HANDLE, but it must also work for WoW processes
    UINT64 Sid;                         // Actual type is PSID, but it must also work for WoW processes
    UINT16 DirectoryNameLen;
    UINT16 Unk2_MaybePadding;
    UINT32 ExceptionsOffset;            // VirtualizationTargetOffset + VirtualizationTargetSize
    UINT32 VirtualizationRootOffset;    // 8 * ExceptionsArrayCount + 0x40
    UINT32 VirtualizationRootSize;
    UINT32 VirtualizationTargetOffset;  // VirtualizationRootOffset + VirtualizationRootSize
    UINT32 VirtualizationTargetSize;
    UINT32 Unk3_MaybePadding;
    UINT8  Data[];                      // Exceptions
} BINDFLT_STORE_MAPPING_MSG, *PBINDFLT_STORE_MAPPING_MSG;

//
// command sent by bindfltapi!bfraw::BfRemoveMappingInternal
//
typedef struct _BINDFLT_REMOVE_MAPPING_MSG
{
    UINT32 CbSize;
    UINT32 Unk1_MaybePadding;
    UINT64 JobHandle;                // Actual type is HANDLE, but it must also work for WoW processes
    UINT64 Sid;                      // Actual type is PSID, but it must also work for WoW processes
    UINT16 DirectoryNameLen;
    UINT16 Unk2_MaybePadding;
    UINT32 DirectoryNameOffset;
    UINT16 VirtualizationRootOffset;
    UINT16 Unk3_MaybePadding;
    UINT32 VirtualizationRootSize;
    UINT8  Data[];
}BINDFLT_REMOVE_MAPPING_MSG, *PBINDFLT_REMOVE_MAPPING_MSG;

#pragma pack (push, 1)
typedef struct _BINDFLT_GET_MAPPING
{
    BINDFLT_MSG_HEADER Header;
    UINT32 DataSize;
    UINT32 GetMappingFlags;
    UINT64 FileHandle;              // Actual type is HANDLE, but it must also work for WoW processes
    UINT64 JobHandle;               // Actual type is HANDLE, but it must also work for WoW processes
    UINT64 Sid;                     // Actual type is PSID, but it must also work for WoW processes
    UINT32 Unk1_MaybePadding;
} BINDFLT_GET_MAPPING;
static_assert(sizeof(BINDFLT_GET_MAPPING) == 0x2c);
#pragma pack(pop)

HRESULT
WINAPI
BfAttachFilter(
    _In_      LPCWSTR DosPath,
    _Out_opt_ PBOOL FilterAttached
);

HRESULT
WINAPI
BfSetupFilter(
    _In_opt_ HANDLE JobHandle,
    _In_     ULONG Flags,
    _In_     LPCWSTR VirtualizationRootPath,
    _In_     LPCWSTR VirtualizationTargetPath,
    _In_reads_opt_(VirtualizationExceptionPathCount) LPCWSTR* VirtualizationExceptionPaths,
    _In_opt_ ULONG VirtualizationExceptionPathCount
);

HRESULT
WINAPI
BfSetupFilterEx(
    _In_     ULONG Flags,
    _In_opt_ HANDLE JobHandle,
    _In_opt_ PSID Sid,
    _In_     LPCWSTR VirtualizationRootPath,
    _In_     LPCWSTR VirtualizationTargetPath,
    _In_reads_opt_(VirtualizationExceptionPathCount) LPCWSTR* VirtualizationExceptionPaths,
    _In_opt_ ULONG VirtualizationExceptionPathCount
);

HRESULT
WINAPI
BfSetupFilterBatched(
    _In_opt_ HANDLE JobHandle,
    _In_opt_ PSID Sid,
    _In_     LPVOID BatchedConfigBuffer,
    _In_     ULONG BatchedConfigBufferSize,
    _In_     ULONG Flags,
    _In_reads_opt_(AttachFilterPathCount) LPCWSTR* AttachFilterPaths,
    _In_opt_ ULONG AttachFilterPathCount
);

HRESULT
WINAPI
BfRemoveMapping(
    _In_opt_ HANDLE JobHandle,
    _In_     LPCWSTR VirtualizationRootPath
);

HRESULT
WINAPI
BfRemoveMappingEx(
    _In_opt_ HANDLE JobHandle,
    _In_opt_ PSID Sid,
    _In_     LPCWSTR VirtualizationRootPath
);

HRESULT
WINAPI
BfGetMappings(
    _In_      ULONG Flags,
    _In_opt_  HANDLE JobHandle,
    _In_opt_  LPCWSTR VirtualizationRootPath,
    _In_opt_  PSID Sid,
    _Inout_   PULONG BufferSize,
    _Out_opt_ LPVOID OutBuffer
);

HRESULT
WINAPI
BfGenerateBatchedConfig(
    _In_reads_bytes_(VirtualizationConfigSize) LPCWSTR VirtualizationConfig,
    _In_     ULONG   VirtualizationConfigSize,
    _Out_    LPVOID  BatchedConfigBuffer,
    _Inout_  PULONG  BatchedConfigBufferSize
);

EXTERN_C_END

#pragma warning(pop)

#endif//_BINDFLT_H_INCLUDED_