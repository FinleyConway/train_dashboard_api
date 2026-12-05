#pragma once

#include "state_machine/states/discovery_state.hpp"
#include "state_machine/states/wifi_start_state.hpp"
#include "state_machine/types/state_list.hpp"

namespace train {
    using train_states = state_list<
        wifi_start_state,
        discovery_state
    >;
}