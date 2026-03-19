/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "pch.h"
#include "BindFilterApi.hpp"
#include "WindowsUtils.hpp"
#include "Dbg.hpp"


#define DECL_IMPORT(ApiName) decltype(&::ApiName) pfn ## ApiName = nullptr
#define RESOLVE_IMPORT(Mod, ApiName) pfn ## ApiName = reinterpret_cast<decltype(&::ApiName)>(GetProcAddress(Mod, #ApiName)); if (!pfn ## ApiName) { throw std::exception{#ApiName "not found" }; }

EXTERN_C_START

NTSYSAPI NTSTATUS NTAPI
RtlGetVersion(
    _Out_ PRTL_OSVERSIONINFOW VersionInformation
);

EXTERN_C_END

class MSBindFilterApi : public IBindFilterApi
{

public:
    MSBindFilterApi()
    {
        const auto bindfltModule = LoadLibraryW(L"bindfltapi.dll");
        if (!bindfltModule)
        {
            // missing on wow64
            return;
        }

        RESOLVE_IMPORT(bindfltModule, BfSetupFilter);
        RESOLVE_IMPORT(bindfltModule, BfRemoveMapping);
        RESOLVE_IMPORT(bindfltModule, BfGetMappings);
    }

    virtual
    HRESULT
    WINAPI
    BfSetupFilter(
        _In_opt_ HANDLE JobHandle,
        _In_     ULONG Flags,
        _In_     LPCWSTR VirtualizationRootPath,
        _In_     LPCWSTR VirtualizationTargetPath,
        _In_reads_opt_(VirtualizationExceptionPathCount) LPCWSTR* VirtualizationExceptionPaths,
        _In_opt_ ULONG VirtualizationExceptionPathCount
    ) override
    {
        if (!pfnBfSetupFilter)
        {
            return E_NOTIMPL;
        }
        return pfnBfSetupFilter(JobHandle, Flags, VirtualizationRootPath, VirtualizationTargetPath, VirtualizationExceptionPaths, VirtualizationExceptionPathCount);
    }

    virtual
    HRESULT
    WINAPI
    BfRemoveMapping(
        _In_opt_ HANDLE JobHandle,
        _In_     LPCWSTR VirtualizationRootPath
    ) override
    {
        if (!pfnBfRemoveMapping)
        {
            return E_NOTIMPL;
        }
        return pfnBfRemoveMapping(JobHandle, VirtualizationRootPath);
    }

    virtual
    HRESULT
    WINAPI
    BfGetMappings(
        _In_      ULONG Flags,
        _In_opt_  HANDLE JobHandle,
        _In_opt_  LPCWSTR VirtualizationRootPath,
        _In_opt_  PSID Sid,
        _Inout_   PULONG BufferSize,
        _Out_opt_ LPVOID OutBuffer
    ) override
    {
        if (!pfnBfGetMappings)
        {
            return E_NOTIMPL;
        }
        return pfnBfGetMappings(Flags, JobHandle, VirtualizationRootPath, Sid, BufferSize, OutBuffer);
    }

    static MSBindFilterApi* GetInstance()
    {
        static MSBindFilterApi gMSBindFilterApi;
        if (!gMSBindFilterApi.pfnBfSetupFilter   ||
            !gMSBindFilterApi.pfnBfRemoveMapping || 
            !gMSBindFilterApi.pfnBfGetMappings)
        {
            return nullptr;
        }
        return &gMSBindFilterApi;
    }

private:
    DECL_IMPORT(BfSetupFilter);
    DECL_IMPORT(BfRemoveMapping);
    DECL_IMPORT(BfGetMappings);
};

class RawBindFilterApi : public IBindFilterApi
{
public:
    RawBindFilterApi()
    {
        m_OsVersion.dwOSVersionInfoSize = sizeof(m_OsVersion);
        const NTSTATUS status = RtlGetVersion(&m_OsVersion);
        if (!NT_SUCCESS(status))
        {
            throw std::runtime_error(std::format("RtlGetVersion failed with status {:d}", status));
        }
    }

    virtual
    HRESULT
    WINAPI
    BfSetupFilter(
        _In_opt_ HANDLE JobHandle,
        _In_     ULONG Flags,
        _In_     LPCWSTR VirtualizationRootPath,
        _In_     LPCWSTR VirtualizationTargetPath,
        _In_reads_opt_(VirtualizationExceptionPathCount) LPCWSTR* VirtualizationExceptionPaths,
        _In_opt_ ULONG VirtualizationExceptionPathCount
    ) override
    {
        UNREFERENCED_PARAMETER(VirtualizationExceptionPaths);
        UNREFERENCED_PARAMETER(VirtualizationExceptionPathCount);

        if (!IsInterfaceSupported())
        {
            return E_NOINTERFACE;
        }

        return BfSetupFilterInternal(VirtualizationRootPath, VirtualizationTargetPath, JobHandle, Flags);
    }

