#ifndef _COMMANDS_HPP_
#define _COMMANDS_HPP_
/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "CommandLineParser.hpp"

std::map<std::wstring_view, CommandHandler> BuildCommands();

#endif // !_COMMANDS_HPP_
