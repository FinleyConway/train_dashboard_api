#pragma once

#include "state_machine/machine.hpp"
#include "state_machine/machine_context.hpp"

namespace train {
    using states = state_list<acknowledge_state>;

    using machine = machine<states, machine_context&>;
} // namespace train
