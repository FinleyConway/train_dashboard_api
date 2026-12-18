#pragma once

#include "app_hub/context.hpp"
#include "app_hub/states/acknowledge_state.hpp"
#include "state_machine/machine.hpp"

namespace train {
    using states = state_list<acknowledge_state>;

    using state_machine = machine<states, context&>;
} // namespace train
