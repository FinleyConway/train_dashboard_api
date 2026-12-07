#pragma once
 
#include <concepts>

namespace train {
    // every state needs on_enter() and on_exit().
    template<typename State>
    concept state_type = requires (State& t) {
        { t.on_enter() } -> std::same_as<void>;
        { t.on_exit() }  -> std::same_as<void>;
    };

    // optional update callback
    template<typename State>
    concept has_update = state_type<State> && requires (State& t) {
        { t.update() } -> std::same_as<void>;
    };
     
    template<typename State>
    inline constexpr bool has_update_v = has_update<State>;
     
    template<typename State>
    concept declares_update = requires (State& t) { t.update(); };
    
    // a state can optionally declare a parent with "using super = ParentState;"
    template<typename State>
    concept has_super = state_type<State> && requires {
        typename State::super;
    };
     
    // a state with no parent.
    template<typename State>
    concept root_state = state_type<State> && !has_super<State>;
     
    template<typename State>
    concept substate = has_super<State> && root_state<typename State::super>;
     
    // anything allowed in a state_list.
    template<typename State>
    concept valid_state = root_state<State> || substate<State>;
     
    // super_of_t<S> is S::super, or void if S has no parent.
    template<typename State>
    struct super_of { using type = void; };
     
    template<has_super State>
    struct super_of<State> { using type = typename State::super; };
     
    template<typename State>
    using super_of_t = typename super_of<State>::type;
}