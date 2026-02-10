#pragma once

// Centralized GLM configuration and includes.
#define GLM_FORCE_STANDARD_FUNC

#if !defined(_CRT_FUNCTIONS_REQUIRED) || (_CRT_FUNCTIONS_REQUIRED == 0)
#undef _CRT_FUNCTIONS_REQUIRED
#define _CRT_FUNCTIONS_REQUIRED 1
#endif

#include <math.h>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
