#include "CanonicalCollection.h"
#include <iomanip>

CanonicalCollection::CanonicalCollection(Grammar & grammar, bool autoAugment)
    : _grammar(grammar), _closure(_grammar) {
    if (autoAugment) {
        _grammar.augment();
    }
    build();
}

void CanonicalCollection::build() {
    _states.clear();
    _stateIndex.clear();
    _transitions.clear();

    const auto & prods = _grammar.getProductions();
    const std::string & startSymbol = _grammar.getInitialSymbol();

    State initialItems;
    for (size_t i = 0; i < prods.size(); ++i) {
        if (prods[i].head == startSymbol) {
            initialItems.insert(Item(static_cast<int>(i), 0));
        }
    }

    if (initialItems.empty()) {
        std::cerr << "Warning: No production found with head " << startSymbol << std::endl;
        return;
    }

    State I0 = _closure.closure(initialItems);
    _states.push_back(I0);
    _stateIndex[I0] = 0;

    for (size_t i = 0; i < _states.size(); ++i) {
        const State current = _states[i];

        std::set<std::string> symbols;
        for (const Item & item : current) {
            std::string sym = _closure.getNextSymbol(item);
            if (!sym.empty() && sym != Grammar::getEpsilon()) {
                symbols.insert(sym);
            }
        }

        for (const std::string & X : symbols) {
            State nextState = _closure.goTo(current, X);
            if (nextState.empty()) continue;

            auto it = _stateIndex.find(nextState);
            int targetIdx;
            if (it == _stateIndex.end()) {
                targetIdx = static_cast<int>(_states.size());
                _states.push_back(nextState);
                _stateIndex[nextState] = targetIdx;
            } else {
                targetIdx = it->second;
            }

            _transitions[static_cast<int>(i)][X] = targetIdx;
        }
    }
}

size_t CanonicalCollection::size() const {
    return _states.size();
}

const std::vector<State> & CanonicalCollection::getStates() const {
    return _states;
}

const State & CanonicalCollection::getState(int index) const {
    return _states.at(index);
}

int CanonicalCollection::getStateIndex(const State & state) const {
    auto it = _stateIndex.find(state);
    if (it != _stateIndex.end()) {
        return it->second;
    }
    return -1;
}

const std::map<int, std::map<std::string, int>> & CanonicalCollection::getTransitions() const {
    return _transitions;
}

int CanonicalCollection::getTransition(int stateId, const std::string & symbol) const {
    auto stateIt = _transitions.find(stateId);
    if (stateIt == _transitions.end()) return -1;
    auto transIt = stateIt->second.find(symbol);
    if (transIt == stateIt->second.end()) return -1;
    return transIt->second;
}

Grammar & CanonicalCollection::getGrammar() {
    return _grammar;
}

const Grammar & CanonicalCollection::getGrammar() const {
    return _grammar;
}

Closure & CanonicalCollection::getClosure() {
    return _closure;
}

const Closure & CanonicalCollection::getClosure() const {
    return _closure;
}

void CanonicalCollection::print(std::ostream & os) const {
    os << "Canonical Collection (" << _states.size() << " states):\n";
    for (size_t i = 0; i < _states.size(); ++i) {
        os << "State I" << i << ":\n";
        _closure.printState(_states[i], os);

        auto it = _transitions.find(static_cast<int>(i));
        if (it != _transitions.end() && !it->second.empty()) {
            os << "  Transitions:\n";
            for (const auto & [symbol, target] : it->second) {
                os << "    on '" << symbol << "' -> I" << target << "\n";
            }
        }
        os << "\n";
    }
}
