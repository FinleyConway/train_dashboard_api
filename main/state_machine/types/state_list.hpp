#pragma once

#include <cstddef>
#include <type_traits>

#include "state_machine/types/state_type.hpp"

namespace train {
    template<valid_state First, valid_state... Rest>
    struct state_list {
        static constexpr std::size_t size = 1 + sizeof...(Rest);
    };
    
    template<typename... Ts> struct type_list {};
    
    template<typename T>
    inline constexpr bool is_state_list_v = false;
    
    template<valid_state... Ss>
    inline constexpr bool is_state_list_v<state_list<Ss...>> = true;
    
    template<typename T>
    concept state_list_type = is_state_list_v<T>;
    
    // contains_v<List, T>: is T one of the list's states?
    template<typename List, typename T>
    inline constexpr bool contains_v = false;
    
    template<typename... Ss, typename T>
    inline constexpr bool contains_v<state_list<Ss...>, T> = (std::is_same_v<Ss, T> || ...);
    
    template<typename... Ss, typename T>
    inline constexpr bool contains_v<type_list<Ss...>, T> = (std::is_same_v<Ss, T> || ...);
    
    // every declared super must itself be registered in the list.
    template<typename List>
    inline constexpr bool supers_registered_v = false;
    
    template<typename... Ss>
    inline constexpr bool supers_registered_v<state_list<Ss...>> =
        ((std::is_void_v<super_of_t<Ss>> || contains_v<state_list<Ss...>, super_of_t<Ss>>) && ...);

    // does state have update
    template<typename List>
    inline constexpr bool any_update_v = false;
     
    template<typename... Ss>
    inline constexpr bool any_update_v<state_list<Ss...>> = (has_update_v<Ss> || ...);
     
    template<typename List>
    inline constexpr bool updates_valid_v = false;
     
    template<typename... Ss>
    inline constexpr bool updates_valid_v<state_list<Ss...>> =
        ((!declares_update<Ss> || has_update<Ss>) && ...);
    
    // collect the unique supers of a pack of states into a type_list (skips void).
    template<typename Acc, typename... Ss>
    struct collect_supers { using type = Acc; };
    
    template<typename... As, typename S, typename... Rest>
    struct collect_supers<type_list<As...>, S, Rest...> {
        using sup  = super_of_t<S>;
        using next = std::conditional_t<
            std::is_void_v<sup> || (std::is_same_v<As, sup> || ...),
            type_list<As...>,
            type_list<As..., sup>>;
        using type = typename collect_supers<next, Rest...>::type;
    };
    
    template<typename List> struct supers_of;
    
    template<typename... Ss>
    struct supers_of<state_list<Ss...>> {
        using type = typename collect_supers<type_list<>, Ss...>::type;
    };
    
    template<typename List>
    using supers_of_t = typename supers_of<List>::type;
}