#include "Math.h"

glm::mat4 Math::perspective(float fov, float aspect, float near, float far) {
    return glm::perspective(fov, aspect, near, far);
}