    virtual
    HRESULT
    WINAPI
    BfRemoveMapping(
        _In_opt_ HANDLE JobHandle,
        _In_     LPCWSTR VirtualizationRootPath
    ) override
    {
        if (!IsInterfaceSupported())
        {
            return E_NOINTERFACE;
        }

        return BfRemoveMappingInternal(JobHandle, nullptr, VirtualizationRootPath);
    }

    virtual
    HRESULT
    WINAPI
    BfGetMappings(
        _In_      ULONG Flags,
        _In_opt_  HANDLE JobHandle,
        _In_opt_  LPCWSTR VirtualizationRootPath,
        _In_opt_  PSID Sid,
        _Inout_   PULONG BufferSize,
        _Out_opt_ LPVOID OutBuffer
    ) override
    {
        if (!IsInterfaceSupported())
        {
            return E_NOINTERFACE;
        }

        return BfGetMappingInternal(Flags, JobHandle, VirtualizationRootPath, Sid, BufferSize, OutBuffer);
    }

    const bool IsInterfaceSupported()
    {
        //
        // Sanity check - Support only what was tested:
        //      * Windows 11 21H2 is 10.0.22000
        //      * Windows 11 25H2 is 10.0.26200
        //
        if ((m_OsVersion.dwMajorVersion == 10 && m_OsVersion.dwMinorVersion == 0 && m_OsVersion.dwBuildNumber >= 22000) &&
            (m_OsVersion.dwMajorVersion == 10 && m_OsVersion.dwMinorVersion == 0 && m_OsVersion.dwBuildNumber <= 26200))
        {
            return true;
        }
        return false;
    }

    static RawBindFilterApi* GetInstance()
    {
        static RawBindFilterApi gRawBindFilterApi;
        return &gRawBindFilterApi;
    }

private:
    unique_handle ConnectPort()
    {
        HANDLE port = nullptr;
        auto hres = FilterConnectCommunicationPort(L"\\BindFltPort", 0, 0, 0, 0, &port);
        if (S_OK != hres)
        {
            return make_handle(nullptr);
        }
        return make_handle(port);
    }

    //
    // This API avoids opening the file and sending FSCTL_SET_LAYER_ROOT.
    // Will *NOT* work if Path is already virtualized.
    // The path MUST be a valid absolute DOS path
    //
    HRESULT
    WcpGetRootToken(
        _In_ LPCWSTR Path,
        _Out_ PBINDFLT_NORMALIZED_PATH* NormalizedPath
    )
    {
        wchar_t driveLetter[3] = { 0 };
        wchar_t volumeDeviceName[MAX_PATH] = { 0 };
        auto pathLen = (USHORT)wcslen(Path);

        *(UINT32*)driveLetter = *(UINT32*)Path;
        USHORT volumeDeviceNameLength = (USHORT)QueryDosDeviceW(driveLetter, volumeDeviceName, MAX_PATH);
        volumeDeviceNameLength -= 2;

        USHORT fullPathLength = pathLen - 2 + volumeDeviceNameLength; // -2 to remove drive letter
        USHORT normalizedPathSize = WCHAR_TO_MBYTE(fullPathLength) + (USHORT)sizeof(BINDFLT_NORMALIZED_PATH);
        auto normalizedPath = (PBINDFLT_NORMALIZED_PATH)malloc(normalizedPathSize);
        if (!normalizedPath)
        {
            return E_OUTOFMEMORY;
        }
        RtlZeroMemory(normalizedPath, normalizedPathSize);

        // Serialize the structure, similar to bindflt.sys!BfFsctlSetLayerRoot
        normalizedPath->CbSize = normalizedPathSize;
        normalizedPath->VolumeNameSize = WCHAR_TO_MBYTE(volumeDeviceNameLength);
        normalizedPath->FullNameSize = WCHAR_TO_MBYTE(fullPathLength);
#pragma warning (suppress: 26451 6297)
        RtlCopyMemory(&normalizedPath->Name[0], volumeDeviceName, WCHAR_TO_MBYTE(volumeDeviceNameLength));
#pragma warning (suppress: 26451 6297)
        RtlCopyMemory(&normalizedPath->Name[0] + volumeDeviceNameLength, Path + 2, WCHAR_TO_MBYTE(fullPathLength - volumeDeviceNameLength));

        *NormalizedPath = normalizedPath;

        return S_OK;
    }

