/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "pch.h"
#include "Commands.hpp"
#include "JobSup.hpp"

bool RunProcess(CommandArguments Args)
{
    if (Args.size() < 2)
    {
        return false;
    }

    std::wstring cmdline;
    for (const auto& arg : Args.subspan(1))
    {
        cmdline.append(arg);
        cmdline.append(L" ");
    }
    cmdline.pop_back();

    PROCESS_INFORMATION pi = {};
    STARTUPINFOEXW si = {};
    si.StartupInfo.cb = sizeof(si);
    auto succeeded = CreateProcessW(nullptr,
        cmdline.data(),
        nullptr,
        nullptr,
        false,
        0,
        nullptr,
        nullptr,
        &si.StartupInfo,
        &pi);
    if (!succeeded)
    {
        LOG_ERR(L"CreateProcessW failed with status {:d}", GetLastError());
        return false;
    }

    LOG_MSG(L"Created process {:s} with pid {:d}({:#08x})", cmdline, pi.dwProcessId, pi.dwProcessId);
    LOG_MSG(L"Waiting for process ...");
    auto waitResult = WaitForSingleObjectEx(pi.hProcess, INFINITE, false);

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    if (waitResult != WAIT_OBJECT_0)
    {
        return false;
    }

    return true;
}

bool RunProcessInSilo(CommandArguments Args)
{
    if (Args.size() < 3)
    {
        return false;
    }

    std::wstring cmdline;
    for (const auto& arg : Args.subspan(2))
    {
        cmdline.append(arg);
        cmdline.append(L" ");
    }
    cmdline.pop_back();

    HANDLE job = GetOrCreateJob(Args[1]);

    SIZE_T listSize = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &listSize);

    std::unique_ptr<BYTE> attributeListPtr{ new BYTE[listSize] };
    if (!attributeListPtr)
    {
        return false;
    }

    const auto attributeList = reinterpret_cast<PPROC_THREAD_ATTRIBUTE_LIST>(attributeListPtr.get());
    if (!attributeList)
    {
        return false;
    }

    auto succeeded = InitializeProcThreadAttributeList(attributeList, 1, 0, &listSize);
    if (!succeeded)
    {
        LOG_ERR(L"InitializeProcThreadAttributeList failed with status{:d}", GetLastError());
        return false;
    }
    succeeded = UpdateProcThreadAttribute(attributeList,
        0,
        PROC_THREAD_ATTRIBUTE_JOB_LIST,
        &job,
        sizeof(job),
        nullptr,
        nullptr);
    if (!succeeded)
    {
        LOG_ERR(L"UpdateProcThreadAttribute failed with status {:d}", GetLastError());
        return false;
    }

    PROCESS_INFORMATION pi = {};
    STARTUPINFOEXW si = {};
    si.lpAttributeList = attributeList;
    si.StartupInfo.cb = sizeof(si);
    succeeded = CreateProcessW(nullptr,
        cmdline.data(),
        nullptr,
        nullptr,
        false,
        EXTENDED_STARTUPINFO_PRESENT,
        nullptr,
        nullptr,
        &si.StartupInfo,
        &pi);
    if (!succeeded)
    {
        LOG_ERR(L"CreateProcessW failed with status {:d}", GetLastError());
        return false;
    }

    LOG_MSG(L"Created process {:s} with pid {:d}({:#08x})", cmdline, pi.dwProcessId, pi.dwProcessId);
    LOG_MSG(L"Waiting for process ...");
    auto waitResult = WaitForSingleObjectEx(pi.hProcess, INFINITE, false);

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    if (waitResult != WAIT_OBJECT_0)
    {
        return false;
    }

    return true;
}