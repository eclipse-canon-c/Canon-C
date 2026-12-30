/* my_types.h -- the program's own Result, declared, as result_defn.h's example includes it. */
#ifndef MY_TYPES_H
#define MY_TYPES_H
#include "semantics/result/result_decl.h"
typedef enum { ERR_NONE, ERR_IO } error;
DECLARE_RESULT_ALL(extern, int, error)
#endif
