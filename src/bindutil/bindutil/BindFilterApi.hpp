#ifndef _BIND_FILTER_API_HPP_
#define _BIND_FILTER_API_HPP_
/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "bindflt.h"

class IBindFilterApi
{
public:
    IBindFilterApi() = default;
    IBindFilterApi(const IBindFilterApi& Other) = delete;
    IBindFilterApi(IBindFilterApi&& Other) = delete;

    IBindFilterApi& operator=(const IBindFilterApi& Other) = delete;
    IBindFilterApi& operator=(IBindFilterApi&& Other) = delete;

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
    ) = 0;

    virtual
    HRESULT
    WINAPI
    BfRemoveMapping(
        _In_opt_ HANDLE JobHandle,
        _In_     LPCWSTR VirtualizationRootPath
    ) = 0;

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
    ) = 0;
};

enum class BindFilterApiVersion
{
    BindFltApiDll,
    RawFltPort
};

void SetBindFilterApi(BindFilterApiVersion Version);

extern IBindFilterApi* gBindFilterApi;



#endif // !_BIND_FILTER_API_HPP_
