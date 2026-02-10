#pragma once

// Ensure global C math functions are declared before any <cmath> wrappers.
#ifdef _INC_MATH
#undef _INC_MATH
#endif
#include <math.h>
