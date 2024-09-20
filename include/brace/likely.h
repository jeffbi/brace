//////////////////////////////////////////////////////////////////////
//
// Copyright (c) 2024 Jeffrey K. Bienstadt
//
// This file is part of the brace C++ library.
//
// Distributed under the MIT software license, see the accompanying
// file LICENSE or http://www.opensource.org/licenses/mit-license.php.
//////////////////////////////////////////////////////////////////////

/// \file likely.h
///
/// \author Jeff Bienstadt

#ifndef BRACE_LIB_LIKELY_INC
#define BRACE_LIB_LIKELY_INC

#if defined(__GNUC__) && (__GNUC__ > 2) && defined(__OPTIMIZE__)
#    define likely(x) __builtin_expect((x), 1)
#    define unlikely(x) __builtin_expect((x), 0)
#else
#    define likely(x) (x)
#    define unlikely(x) (x)
#endif


#endif
