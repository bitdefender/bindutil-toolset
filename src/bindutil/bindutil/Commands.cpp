/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "pch.h"
#include "Commands.hpp"
#include "BindFilterApi.hpp"

#define DECL_COMMAND(Name) bool Name(CommandArguments Args);

DECL_COMMAND(SetInterface);
DECL_COMMAND(DumpMappings);
DECL_COMMAND(CreateLink);
DECL_COMMAND(CreateMergeLink);
DECL_COMMAND(RemoveLink)
DECL_COMMAND(RunProcess);
DECL_COMMAND(RunProcessInSilo);
DECL_COMMAND(CheckLinkUsingSection);
DECL_COMMAND(AddFirewallRule);
DECL_COMMAND(RemoveFirewallrule);

bool SetInterface(CommandArguments Args)
{
    if (Args.size() != 2)
    {
        return false;
    }

    if (Args[1] == L"bindfltapi")
    {
        SetBindFilterApi(BindFilterApiVersion::BindFltApiDll);
    }
    else if (Args[1] == L"raw")
    {
        SetBindFilterApi(BindFilterApiVersion::RawFltPort);
    }
    else
    {
        LOG_ERR(L"unknown API version {:s}", Args[1]);
        return false;
    }

    return true;
}

std::map<std::wstring_view, CommandHandler> BuildCommands()
{
    return
    {
        // command,                 handler                         usage & description
        { L"--dump",            { DumpMappings,             L"Usage: --dump [silo name]\n\t\tdump existing maping, globally or for a silo" }                                                                                },
        { L"--interface",       { SetInterface,             L"Usage: --interface <bindfltapi|raw>\n\t\tchoose between the interface offered by bindfltapi or the raw fltport one" }                                         },
        { L"--link",            { CreateLink,               L"Usage: --link <VirtualizationRootPath> <VirtualizationTargetPath> [silo name]\n\t\tcreate a bind link, globally or for a silo." }                             },
        { L"--mlink",           { CreateMergeLink,          L"Usage: --mlink <VirtualizationRootPath> <VirtualizationTargetPath> [silo name]\n\t\tcreate a bind link, globally or for a silo." }                            },
        { L"--unlink",          { RemoveLink,               L"Usage: --unlink <VirtualizationRootPath> [silo name]\n\t\tremove a bind link, globally or for a silo" }                                                       },
        { L"--run",             { RunProcess,               L"Usage: --run <arg1> [arg2] [arg3] ....\n\t\trun a command" }                                                                                                  },
        { L"--runj",            { RunProcessInSilo,         L"Usage: --runj <silo name> <arg1> [arg2] [arg3] ....\n\t\trun a command inside a windows silo. Automatically creates job and promotes to silo if needed" }     },
        { L"--checklinks",      { CheckLinkUsingSection,    L"Usage: --checklinks <VirtualizationRootPath>\n\t\tOpens file and checks if it is a bindlink" }                                                                },
        { L"--fwallow",         { AddFirewallRule,          L"Usage: --fwallow <ProcessPath> <URL>\n\t\tCreates an allow firewall rule allowing only the given process to access a site" }                                  },
        { L"--fwclean",         { RemoveFirewallrule,       L"Usage: --fwclean\n\t\tCleans up all rules for key {491A84E7-0E26-4F65-8644-D315B05068AB}" }                                                                   },
    };
}
