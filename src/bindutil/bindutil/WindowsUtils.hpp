#ifndef _WINDOWS_UTILS_HPP_
#define _WINDOWS_UTILS_HPP_
/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <Windows.h>
#include <memory>
#include <format>
#include <string>

//
// RAII wrapper names mimic those from WIL
//
using unique_handle = std::unique_ptr<std::remove_pointer_t<HANDLE>, decltype(&CloseHandle)>;
inline unique_handle make_handle(HANDLE h) { return unique_handle(h, CloseHandle); }

using unique_hlocal_mem = std::unique_ptr<void, decltype(&LocalFree)>;
inline unique_hlocal_mem make_unique_hlocal_mem(PVOID mem) { return unique_hlocal_mem(mem, LocalFree); }

//
// helper exceptions
//
class ntstatus_exception : public std::exception
{
public:
    using _Mybase = exception;
    explicit ntstatus_exception(NTSTATUS status) : _Mybase(), m_ExceptionMsg{ std::format("0x{:08X}", static_cast<unsigned long>(status)) } {}

    char const* what() const override
    {
        return m_ExceptionMsg.c_str();
    }
private:
    std::string m_ExceptionMsg;
};

class win32_exception : public std::exception
{
public:
    using _Mybase = exception;
    win32_exception() : _Mybase(), m_ExceptionMsg{ std::format("0x{:08X}", GetLastError()) } {}
    explicit win32_exception(DWORD error) : _Mybase(), m_ExceptionMsg{ std::format("0x{:08X}", error) } {}

    char const* what() const override
    {
        return m_ExceptionMsg.c_str();
    }
private:
    std::string m_ExceptionMsg;
};

class hresult_exception : public std::exception
{
public:
    using _Mybase = exception;
    explicit hresult_exception(HRESULT status) : _Mybase(), m_ExceptionMsg{ std::format("0x{:08X}", static_cast<unsigned long>(status)) } {}

    char const* what() const override
    {
        return m_ExceptionMsg.c_str();
    }
private:
    std::string m_ExceptionMsg;
};

inline std::string wide_string_to_string(std::wstring_view wide_string)
{
    if (wide_string.empty())
    {
        return "";
    }

    const auto size_needed = WideCharToMultiByte(CP_UTF8, 0, wide_string.data(), (int)wide_string.size(), nullptr, 0, nullptr, nullptr);
    if (size_needed <= 0)
    {
        throw std::runtime_error(std::format("WideCharToMultiByte failed with status {:d}", GetLastError()));
    }

    std::string result(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, wide_string.data(), (int)wide_string.size(), result.data(), size_needed, nullptr, nullptr);
    return result;
}

#endif // !_WINDOWS_UTILS_HPP_
