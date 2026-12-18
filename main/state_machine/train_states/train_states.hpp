#pragma once

#include "state_machine/machine.hpp"
#include "state_machine/machine_context.hpp"
#include "state_machine/train_states/discovery_state.hpp"

namespace train {
    using train_states = state_list<discovery_state>;

    using train_machine = machine<train_states, machine_context&>;
} // namespace train
