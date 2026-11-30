#include <iostream>
#include <cassert>
#include "Automaton.h"
#include "LexicalTree.h"

void testManualUnion() {
    Automaton a1;
    a1.addState(0);
    a1.addState(1);
    a1.setInitialState(0);
    a1.addFinalState(1, "tok1");
    a1.addTransition(0, 'a', 1);

    Automaton a2;
    a2.addState(0);
    a2.addState(1);
    a2.setInitialState(0);
    a2.addFinalState(1, "tok2");
    a2.addTransition(0, 'b', 1);

    Automaton united = Automaton::unite({a1, a2});
    int init = united.getInitialState();
    auto eps = united.getEpsilonTransitions(init);
    assert(eps.size() == 2);

    int finalCount = 0;
    for (int s : united.getFinalStates()) {
        string pattern = united.getTokenPattern(s);
        if (pattern == "tok1" || pattern == "tok2") {
            finalCount++;
        }
    }
    assert(finalCount == 2);
}

void testLexicalTreeUnion() {
    LexicalTree t1("abc");
    Automaton a1 = t1.build_dfa("tok_abc");

    LexicalTree t2("xyz");
    Automaton a2 = t2.build_dfa("tok_xyz");

    Automaton united = Automaton::unite({a1, a2});
    int init = united.getInitialState();
    assert(!united.getEpsilonTransitions(init).empty());
    assert(united.getFinalStates().size() >= 2);
}

int main() {
    testManualUnion();
    testLexicalTreeUnion();
    std::cout << "All union tests passed!" << std::endl;
    return 0;
}
