#include <iostream>
#include <cassert>
#include <vector>
#include <string>
#include "Automaton.h"
#include "LexicalTree.h"

void testMinimizationEquivalence() {
    LexicalTree t1("[a-zA-Z]([a-zA-Z]|[0-9])*");
    LexicalTree t2("[1-9][0-9]*|0");
    Automaton a1 = t1.build_dfa("id");
    Automaton a2 = t2.build_dfa("num");

    Automaton united = Automaton::unite({a1, a2});
    Automaton dfa = Automaton::determinize(united);
    Automaton minDfa = Automaton::minimize(dfa);

    assert(minDfa.getStates().size() <= dfa.getStates().size());

    std::vector<std::string> testWords = {
        "a1", "0", "teste2", "21", "alpha123", "3444", "012", "", "+", "a", "9"
    };

    for (const auto & word : testWords) {
        assert(minDfa.eval(word) == dfa.eval(word));
    }
}

void testPreserveTokens() {
    Automaton dfa;
    dfa.addState(0);
    dfa.addState(1);
    dfa.addState(2);
    dfa.setInitialState(0);
    dfa.addTransition(0, 'a', 1);
    dfa.addTransition(0, 'b', 2);
    dfa.addFinalState(1, "tokA");
    dfa.addFinalState(2, "tokB");

    Automaton minDfa = Automaton::minimize(dfa);
    assert(minDfa.eval("a") == "tokA");
    assert(minDfa.eval("b") == "tokB");
}

int main() {
    testMinimizationEquivalence();
    testPreserveTokens();
    std::cout << "All minimization tests passed!" << std::endl;
    return 0;
}
