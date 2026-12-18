#pragma once

#include "state_machine/hub_states/acknowledge_state.hpp"
#include "state_machine/machine.hpp"
#include "state_machine/machine_context.hpp"

namespace train {
    using hub_states = state_list<acknowledge_state>;

    using train_machine = machine<hub_states, machine_context&>;
} // namespace train
