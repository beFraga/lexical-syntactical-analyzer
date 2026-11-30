#include <iostream>
#include <cassert>
#include <set>
#include <string>
#include "Grammar.h"
#include "Closure.h"
#include "CanonicalCollection.h"

// Test 1: Dragon Book (Aho et al.), Example 4.54 (Section 4.7)
// Grammar:
//   S' -> S
//   S  -> C C
//   C  -> c C | d
void testDragonBookExample454() {
    std::cout << "========================================" << std::endl;
    std::cout << "Test 1: Dragon Book Example 4.54" << std::endl;
    std::cout << "========================================" << std::endl;

    Grammar g;
    g.addProduction("<S'>", {"<S>"});
    g.addProduction("<S>", {"<C>", "<C>"});
    g.addProduction("<C>", {"c", "<C>"});
    g.addProduction("<C>", {"d"});
    g.setInitialSymbol("<S'>");

    CanonicalCollection cc(g, /*autoAugment=*/false);

    std::cout << "Generated " << cc.size() << " states." << std::endl;
    // Dragon Book specifies exactly 10 canonical LR(1) states: I0 through I9
    assert(cc.size() == 10);

    // Verify transitions match Dragon Book Figure 4.39 / Example 4.54:
    // GOTO(I0, S) = I1 (State with S' -> S .)
    int i0 = 0;
    int i1 = cc.getTransition(i0, "<S>");
    int i2 = cc.getTransition(i0, "<C>");
    int i3 = cc.getTransition(i0, "c");
    int i4 = cc.getTransition(i0, "d");

    assert(i1 != -1 && i2 != -1 && i3 != -1 && i4 != -1);

    // From I1: Accept state, no outgoing transitions
    assert(cc.getTransition(i1, "<S>") == -1);
    assert(cc.getTransition(i1, "<C>") == -1);

    // GOTO(I2, C) = I5, GOTO(I2, c) = I6, GOTO(I2, d) = I7
    int i5 = cc.getTransition(i2, "<C>");
    int i6 = cc.getTransition(i2, "c");
    int i7 = cc.getTransition(i2, "d");
    assert(i5 != -1 && i6 != -1 && i7 != -1);

    // GOTO(I3, C) = I8, GOTO(I3, c) = I3, GOTO(I3, d) = I4
    int i8 = cc.getTransition(i3, "<C>");
    assert(i8 != -1);
    assert(cc.getTransition(i3, "c") == i3); // self-loop on c
    assert(cc.getTransition(i3, "d") == i4);

    // GOTO(I6, C) = I9, GOTO(I6, c) = I6, GOTO(I6, d) = I7
    int i9 = cc.getTransition(i6, "<C>");
    assert(i9 != -1);
    assert(cc.getTransition(i6, "c") == i6); // self-loop on c
    assert(cc.getTransition(i6, "d") == i7);

    // Verify items in specific states:
    // State I1 has item [S' -> S ., $]
    const State & s1 = cc.getState(i1);
    assert(s1.size() == 1);
    Item acceptItem = *s1.begin();
    assert(acceptItem.prodId == 0 && acceptItem.dot == 1 && acceptItem.lookahead == "$");

    // State I4 has items [C -> d ., c] and [C -> d ., d]
    const State & s4 = cc.getState(i4);
    assert(s4.size() == 2);
    for (const Item & it : s4) {
        assert(it.dot == 1); // after 'd'
        assert(it.lookahead == "c" || it.lookahead == "d");
    }

    // State I5 has item [S -> C C ., $]
    const State & s5 = cc.getState(i5);
    assert(s5.size() == 1);
    Item s5Item = *s5.begin();
    assert(s5Item.prodId == 1 && s5Item.dot == 2 && s5Item.lookahead == "$");

    // State I7 has item [C -> d ., $]
    const State & s7 = cc.getState(i7);
    assert(s7.size() == 1);
    Item s7Item = *s7.begin();
    assert(s7Item.dot == 1 && s7Item.lookahead == "$");

    // State I8 has items [C -> c C ., c] and [C -> c C ., d]
    const State & s8 = cc.getState(i8);
    assert(s8.size() == 2);
    for (const Item & it : s8) {
        assert(it.dot == 2); // after 'c C'
        assert(it.lookahead == "c" || it.lookahead == "d");
    }

    // State I9 has item [C -> c C ., $]
    const State & s9 = cc.getState(i9);
    assert(s9.size() == 1);
    Item s9Item = *s9.begin();
    assert(s9Item.dot == 2 && s9Item.lookahead == "$");

    // Verify state lookup
    assert(cc.getStateIndex(s1) == i1);
    assert(cc.getStateIndex(s4) == i4);

    std::cout << "All Dragon Book Example 4.54 assertions passed!\n" << std::endl;
}

