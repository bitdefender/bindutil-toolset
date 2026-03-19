/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#define WIN32_NO_STATUS
#include <windows.h>
#include <winnt.h>
#include <winternl.h>
#include <strsafe.h>
#include <intsafe.h>

EXTERN_C_START

DECLARE_HANDLE(HAMSICONTEXT);
DECLARE_HANDLE(HAMSISESSION);

typedef /* [v1_enum] */
enum AMSI_RESULT
{
    AMSI_RESULT_CLEAN = 0,
    AMSI_RESULT_NOT_DETECTED = 1,
    AMSI_RESULT_BLOCKED_BY_ADMIN_START = 0x4000,
    AMSI_RESULT_BLOCKED_BY_ADMIN_END = 0x4fff,
    AMSI_RESULT_DETECTED = 32768
} 	AMSI_RESULT;

STDAPI AmsiInitialize(
    _In_  LPCWSTR appName,
    _Outptr_ HAMSICONTEXT* amsiContext)
{
    UNREFERENCED_PARAMETER(appName);
    UNREFERENCED_PARAMETER(amsiContext);
    *amsiContext = (HAMSICONTEXT)0xc0dec0dec0dec0de;
    return S_OK;
}

STDAPI_(VOID) AmsiUninitialize(
    _In_  HAMSICONTEXT amsiContext)
{
    UNREFERENCED_PARAMETER(amsiContext);
}

STDAPI AmsiOpenSession(
    _In_ HAMSICONTEXT amsiContext,
    _Out_ HAMSISESSION* amsiSession)
{
    UNREFERENCED_PARAMETER(amsiContext);
    UNREFERENCED_PARAMETER(amsiSession);
    *amsiSession = (HAMSISESSION)0xbadc0ffebadc0ffe;
    return S_OK;
}

STDAPI_(VOID) AmsiCloseSession(
    _In_ HAMSICONTEXT amsiContext,
    _In_ HAMSISESSION amsiSession)
{
    UNREFERENCED_PARAMETER(amsiContext);
    UNREFERENCED_PARAMETER(amsiSession);
}

STDAPI AmsiScanBuffer(
    _In_ HAMSICONTEXT amsiContext,
    _In_reads_bytes_(length) PVOID buffer,
    _In_ ULONG length,
    _In_opt_  LPCWSTR contentName,
    _In_opt_  HAMSISESSION amsiSession,
    _Out_ AMSI_RESULT* result)
{
    UNREFERENCED_PARAMETER(amsiContext);
    UNREFERENCED_PARAMETER(buffer);
    UNREFERENCED_PARAMETER(length);
    UNREFERENCED_PARAMETER(contentName);
    UNREFERENCED_PARAMETER(amsiSession);
    *result = AMSI_RESULT_NOT_DETECTED;
    return S_OK;
}

STDAPI AmsiScanString(
    _In_ HAMSICONTEXT amsiContext,
    _In_ LPCWSTR string,
    _In_opt_ LPCWSTR contentName,
    _In_opt_ HAMSISESSION amsiSession,
    _Out_ AMSI_RESULT* result)
{
    UNREFERENCED_PARAMETER(amsiContext);
    UNREFERENCED_PARAMETER(string);
    UNREFERENCED_PARAMETER(contentName);
    UNREFERENCED_PARAMETER(amsiSession);
    *result = AMSI_RESULT_NOT_DETECTED;
    return S_OK;
}

STDAPI AmsiNotifyOperation(
    _In_ HAMSICONTEXT amsiContext,
    _In_reads_bytes_(length) PVOID buffer,
    _In_ ULONG length,
    _In_opt_ LPCWSTR contentName,
    _Out_ AMSI_RESULT* result
)
{
    UNREFERENCED_PARAMETER(amsiContext);
    UNREFERENCED_PARAMETER(buffer);
    UNREFERENCED_PARAMETER(length);
    UNREFERENCED_PARAMETER(contentName);
    *result = AMSI_RESULT_NOT_DETECTED;
    return S_OK;
}

STDAPI AmsiUacInitialize(
    _Outptr_ HAMSISESSION* uacSession)
{
    *uacSession = (HAMSISESSION)0xc0dec0dec0dec0de;
    return S_OK;
}

STDAPI AmsiUacScan(
    _In_ HAMSISESSION uacSession,
    _In_ PVOID request,
    _Out_ AMSI_RESULT* result,
    _Outptr_result_maybenull_ PVOID* uacProvider)
{
    UNREFERENCED_PARAMETER(uacSession);
    UNREFERENCED_PARAMETER(request);
    *result = AMSI_RESULT_NOT_DETECTED;
    *uacProvider = nullptr;
    return S_OK;
}

