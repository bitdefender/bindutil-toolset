/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "pch.h"
#include "CommandLineParser.hpp"
#include "Commands.hpp"
#include "BindFilterApi.hpp"

int run(int argc, wchar_t* argv[])
{
    SetBindFilterApi(BindFilterApiVersion::BindFltApiDll);
    std::vector<std::wstring_view> args(argv + 1, argv + argc);

    CommandLineParser parser(args, BuildCommands());
    if (args.size() == 0)
    {
        parser.PrintHelp();
    }
    parser.RunAll();

    return 0;
}

int wmain(int argc, wchar_t* argv[])
{
    int ret = 1;
    try
    {
        ret = run(argc, argv);
    }
    catch (const std::exception& e)
    {
        std::cout << e.what() << std::endl;
        ret = 2;
    }
    catch (...)
    {
        std::cout << "An unknown exception has occured!" << std::endl;
        ret = 3;
    }

    return ret;
}
