#pragma once

#include "state_machine/machine_context.hpp"
#include "state_machine/machine.hpp"

#include "state_machine/states/acknowledge_state.hpp"
#include "state_machine/states/discovery_state.hpp"

namespace train {
    using train_states = state_list<
        acknowledge_state
    >;

    using train_machine = machine<train_states, machine_contxt&>;
}