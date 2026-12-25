#include "semantics/option/option_defn.h"
DEFINE_OPTION_STRUCT(int)
DEFINE_OPTION_FUNCTIONS(static inline, int)

#include "core/slice.h"
DEFINE_SLICE(int)

#include "data/vec/vec.h"
DEFINE_VEC(static inline, int)
DEFINE_VEC_SLICE(int)
