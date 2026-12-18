#pragma once

#include "messages/messages/discover.hpp"
#include "messages/messages/acknowledge.hpp"
#include "messages/types/registry_types.hpp"

namespace train {
    using messages = message_list<
        discover,
        acknowledge
    >;
}