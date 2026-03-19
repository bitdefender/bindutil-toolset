/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "pch.h"
#include "JobSup.hpp"
#include "WindowsUtils.hpp"

std::unordered_map<std::wstring, unique_handle> gJobObjects;

EXTERN_C_START

NTSYSCALLAPI
NTSTATUS
NTAPI
NtOpenJobObject(
    _Out_ PHANDLE JobHandle,
    _In_ ACCESS_MASK DesiredAccess,
    _In_ POBJECT_ATTRIBUTES ObjectAttributes
);

NTSYSCALLAPI
NTSTATUS
NTAPI
NtCreateJobObject(
    _Out_ PHANDLE JobHandle,
    _In_ ACCESS_MASK DesiredAccess,
    _In_opt_ POBJECT_ATTRIBUTES ObjectAttributes
);

EXTERN_C_END

HANDLE GetJobHandleByName(std::wstring_view JobName)
{
    auto foundJob = gJobObjects.find(std::wstring{ JobName });
    if (foundJob != gJobObjects.end())
    {
        return foundJob->second.get();
    }
    std::wstring key{ JobName };

    OBJECT_ATTRIBUTES attrib = { 0 };
    UNICODE_STRING jobName = { 0 };
    RtlInitUnicodeString(&jobName, key.data());

    HANDLE job = nullptr;
    InitializeObjectAttributes(&attrib, &jobName, 0, nullptr, nullptr);
    auto status = NtOpenJobObject(&job, JOB_OBJECT_ALL_ACCESS, &attrib);
    if (status == STATUS_ACCESS_DENIED)
    {
        // Retry with limited rights
        status = NtOpenJobObject(&job, JOB_OBJECT_QUERY, &attrib);
    }
    if (!NT_SUCCESS(status))
    {
        return nullptr;
    }

    gJobObjects.emplace(std::move(key), make_handle(job));

    return job;
}

HANDLE GetOrCreateJob(std::wstring_view JobName)
{
    auto jobHandle = GetJobHandleByName(JobName);
    if (jobHandle)
    {
        return jobHandle;
    }
    std::wstring key{ JobName };

    OBJECT_ATTRIBUTES attrib = { 0 };
    UNICODE_STRING jobName = { 0 };
    RtlInitUnicodeString(&jobName, key.data());

    jobHandle = nullptr;
    InitializeObjectAttributes(&attrib, &jobName, 0, nullptr, nullptr);
    auto status = NtCreateJobObject(&jobHandle, JOB_OBJECT_ALL_ACCESS, &attrib);
    if (!NT_SUCCESS(status))
    {
        LOG_ERR(L"NtCreateJobObject failed with status {:#010x}", (ULONG)status);
        return nullptr;
    }
    auto job = make_handle(jobHandle);

    JOBOBJECT_EXTENDED_LIMIT_INFORMATION jobInfo = {};
    jobInfo.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;

    //
    // If we create a new job, we promote it to silo
    //
    if (!SetInformationJobObject(jobHandle, JobObjectExtendedLimitInformation, &jobInfo, sizeof(jobInfo)))
    {
        LOG_ERR(L"SetInformationJobObject(JobObjectExtendedLimitInformation) failed with status {:d}", GetLastError());
        return nullptr;
    }
    if (!SetInformationJobObject(jobHandle, JobObjectCreateSilo, nullptr, 0))
    {
        LOG_ERR(L"SetInformationJobObject(JobObjectCreateSilo) failed with status {:d}", GetLastError());
        return nullptr;
    }

    gJobObjects.emplace(std::move(JobName), std::move(job));
    return jobHandle;
}
