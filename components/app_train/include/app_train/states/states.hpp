#pragma once

#include "app_train/context.hpp"
#include "app_train/states/discovery_state.hpp"
#include "state_machine/machine.hpp"

namespace train {
    using states = state_list<discovery_state>;

    using state_machine = machine<states, context&>;
} // namespace train
