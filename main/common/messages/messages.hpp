#pragma once

#include "common/messages/messages/discover.hpp"
#include "common/messages/types/registry_types.hpp"

namespace train {
    using messages = message_list<
        discover,
        acknowledge
    >;
}