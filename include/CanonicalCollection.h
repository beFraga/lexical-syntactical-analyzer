#pragma once
#include <string>
#include <vector>
#include <map>
#include <set>
#include <iostream>
#include "Grammar.h"
#include "Closure.h"

// CanonicalCollection generates the sets of LR(1) items (the canonical LR collection)
// and transitions for syntax analysis, based on Aho, Lam, Sethi, Ullman (Dragon Book),
// Section 4.7.2, Algorithm 4.53 (procedure items(G')).
class CanonicalCollection {
private:
    Grammar & _grammar;
    Closure _closure;

    // Canonical collection of sets of items C = { I_0, I_1, ..., I_{n-1} }
    std::vector<State> _states;

    // Fast state lookup: state -> state index
    std::map<State, int> _stateIndex;

    // Transitions (GOTO table between states):
    // _transitions[sourceStateId][grammarSymbol] = targetStateId
    std::map<int, std::map<std::string, int>> _transitions;

public:
    // If autoAugment is true, automatically augments the grammar with S' -> S
    // if the start symbol has not been augmented already.
    explicit CanonicalCollection(Grammar & grammar, bool autoAugment = true);

    // Executes Dragon Book Algorithm 4.53 to construct C and the GOTO transitions
    void build();

    // Query methods
    size_t size() const;
    const std::vector<State> & getStates() const;
    const State & getState(int index) const;
    int getStateIndex(const State & state) const;

    const std::map<int, std::map<std::string, int>> & getTransitions() const;
    int getTransition(int stateId, const std::string & symbol) const;

    Grammar & getGrammar();
    const Grammar & getGrammar() const;
    Closure & getClosure();
    const Closure & getClosure() const;

    // Prints the canonical collection (all states and transitions)
    void print(std::ostream & os = std::cout) const;
};
