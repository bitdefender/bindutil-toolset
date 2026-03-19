/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "pch.h"
#include "Commands.hpp"


// {491A84E7-0E26-4F65-8644-D315B05068AB}
static const GUID FW_RULE_KEY = { 0x491a84e7, 0xe26, 0x4f65, { 0x86, 0x44, 0xd3, 0x15, 0xb0, 0x50, 0x68, 0xab } };


bool AddFirewallRule(CommandArguments Args)
{
    if (Args.size() != 3)
    {
        return false;
    }

    WORD wWsaVersion = MAKEWORD(2, 2);
    WSADATA wsaData = { 0 };
    auto error = WSAStartup(wWsaVersion, &wsaData);
    if (0 != error)
    {
        LOG_ERR(L"WSAStartup failed with status {:d}", error);
        return false;
    }

    HANDLE hEngine = nullptr;
    error = FwpmEngineOpen(nullptr,
        RPC_C_AUTHN_DEFAULT,
        nullptr,
        nullptr,
        &hEngine);
    if (ERROR_SUCCESS != error)
    {
        LOG_ERR(L"FwpmEngineOpen failed with status {:d}", error);
        WSACleanup();
        return false;
    }

    FWP_BYTE_BLOB* pAppId = nullptr;
    error = FwpmGetAppIdFromFileName(Args[1].data(), &pAppId);
    if (ERROR_SUCCESS != error)
    {
        LOG_ERR(L"FwpmGetAppIdFromFileName failed with status {:d}", error);
        FwpmEngineClose(hEngine);
        WSACleanup();
        return false;
    }

    ADDRINFOW getAddrHints = { 0 };
    ADDRINFOW* plIpAddrInfo = nullptr;
    getAddrHints.ai_family = AF_INET;
    error = GetAddrInfoW(Args[2].data(),
        nullptr,
        &getAddrHints,
        &plIpAddrInfo);
    if (0 != error)
    {
        LOG_ERR(L"GetAddrInfoW failed with status {:d}", error);
        FwpmEngineClose(hEngine);
        WSACleanup();
        return false;
    }

    struct sockaddr_in* pSockAddr = (struct sockaddr_in*)plIpAddrInfo->ai_addr;
    DWORD ipAddress = ntohl(pSockAddr->sin_addr.S_un.S_addr);

    FWPM_FILTER_CONDITION conditions[4] = { 0 };
    ZeroMemory(&conditions[0], sizeof(FWPM_FILTER_CONDITION));
    conditions[0].fieldKey = FWPM_CONDITION_ALE_APP_ID;
    conditions[0].matchType = FWP_MATCH_NOT_EQUAL;
    conditions[0].conditionValue.type = FWP_BYTE_BLOB_TYPE;
    conditions[0].conditionValue.byteBlob = pAppId;

    FWP_V4_ADDR_AND_MASK addrAndMask = { 0 };
    ZeroMemory(&conditions[1], sizeof(FWPM_FILTER_CONDITION));
    conditions[1].fieldKey = FWPM_CONDITION_IP_REMOTE_ADDRESS;
    conditions[1].matchType = FWP_MATCH_EQUAL;
    conditions[1].conditionValue.type = FWP_V4_ADDR_MASK;
    addrAndMask.addr = ipAddress;
    addrAndMask.mask = 0xFFFFFFFF;
    conditions[1].conditionValue.v4AddrMask = &addrAndMask;

    FWPM_FILTER filter = { 0 };
    ZeroMemory(&filter, sizeof(FWPM_FILTER));
    filter.filterKey = FW_RULE_KEY;
    filter.displayData.name = (wchar_t*)Args[2].data();
    filter.displayData.description = nullptr;
    filter.layerKey = FWPM_LAYER_ALE_AUTH_CONNECT_V4;
    filter.weight.type = FWP_EMPTY;
    filter.numFilterConditions = 2;
    filter.filterCondition = conditions;
    filter.action.type = FWP_ACTION_BLOCK;

    UINT64 id = 0;
    error = FwpmFilterAdd(hEngine, &filter, nullptr, &id);

    FwpmFreeMemory(reinterpret_cast<void**>(&pAppId));
    FwpmEngineClose(hEngine);
    WSACleanup();

    if (ERROR_SUCCESS != error)
    {
        LOG_ERR(L"FwpmFilterAdd failed with status {:d}\n", error);
        return false;
    }

    LOG_ERR(L"Added filter rule {:x} for key {{491A84E7-0E26-4F65-8644-D315B05068AB}}\n", id);

    return true;
}


bool RemoveFirewallrule(CommandArguments Args)
{
    UNREFERENCED_PARAMETER(Args);

    HANDLE hEngine = nullptr;
    auto status = FwpmEngineOpen(nullptr,
        RPC_C_AUTHN_DEFAULT,
        nullptr,
        nullptr,
        &hEngine);
    if (ERROR_SUCCESS != status)
    {
        LOG_ERR(L"FwpmFilterDeleteById failed with status {:x}", (ULONG)status);
        return false;
    }

    status = FwpmFilterDeleteByKey(hEngine, &FW_RULE_KEY);

    FwpmEngineClose(hEngine);

    if (ERROR_SUCCESS != status)
    {
        LOG_ERR(L"FwpmFilterDeleteById failed with status {:x}", (ULONG)status);
        return false;
    }
    LOG_MSG(L"Removed filters for key {{491A84E7-0E26-4F65-8644-D315B05068AB}}");

    return true;
}