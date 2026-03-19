#ifndef _PCH_H_
#define _PCH_H_
/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#define NOMINMAX
#define WIN32_NO_STATUS
    #include <Ws2tcpip.h>
    #include <fwpmu.h>
    #include <windows.h>
#undef WIN32_NO_STATUS
#include <winternl.h>
#include <ntstatus.h>
#include <fltUser.h>

#include <iostream>
#include <algorithm>
#include <map>
#include <vector>
#include <memory>
#include <string>
#include <stdexcept>
#include <format>
#include <span>
#include <unordered_map>
#include <string_view>
#include <sstream>

#define MBYTE_TO_WCHAR(VAR) ((VAR) >> 0x01)
#define WCHAR_TO_MBYTE(VAR) ((VAR) << 0x01)

#define LOG_MSG(fmt, ...) std::wcout << std::format(L"[*] " fmt L"\n", __VA_ARGS__);
#define LOG_ERR(fmt, ...) std::wcout << std::format(L"[!] " fmt L"\n", __VA_ARGS__);

#ifndef Add2Ptr
#define Add2Ptr(P,I) ((PVOID)((PUCHAR)(P) + (I)))
#endif

#endif // !_PCH_H_
