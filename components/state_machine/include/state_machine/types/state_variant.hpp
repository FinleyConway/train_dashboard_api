#pragma once

#include "state_machine/types/state_list.hpp"

#include <variant>

namespace train {
    template<typename List>
    struct to_variant;

    template<typename... Ts>
    struct to_variant<state_list<Ts...>> {
        using type = std::variant<std::monostate, Ts...>;
    };

    template<typename... Ts>
    struct to_variant<type_list<Ts...>> {
        using type = std::variant<std::monostate, Ts...>;
    };

    template<typename List>
    using to_variant_t = typename to_variant<List>::type;
} // namespace train
