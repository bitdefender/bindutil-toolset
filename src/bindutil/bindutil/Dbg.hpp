#ifndef _DBG_HPP_
#define _DBG_HPP_
/*
 * Copyright (c) 2024 Bitdefender
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef DBG_ASSERT
#if defined(_DEBUG)
#define DBG_ASSERT(_Expr) __analysis_assume(_Expr);if(!(_Expr)){DbgRaiseAssertionFailure();}
#else
#define DBG_ASSERT(_Expr) ((void) 0)
#endif // DEBUG
#endif // DBG_ASSERT

#ifdef _DEBUG
#define DBG_VERIFYMSG(_msg, _Expr) ((_Expr) ? true : (DbgRaiseAssertionFailure(), false))
#define DBG_VERIFY(_Expr) ((_Expr) ? true : (DbgRaiseAssertionFailure(), false))
#else
#define DBG_VERIFYMSG(_msg, _Expr) ((_Expr) ? true : false)
#define DBG_VERIFY(_Expr) ((_Expr) ? true : false)
#endif //DEBUG


#endif // !_DBG_HPP_