    HRESULT
    BfRemoveMappingInternal(
        _In_opt_ HANDLE JobHandle,
        _In_opt_ PSID Sid,
        _In_     LPCWSTR VirtualizationRootPath
    )
    {
        auto port = ConnectPort();
        if (!port)
        {
            return E_OUTOFMEMORY;
        }

        PBINDFLT_NORMALIZED_PATH normalizedPath = nullptr;
        HRESULT hres = WcpGetRootToken(VirtualizationRootPath, &normalizedPath);
        if (S_OK != hres)
        {
            return hres;
        }

        // Allocate the full message + normalized path size
        ULONG msgSize = sizeof(BINDFLT_MSG_HEADER) + sizeof(BINDFLT_REMOVE_MAPPING_MSG) + normalizedPath->CbSize;
        auto header = (PBINDFLT_MSG_HEADER)malloc(msgSize);
        if (!header)
        {
            free(normalizedPath);
            return E_OUTOFMEMORY;
        }
        RtlZeroMemory(header, msgSize);

        header->Command = BFC_REMOVE_MAPPING;
        header->CbSize = msgSize;


        auto reqBody = (BINDFLT_REMOVE_MAPPING_MSG*)Add2Ptr(header, sizeof(BINDFLT_MSG_HEADER));
        reqBody->JobHandle = HandleToULong(JobHandle);
        reqBody->Sid = HandleToULong(Sid);
        reqBody->DirectoryNameLen = 0;
        reqBody->DirectoryNameOffset = 0;

        // All offsets are relative to the message body
        PBYTE serializedBuffer = (PBYTE)reqBody;

        reqBody->VirtualizationRootOffset = FIELD_OFFSET(BINDFLT_REMOVE_MAPPING_MSG, Data);
        reqBody->VirtualizationRootSize = normalizedPath->CbSize;
        RtlCopyMemory(serializedBuffer + reqBody->VirtualizationRootOffset, normalizedPath, normalizedPath->CbSize);

        DWORD ret = 0;
        hres = FilterSendMessage(port.get(), header, msgSize, header, msgSize, &ret);
        if (S_OK != hres)
        {
            free(normalizedPath);
            free(header);
            return hres;
        }

        DBG_ASSERT(header->Command == BFC_REMOVE_MAPPING_REPLY);
        DBG_ASSERT(header->CbSize == sizeof(BINDFLT_MSG_HEADER) + sizeof(NTSTATUS));

        const NTSTATUS retStatus = *(NTSTATUS*)Add2Ptr(header, sizeof(BINDFLT_MSG_HEADER));
        hres = (NT_SUCCESS(retStatus)) ? S_OK
                                       : HRESULT_FROM_NT(retStatus);

        free(normalizedPath);
        free(header);

        return hres;
    }

