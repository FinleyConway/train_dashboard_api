#pragma once

#include <utility>
#include <cstddef>
#include <type_traits>

#include "state_machine/types/state_variant.hpp"

namespace train {
    struct no_context {};
    
    template<state_list_type States, typename Context = void>
    class machine{
        static_assert(
            supers_registered_v<States>,
            "every state's super must also appear in the state_list"
        );
    
        static constexpr bool has_context = !std::is_void_v<Context>;
        static constexpr bool needs_update = any_update_v<States>;
        using context_type  = std::remove_reference_t<Context>;
        using context_ref    = std::add_lvalue_reference_t<context_type>;
        using stored_context = std::conditional_t<has_context, Context, no_context>;
        using state_variant = to_variant_t<States>;
        using super_variant = to_variant_t<supers_of_t<States>>;
        using transition_cb = void(*)();
    
    public:
        machine() requires (!has_context) {}
    
        template<typename C = Context> requires (!std::is_void_v<C>)
        explicit machine(std::type_identity_t<C> ctx) : m_ctx(std::forward<C>(ctx)) {}
    
        ~machine() {    
            visit_current(m_super, [](auto& s) { s.on_exit(); });  
            visit_current(m_state, [](auto& s) { s.on_exit(); });
        }
    
        machine(const machine&) = delete;
        machine& operator=(const machine&) = delete;
    
        machine(machine&&) = default;
        machine& operator=(machine&&) = default;
    
    public:
        void on_transition_cb(transition_cb cb) {
            m_callback = cb;
        }
        
        template<typename State, typename... Args> requires (contains_v<States, State>)
        void transition_to(Args... args) {
            using new_super = super_of_t<State>;
    
            visit_current(m_state, [](auto& s) { s.on_exit(); });  
    
            // does the next state not have a super?
            if constexpr (std::is_void_v<new_super>) {
                // on_exit parent and set the state to null
                visit_current(m_super, [](auto& s) { s.on_exit(); });  
                m_super.template emplace<std::monostate>();
            }
            // is the current super different to the next super?
            else if (!std::holds_alternative<new_super>(m_super)) {
                // on_exit parent and set the state to the next super state
                visit_current(m_super, [](auto& s) { s.on_exit(); });   
                emplace_into<new_super>(m_super);
                std::get<new_super>(m_super).on_enter();                   
            }
    
            // if neither branches happen we state on the same super state
    
            // switch to the new state
            emplace_into<State>(m_state, std::forward<Args>(args)...);
            visit_current(m_state, [](auto& s) { s.on_enter(); });  

            if (m_callback != nullptr) {
                m_callback();
            }
        }

        void update() {
            if constexpr (needs_update) {
                visit_current(m_super, [](auto& s) { call_update(s); });
                visit_current(m_state, [](auto& s) { call_update(s); });
            }
        }

        bool current_state_has_update() const { return current_has_update(m_state); }
        
        bool current_super_has_update() const { return current_has_update(m_super); }
        
        bool has_state() const { return m_state.index() != 0; }
    
        template<typename State> requires (contains_v<States, State>)
        bool is_in() const { 
            return std::holds_alternative<State>(m_state); 
        }
    
        template<typename State> requires (contains_v<States, State>)
        State* state() { 
            return std::get_if<State>(&m_state); 
        }
     
        template<typename State> requires (contains_v<States, State>)
        const State* state() const { 
            return std::get_if<State>(&m_state); 
        }    
    
        template<typename Super> requires (contains_v<supers_of_t<States>, Super>)
        Super* super() { 
            return std::get_if<Super>(&m_super); 
        }
     
        template<typename Super> requires (contains_v<supers_of_t<States>, Super>)
        const Super* super() const { 
            return std::get_if<Super>(&m_super); 
        }
    
    private:
        template<typename Variant>
        static bool current_has_update(const Variant& v) {
            bool result = false;
            
            visit_current(v, [&](const auto& s) {
                result = has_update_v<std::remove_cvref_t<decltype(s)>>;
            });
            
            return result;
        }
        
        template<typename State>
        static void call_update(State& s) {
            if constexpr (has_update_v<State>) s.update();
        }
        
        template<typename State, typename Variant, typename... Args>
        constexpr void emplace_into(Variant& v, Args&&... args) {
            // tried in this order (first match wins):
            //   State(machine&, Context&, Args...)
            //   State(Context&, Args...)
            //   State(machine&, Args...)
            //   State(Args...)
    
            if constexpr (has_context && std::constructible_from<State, machine&, context_ref, Args...>) {
                v.template emplace<State>(*this, m_ctx, std::forward<Args>(args)...);
            } 
            else if constexpr (has_context && std::constructible_from<State, context_ref, Args...>) {
                v.template emplace<State>(m_ctx, std::forward<Args>(args)...);
            } 
            else if constexpr (std::constructible_from<State, machine&, Args...>) {
                v.template emplace<State>(*this, std::forward<Args>(args)...);
            } 
            else {
                static_assert(
                    std::constructible_from<State, Args...>,
                    "state is not constructible from (machine&, context_type&, Args...), "
                    "(context_type&, Args...), (machine&, Args...) or (Args...)"
                );
    
                v.template emplace<State>(std::forward<Args>(args)...);
            }
        }
    
        template<typename Variant, typename Fn>
        static constexpr bool visit_current(Variant& v, Fn&& fn) {
            constexpr size_t size = std::variant_size_v<std::remove_const_t<Variant>> - 1;
        
            return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
                return (
                    (v.index() == Is + 1
                        ? (fn(*std::get_if<Is + 1>(&v)), true)
                        : false) || ...
                );
            }(std::make_index_sequence<size>{});
        }
    
    private:
        [[no_unique_address]] stored_context m_ctx; 
        state_variant m_state{}; // starts as std::monostate
        super_variant m_super{}; 
        transition_cb m_callback = nullptr;
    };
}