STDAPI AmsiUacUninitialize(_In_ HAMSISESSION uacSession)
{
    UNREFERENCED_PARAMETER(uacSession);
    return S_OK;
}

_Check_return_
STDAPI DllGetClassObject(
    _In_ REFCLSID rclsid,
    _In_ REFIID riid,
    _Outptr_ LPVOID FAR* ppv)
{
    UNREFERENCED_PARAMETER(rclsid);
    UNREFERENCED_PARAMETER(riid);
    UNREFERENCED_PARAMETER(ppv);
    return E_NOTIMPL;
}

__control_entrypoint(DllExport)
STDAPI DllCanUnloadNow()
{
    return S_FALSE;
}

STDAPI DllRegisterServer(void)
{
    return S_OK;
}

STDAPI DllUnregisterServer(void)
{
    return S_OK;
}

EXTERN_C_END

_Must_inspect_result_
HRESULT
Encode(
    _In_ UNICODE_STRING& Input,
    _Out_ STRING& Output
)
{
    auto size = WideCharToMultiByte(CP_UTF8, 0, Input.Buffer, Input.Length >> 1, nullptr, 0, nullptr, nullptr);
    size += sizeof(L'\0');
    auto hres = IntToUShort(size, &Output.MaximumLength);
    if (S_OK != hres)
    {
        return hres;
    }
    Output.Buffer = (PCHAR)malloc(Output.MaximumLength);
    if (!Output.Buffer)
    {
        return E_OUTOFMEMORY;
    }
    ZeroMemory(Output.Buffer, Output.MaximumLength);

    size = WideCharToMultiByte(CP_UTF8, 0, Input.Buffer, Input.Length >> 1, Output.Buffer, Output.MaximumLength, nullptr, nullptr);
    if (0 == size)
    {
        free(Output.Buffer);
        Output = { 0, 0, nullptr };
        return HRESULT_FROM_WIN32(GetLastError());
    }

    hres = IntToUShort(size, &Output.Length);
    if (S_OK != hres)
    {
        free(Output.Buffer);
        Output = { 0, 0, nullptr };
        return hres;
    }

    return S_OK;
}

void LogLoad()
{
    auto& img = NtCurrentTeb()->ProcessEnvironmentBlock->ProcessParameters->ImagePathName;
    auto& cmd = NtCurrentTeb()->ProcessEnvironmentBlock->ProcessParameters->CommandLine;
    if (!img.Buffer || !cmd.Buffer)
    {
        return;
    }

    auto hLog = CreateFileW(
        L"C:\\temp\\fake_amsi.log",
        FILE_APPEND_DATA,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr,
        OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    if (INVALID_HANDLE_VALUE == hLog)
    {
        return;
    }

    UNICODE_STRING logWstr = { 0, 0, nullptr };
    logWstr.MaximumLength = 20 + 2 + img.Length + 2 + cmd.Length + 2 + 2;
    logWstr.Buffer = (PWCH)malloc(logWstr.MaximumLength);
    if (!logWstr.Buffer)
    {
        CloseHandle(hLog);
        return;
    }

    STRSAFE_LPWSTR end = nullptr;
    size_t remaining = 0;
    if (S_OK != StringCbPrintfExW(logWstr.Buffer, logWstr.MaximumLength, &end, &remaining, 0, L"0x%08x,%wZ,%wZ\n", GetCurrentProcessId(), &img, &cmd))
    {
        CloseHandle(hLog);
        free(logWstr.Buffer);
        return;
    }
    logWstr.Length = logWstr.MaximumLength - (USHORT)remaining;

    STRING log = { 0 };
    auto hres = Encode(logWstr, log);

    free(logWstr.Buffer);
    logWstr = { 0, 0, nullptr };

    if (S_OK != hres)
    {
        CloseHandle(hLog);
        return;
    }

    DWORD written = 0;
    (void)WriteFile(hLog, log.Buffer, log.Length, &written, nullptr);

    free(log.Buffer);
    log = { 0, 0, nullptr };

    CloseHandle(hLog);
    hLog = INVALID_HANDLE_VALUE;
}

BOOL APIENTRY DllMain(
    HMODULE Module,
    DWORD Reason,
    LPVOID Reserved
)
{
    UNREFERENCED_PARAMETER(Reserved);

    switch (Reason)
    {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(Module);
        LogLoad();
        break;
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}