    HRESULT
    BfSetupFilterInternal(
        _In_ LPCWSTR VirtualizationRootPath,
        _In_ LPCWSTR VirtualizationTargetPath,
        _In_opt_ HANDLE JobHandle,
        _In_ ULONG Flags
    )
    {
        auto port = ConnectPort();
        if (!port)
        {
            return E_OUTOFMEMORY;
        }

        PBINDFLT_NORMALIZED_PATH virtualizationTargetPath = nullptr;
        HRESULT hres = WcpGetRootToken(VirtualizationTargetPath, &virtualizationTargetPath);
        if (S_OK != hres)
        {
            return hres;
        }

        PBINDFLT_NORMALIZED_PATH virtualizationRootPath = nullptr;
        hres = WcpGetRootToken(VirtualizationRootPath, &virtualizationRootPath);
        if (S_OK != hres)
        {
            free(virtualizationTargetPath);
            return hres;
        }

        ULONG msgSize = (ULONG)(sizeof(BINDFLT_MSG_HEADER) + sizeof(BINDFLT_STORE_MAPPING_MSG) + virtualizationRootPath->CbSize + virtualizationTargetPath->CbSize);
        auto header = (PBINDFLT_MSG_HEADER)malloc(msgSize);
        if (!header)
        {
            free(virtualizationTargetPath);
            free(virtualizationRootPath);
            return E_OUTOFMEMORY;
        }
        RtlZeroMemory(header, msgSize);

        header->Command = BFC_STORE_MAPPING;
        header->CbSize = msgSize;

        auto reqBody = (BINDFLT_STORE_MAPPING_MSG*)Add2Ptr(header, sizeof(BINDFLT_MSG_HEADER));
        reqBody->CbSize = msgSize - sizeof(BINDFLT_MSG_HEADER);
        reqBody->ExceptionsArrayCount = 0;
        reqBody->ExceptionsOffset = 0;
        reqBody->Flags = Flags;
        reqBody->JobHandle = HandleToULong(JobHandle);
        reqBody->Sid = NULL;

        PBYTE serializedBuffer = (PBYTE)reqBody;
        reqBody->VirtualizationRootOffset = 8 * reqBody->ExceptionsArrayCount + sizeof(BINDFLT_STORE_MAPPING_MSG);
        reqBody->VirtualizationRootSize = virtualizationRootPath->CbSize;
        RtlCopyMemory(serializedBuffer + reqBody->VirtualizationRootOffset, virtualizationRootPath, virtualizationRootPath->CbSize);

        reqBody->VirtualizationTargetOffset = reqBody->VirtualizationRootOffset + reqBody->VirtualizationRootSize;
        reqBody->VirtualizationTargetSize = virtualizationTargetPath->CbSize;
        RtlCopyMemory(serializedBuffer + reqBody->VirtualizationTargetOffset, virtualizationTargetPath, virtualizationTargetPath->CbSize);

        DWORD ret = 0;
        hres = FilterSendMessage(port.get(), header, msgSize, header, msgSize, &ret);
        if (S_OK != hres)
        {
            free(virtualizationTargetPath);
            free(virtualizationRootPath);
            free(header);
            return hres;
        }

        DBG_ASSERT(header->Command == BFC_STORE_MAPPING_REPLY);
        DBG_ASSERT(header->CbSize == sizeof(BINDFLT_MSG_HEADER) + sizeof(NTSTATUS));

        const NTSTATUS retStatus = *(NTSTATUS*)Add2Ptr(header, sizeof(BINDFLT_MSG_HEADER));
        hres = (NT_SUCCESS(retStatus)) ? S_OK
                                       : HRESULT_FROM_NT(retStatus);

        free(virtualizationTargetPath);
        free(virtualizationRootPath);
        free(header);

        return hres;
    }

    HRESULT
    BfGetMappingInternal(
        _In_ ULONG Flags,
        _In_opt_ HANDLE JobHandle,
        _In_opt_ LPCWSTR VirtualizationRootPath,
        _In_opt_ PSID Sid,
        _Inout_ PULONG BufferSize,
        _Out_opt_ LPVOID OutBuffer
    )
    {
        auto port = ConnectPort();
        if (!port)
        {
            return E_OUTOFMEMORY;
        }

        unique_handle fileHandle = make_handle(nullptr);
        if (VirtualizationRootPath)
        {
            fileHandle = make_handle(CreateFileW(VirtualizationRootPath,
                GENERIC_READ,
                FILE_SHARE_READ,
                nullptr,
                OPEN_EXISTING,
                FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                nullptr));
            if (nullptr == fileHandle.get() || INVALID_HANDLE_VALUE == fileHandle.get())
            {
                return HRESULT_FROM_WIN32(GetLastError());
            }
        }

        BINDFLT_GET_MAPPING message;
        RtlZeroMemory(&message, sizeof(message));

        message.Header.Command = BFC_GET_MAPPINGS;
        message.Header.CbSize = sizeof(message);
        message.DataSize = 32;
        message.GetMappingFlags = Flags;
        message.FileHandle = HandleToULong(fileHandle.get());
        message.JobHandle = HandleToULong(JobHandle);
        message.Sid = HandleToULong(Sid);

        return FilterSendMessage(port.get(), &message, sizeof(message), OutBuffer, *BufferSize, BufferSize);

    }

private:
    OSVERSIONINFOW m_OsVersion = { 0 };
};


IBindFilterApi* gBindFilterApi;
void SetBindFilterApi(BindFilterApiVersion Version)
{
    switch (Version)
    {
    case BindFilterApiVersion::BindFltApiDll:
        gBindFilterApi = MSBindFilterApi::GetInstance();
        if (!gBindFilterApi)
        {
            /// On WoW we do not have the dll - so fallback to raw interface.
            gBindFilterApi = RawBindFilterApi::GetInstance();
        }
        break;
    case BindFilterApiVersion::RawFltPort:
        gBindFilterApi = RawBindFilterApi::GetInstance();
        break;
    default:
        gBindFilterApi = RawBindFilterApi::GetInstance();
        break;
    }
}