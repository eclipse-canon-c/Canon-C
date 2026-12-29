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


/* Two more Results for result_test.c, in a header as bool_containers.h's are,
 * which it includes after its own MyError and Results.
 *
 * Of bool, whose name <stdbool.h> makes _Bool of before C23. And of a pointer,
 * with an Ok that refuses NULL, as result_impl.h's "Customization example"
 * says: last, for every type instantiated after it takes the new one
 * (VERIFY-385). */
#ifndef CANON_TEST_SUPPORT_RESULT_TYPES_H
#define CANON_TEST_SUPPORT_RESULT_TYPES_H

#include "semantics/result/result.h"

CANON_RESULT(bool, MyError)

typedef const char* text_ptr;
#undef  IMPL_RESULT_OK
#define IMPL_RESULT_OK(_t, _e, _tres, _param) \
    { \
        require_msg((_param) != NULL, "result_ok: NULL pointer not allowed"); \
        return CANON_VALUE_(_tres, true, { (_param) }); \
    }
CANON_RESULT(text_ptr, MyError)

#endif /* CANON_TEST_SUPPORT_RESULT_TYPES_H */
