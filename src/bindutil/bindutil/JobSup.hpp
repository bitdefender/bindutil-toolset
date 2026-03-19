#ifndef _JOB_SUP_HPP_
#define _JOB_SUP_HPP_
/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

HANDLE GetJobHandleByName(std::wstring_view JobName);
HANDLE GetOrCreateJob(std::wstring_view JobName);

#endif // !_JOB_SUP_HPP_
