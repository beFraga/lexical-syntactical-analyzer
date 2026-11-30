#include "CanonicalCollection.h"
#include <iomanip>

CanonicalCollection::CanonicalCollection(Grammar & grammar, bool autoAugment)
    : _grammar(grammar), _closure(_grammar) {
    if (autoAugment) {
        _grammar.augment();
    }
    _grammar.computeFirst();
    build();
}

void CanonicalCollection::build() {
    _states.clear();
    _stateIndex.clear();
    _transitions.clear();

    const auto & prods = _grammar.getProductions();
    const std::string & startSymbol = _grammar.getInitialSymbol();

    // Form initial items: [S' -> • S, $]
    State initialItems;
    for (size_t i = 0; i < prods.size(); ++i) {
        if (prods[i].head == startSymbol) {
            initialItems.insert(Item(static_cast<int>(i), 0, _grammar.getStackBottom()));
        }
    }

    if (initialItems.empty()) {
        std::cerr << "Warning: No production found with head " << startSymbol << std::endl;
        return;
    }

    // C = { CLOSURE({[S' -> • S, $]}) }
    State I0 = _closure.closure(initialItems);
    _states.push_back(I0);
    _stateIndex[I0] = 0;

    // Procedure items(G') - Dragon Book Algorithm 4.53
    // Repeat for each set of items I in C:
    for (size_t i = 0; i < _states.size(); ++i) {
        const State current = _states[i];

        // Gather each grammar symbol X that appears after the dot in some item of I
        std::set<std::string> symbols;
        for (const Item & item : current) {
            std::string sym = _closure.getNextSymbol(item);
            if (!sym.empty() && sym != Grammar::getEpsilon()) {
                symbols.insert(sym);
            }
        }

        // For each grammar symbol X:
        for (const std::string & X : symbols) {
            // Compute GOTO(I, X)
            State nextState = _closure.goTo(current, X);
            if (nextState.empty()) continue;

            // If GOTO(I, X) is not already in C, add it to C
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

    auto symIt = stateIt->second.find(symbol);
    if (symIt == stateIt->second.end()) return -1;

    return symIt->second;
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
    os << "Canonical Collection of LR(1) Items (" << _states.size() << " states):\n";
    os << "====================================================\n\n";

    for (size_t i = 0; i < _states.size(); ++i) {
        os << "State I" << i << ":\n";
        _closure.printState(_states[i], os);

        auto transIt = _transitions.find(static_cast<int>(i));
        if (transIt != _transitions.end() && !transIt->second.empty()) {
            os << "  Transitions:\n";
            for (const auto & [sym, target] : transIt->second) {
                os << "    on " << std::setw(8) << sym << " -> State I" << target << "\n";
            }
        }
        os << "\n";
    }
}
