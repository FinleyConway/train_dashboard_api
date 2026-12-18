#pragma once

#include <type_traits>

namespace train {
    template<typename T>
    concept primitive_type = std::is_arithmetic_v<T> || std::is_enum_v<T>;
}
