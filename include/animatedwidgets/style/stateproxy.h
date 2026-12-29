#pragma once

#include "animatedwidgets/style/styleprimitives.h"

namespace animatedwidgets {

// Non-owning fluent view bound to an owner style storage and an immutable combined StateSet.
// Chained state selectors produce new prvalue views via C++17 guaranteed copy elision so sibling
// chains never mutate an existing proxy's state set, while copy/move/assignment remain disallowed.
template <typename Derived, typename StorageT>
class StateStyleProxy {
public:
    StateStyleProxy(StorageT& storage, StateSet states)
        : m_storage(storage)
        , m_states(states)
    {
    }

    StateStyleProxy(const StateStyleProxy&) = delete;
    StateStyleProxy(StateStyleProxy&&) = delete;
    StateStyleProxy& operator=(const StateStyleProxy&) = delete;
    StateStyleProxy& operator=(StateStyleProxy&&) = delete;

    StateSet states() const {
        return m_states;
    }

protected:
    ~StateStyleProxy() = default;

    StorageT& storage() const {
        return m_storage;
    }

    Derived& self() {
        return static_cast<Derived&>(*this);
    }

    Derived withState(StyleState state) const {
        return Derived(m_storage, m_states.with(state));
    }

    Derived rebind() const {
        return Derived(m_storage, m_states);
    }

private:
    StorageT& m_storage;
    const StateSet m_states;
};

} // namespace animatedwidgets
