/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "pch.h"
#include "Commands.hpp"
#include "JobSup.hpp"
#include "BindFilterApi.hpp"

bool CreateLink(CommandArguments Args)
{
    if (Args.size() < 3 || Args.size() > 4)
    {
        return false;
    }

    HANDLE job = nullptr;
    if (Args.size() == 4)
    {
        job = GetOrCreateJob(Args[3]);
    }

    auto hres = gBindFilterApi->BfSetupFilter(job,
        job ? BINDFLT_FLAG_USE_CURRENT_SILO_MAPPING : BINDFLT_FLAG_NONE,
        Args[1].data(),
        Args[2].data(),
        nullptr,
        0);
    if (S_OK != hres)
    {
        LOG_ERR(L"BfSetupFilter failed with status {:#010x}", (ULONG)hres);
        return false;
    }

    return true;
}

bool CreateMergeLink(CommandArguments Args)
{
    if (Args.size() < 3 || Args.size() > 4)
    {
        return false;
    }

    HANDLE job = nullptr;
    if (Args.size() == 4)
    {
        job = GetOrCreateJob(Args[3]);
    }

    auto hres = gBindFilterApi->BfSetupFilter(job,
        BINDFLT_FLAG_MERGED_BIND_MAPPING | (job ? BINDFLT_FLAG_USE_CURRENT_SILO_MAPPING : BINDFLT_FLAG_NONE),
        Args[1].data(),
        Args[2].data(),
        nullptr,
        0);
    if (S_OK != hres)
    {
        LOG_ERR(L"BfSetupFilter failed with status {:#010x}", (ULONG)hres);
        return false;
    }

    return true;
}

bool RemoveLink(CommandArguments Args)
{
    if (Args.size() < 2 || Args.size() > 3)
    {
        return false;
    }

    HANDLE job = nullptr;
    if (Args.size() == 3)
    {
        job = GetOrCreateJob(Args[2]);
    }

    auto hres = gBindFilterApi->BfRemoveMapping(job, Args[1].data());
    if (S_OK != hres)
    {
        LOG_ERR(L"BfRemoveMapping failed with status {:#010x}\n", (ULONG)hres);
        return false;
    }

    return true;
}

bool DumpMappings(CommandArguments Args)
{
    if (Args.size() < 1 || Args.size() > 2)
    {
        return false;
    }

    HANDLE job = nullptr;
    if (Args.size() == 2)
    {
        job = GetOrCreateJob(Args[1]);
    }

    ULONG bufferSize = 5 * 4096;
    std::unique_ptr<BYTE[]> buff{ new BYTE[bufferSize] };


    std::wstringstream output;

    auto flags = job ? BINDFLT_GET_MAPPINGS_FLAG_SILO : BINDFLT_GET_MAPPINGS_FLAG_VOLUME;
    auto hres = gBindFilterApi->BfGetMappings(flags,
        job,
        job ? nullptr : L"C:\\",
        nullptr,
        &bufferSize,
        buff.get());
    auto info = reinterpret_cast<const BINDFLT_GET_MAPPINGS_INFO*>(buff.get());
    if (hres != S_OK || info->Status != STATUS_SUCCESS)
    {
        LOG_ERR(L"BfGetMappings failed: {:#10x} {:#10x}", hres, info->Status);
        return false;
    }

    for (ULONG idxMap = 0; idxMap < info->MappingCount; ++idxMap)
    {
        auto& mapping = info->Entries[idxMap];

        std::wstring_view virtRoot(
            reinterpret_cast<const wchar_t*>(buff.get() + mapping.VirtRootOffset),
            MBYTE_TO_WCHAR(mapping.VirtRootLength));

        output << std::format(L"Mapping {}\n", idxMap);
        output << std::format(L"\tVirtRoot: {}\n", virtRoot);
        output << std::format(L"\tFlags: {:#10x}\n", mapping.Flags);

        auto targets = reinterpret_cast<const BINDFLT_GET_MAPPINGS_TARGET_ENTRY*>(
            Add2Ptr(buff.get(), mapping.TargetEntriesOffset));
        for (ULONG idxTarget = 0; idxTarget < mapping.NumberOfTargets; ++idxTarget)
        {
            const auto& target = targets[idxTarget];
            std::wstring_view targetRoot(
                reinterpret_cast<const wchar_t*>(Add2Ptr(buff.get(), target.TargetRootOffset)),
                MBYTE_TO_WCHAR(target.TargetRootLength));

            output << std::format(L"\tTarget {}\n", idxTarget);
            output << std::format(L"\t\tTargetRoot: {}\n", targetRoot);
        }
    }

    LOG_MSG(L"Dummping mappings:\n{}", output.str());

    return true;
}
