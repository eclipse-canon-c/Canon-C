/***************************************************************************
 * Copyright (C) 2026 Eclipse Canon-C contributors
 *
 * This program and the accompanying materials are made available under the
 * terms of the MIT License which is available at
 * https://opensource.org/licenses/MIT.
 *
 * AI Disclosure: This file was largely AI-generated.
 * The AI-generated portions may be considered public domain (CC0-1.0)
 * and not subject to the project's licence. The human contributor has
 * reviewed and verified that the code is correct.
 *
 * SPDX-License-Identifier: MIT AND CC0-1.0
 **************************************************************************/


/* Two more Options for option_test.c, in a header as bool_containers.h's are.
 *
 * Of a struct that begins with an array, whose None had GCC warn of missing
 * braces, an error in the tests (VERIFY-385). And of a pointer, with a Some
 * that refuses NULL, as option_impl.h's "Customization example" says: last,
 * for every type instantiated after it takes the new one. */
#ifndef CANON_TEST_SUPPORT_OPTION_TYPES_H
#define CANON_TEST_SUPPORT_OPTION_TYPES_H

#include "semantics/option/option.h"

typedef struct { char name[8]; int id; } Tag;
CANON_OPTION(Tag)

typedef const char* text_ptr;
#undef  IMPL_OPTION_SOME
#define IMPL_OPTION_SOME(_t, _topt, _param) \
    { \
        require_msg((_param) != NULL, "option_some: NULL pointer not allowed"); \
        return CANON_VALUE_(_topt, true, (_param)); \
    }
CANON_OPTION(text_ptr)

#endif /* CANON_TEST_SUPPORT_OPTION_TYPES_H */