// Test 2: Grammar with Epsilon Productions
// S -> A S B | &
// A -> a A | a
// B -> b B | &
void testGrammarWithEpsilon() {
    std::cout << "========================================" << std::endl;
    std::cout << "Test 2: Grammar with Epsilon Productions" << std::endl;
    std::cout << "========================================" << std::endl;

    Grammar g;
    g.addProduction("<S>", {"<A>", "<S>", "<B>"});
    g.addProduction("<S>", {"&"});
    g.addProduction("<A>", {"a", "<A>"});
    g.addProduction("<A>", {"a"});
    g.addProduction("<B>", {"b", "<B>"});
    g.addProduction("<B>", {"&"});
    g.setInitialSymbol("<S>");

    CanonicalCollection cc(g, /*autoAugment=*/true);

    std::cout << "Generated " << cc.size() << " states for grammar with epsilon." << std::endl;
    assert(cc.size() > 0);

    // Initial symbol must have been augmented to <S'>
    assert(g.getInitialSymbol() == "<S'>");

    // Verify there are no transitions on epsilon "&"
    for (size_t i = 0; i < cc.size(); ++i) {
        assert(cc.getTransition(static_cast<int>(i), "&") == -1);
    }

    // Check that state 0 has the epsilon reduction item [S -> •, $]
    const State & s0 = cc.getState(0);
    bool foundEpsilonItem = false;
    for (const Item & it : s0) {
        const Production & p = g.getProductions()[it.prodId];
        if (p.head == "<S>" && p.body.size() == 1 && p.body[0] == "&") {
            foundEpsilonItem = true;
            assert(it.lookahead == "$");
            assert(cc.getClosure().isDotAtEnd(it));
        }
    }
    assert(foundEpsilonItem);

    std::cout << "All assertions for grammar with epsilon passed!\n" << std::endl;
}

// Test 3: Classic Arithmetic Expression Grammar
// E -> E + T | T
// T -> T * F | F
// F -> ( E ) | id
void testArithmeticGrammar() {
    std::cout << "========================================" << std::endl;
    std::cout << "Test 3: Classic Arithmetic Expression Grammar" << std::endl;
    std::cout << "========================================" << std::endl;

    Grammar g;
    g.addProduction("<E>", {"<E>", "+", "<T>"});
    g.addProduction("<E>", {"<T>"});
    g.addProduction("<T>", {"<T>", "*", "<F>"});
    g.addProduction("<T>", {"<F>"});
    g.addProduction("<F>", {"(", "<E>", ")"});
    g.addProduction("<F>", {"id"});
    g.setInitialSymbol("<E>");

    CanonicalCollection cc(g, /*autoAugment=*/true);

    std::cout << "Generated " << cc.size() << " states for arithmetic grammar." << std::endl;
    assert(cc.size() > 0);

    // State 0 must have transitions on <E>, <T>, <F>, "(", and "id"
    int toE  = cc.getTransition(0, "<E>");
    int toT  = cc.getTransition(0, "<T>");
    int toF  = cc.getTransition(0, "<F>");
    int toLP = cc.getTransition(0, "(");
    int toId = cc.getTransition(0, "id");

    assert(toE != -1);
    assert(toT != -1);
    assert(toF != -1);
    assert(toLP != -1);
    assert(toId != -1);

    // In State toE (which shifted <E>), we should be able to transition on "+"
    int toPlus = cc.getTransition(toE, "+");
    assert(toPlus != -1);

    // In State toT (which shifted <T>), we should be able to transition on "*"
    int toMult = cc.getTransition(toT, "*");
    assert(toMult != -1);

    std::cout << "All assertions for arithmetic grammar passed!\n" << std::endl;
}

int main() {
    testDragonBookExample454();
    testGrammarWithEpsilon();
    testArithmeticGrammar();
    std::cout << "========================================" << std::endl;
    std::cout << "All canonical collection tests passed successfully!" << std::endl;
    std::cout << "========================================" << std::endl;
    return 0;
}
