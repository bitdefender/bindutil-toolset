/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "pch.h"
#include "CommandLineParser.hpp"
#include "WindowsUtils.hpp"

std::vector<CommandLineParser::ParsedCommand> CommandLineParser::Parse()
{
    std::vector<std::pair<std::wstring_view, BoundCommandHandler>> commands;

    size_t cmdIndex = 0;
    size_t idx = 0;
    while (idx < Cmdline.size())
    {
        auto handler = Handlers.find(Cmdline[idx]);
        if (handler == Handlers.end())
        {
            throw std::exception{ std::format("Command \"{}\" not found", wide_string_to_string(Cmdline[idx])).c_str() };
        }
        cmdIndex = idx;
        ++idx;

        while (idx < Cmdline.size() && !Cmdline[idx].starts_with(L"--"))
        {
            ++idx;
        }

        commands.emplace_back(handler->first, std::bind(handler->second.first, Cmdline.subspan(cmdIndex, idx - cmdIndex)));
    }

    return commands;
}

void CommandLineParser::RunAll()
{
    for (auto command : Parse())
    {
        auto result = command.second();
        if (!result)
        {
            std::wcout << std::format(L"[!] command {:s} failed.\n", command.first);
        }
    }
}

void CommandLineParser::PrintHelp()
{
    std::wcout << L"[*] Available commands: \n";
    for (const auto& handler : Handlers)
    {
        std::wcout << std::format(L"\t{:s}\n\t\t{:s}\n", handler.first, handler.second.second);
    }
    std::wcout << L"[*] Tips & Hints:\n";
    std::wcout << L"\t* \"VirtualizationRoot\" is the path to be virtualized\n";
    std::wcout << L"\t* \"VirtualizationTarget\" is the backing path\n";
}