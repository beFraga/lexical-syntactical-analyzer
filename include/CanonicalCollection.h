#pragma once
#include <string>
#include <vector>
#include <map>
#include <set>
#include <iostream>
#include "Grammar.h"
#include "Closure.h"

class CanonicalCollection {
private:
    Grammar & _grammar;
    Closure _closure;

    std::vector<State> _states;
    std::map<State, int> _stateIndex;
    std::map<int, std::map<std::string, int>> _transitions;

public:
    explicit CanonicalCollection(Grammar & grammar, bool autoAugment = true);

    void build();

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

    void print(std::ostream & os = std::cout) const;
};
