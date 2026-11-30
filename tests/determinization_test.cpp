#include <iostream>
#include <cassert>
#include "Automaton.h"
#include "LexicalTree.h"

void testEpsilonClosure() {
    Automaton nfa;
    nfa.addState(0);
    nfa.addState(1);
    nfa.addState(2);
    nfa.setInitialState(0);
    nfa.addEpsilonTransition(0, 1);
    nfa.addEpsilonTransition(1, 2);

    auto closure0 = Automaton::epsilonClosure(nfa, {0});
    assert(closure0.count(0));
    assert(closure0.count(1));
    assert(closure0.count(2));

    auto closure1 = Automaton::epsilonClosure(nfa, {1});
    assert(!closure1.count(0));
    assert(closure1.count(1));
    assert(closure1.count(2));
}

void testNfaDeterminize() {
    Automaton nfa;
    nfa.addState(0);
    nfa.addState(1);
    nfa.addState(2);
    nfa.setInitialState(0);
    nfa.addTransition(0, 'a', 1);
    nfa.addTransition(0, 'a', 2);
    nfa.addTransition(1, 'b', 1);
    nfa.addFinalState(1, "tok_ab");
    nfa.addFinalState(2, "tok_a");

    Automaton dfa = Automaton::determinize(nfa);

    for (int s : dfa.getStates()) {
        assert(dfa.getEpsilonTransitions(s).empty());
        for (char c : dfa.getAlphabet()) {
            assert(dfa.getTransitions(s, c).size() <= 1);
        }
    }

    assert(dfa.eval("a") != "REJECTED");
    assert(dfa.eval("ab") == "tok_ab");
    assert(dfa.eval("abb") == "tok_ab");
    assert(dfa.eval("c") == "REJECTED");
}

void testUnionDeterminize() {
    LexicalTree t1("cat");
    LexicalTree t2("car");
    Automaton a1 = t1.build_dfa("CAT");
    Automaton a2 = t2.build_dfa("CAR");

    Automaton united = Automaton::unite({a1, a2});
    Automaton dfa = Automaton::determinize(united);

    assert(dfa.eval("cat") == "CAT");
    assert(dfa.eval("car") == "CAR");
    assert(dfa.eval("cab") == "REJECTED");
    assert(dfa.eval("ca") == "REJECTED");
}

int main() {
    testEpsilonClosure();
    testNfaDeterminize();
    testUnionDeterminize();
    std::cout << "All determinization tests passed!" << std::endl;
    return 0;
}
