#ifndef _COMMAND_LINE_HPP_
#define _COMMAND_LINE_HPP_
/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <vector>
#include <map>
#include <functional>
#include <span>

using CommandArguments = std::span<const std::wstring_view>;
using CommandHandler = std::pair<std::function<bool(CommandArguments)>, std::wstring_view>;
using CommandHandlers = std::map<std::wstring_view, CommandHandler>;

class CommandLineParser
{
    using BoundCommandHandler = std::function<bool()>;
    using ParsedCommand = std::pair<std::wstring_view, BoundCommandHandler>;
public:
    CommandLineParser(
        CommandArguments Cmdline,
        CommandHandlers Handlers
    ) : Cmdline(Cmdline),
        Handlers(std::move(Handlers))
    {}

    std::vector<ParsedCommand> Parse();
    void RunAll();
    void PrintHelp();
private:
    CommandArguments Cmdline;
    const CommandHandlers Handlers;
};

#endif // !_COMMAND_LINE_HPP_
