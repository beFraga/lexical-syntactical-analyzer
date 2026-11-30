#include <iostream>
#include <cassert>
#include <set>
#include <string>
#include "Grammar.h"
#include "Closure.h"
#include "CanonicalCollection.h"

void testDragonBookExample() {
    Grammar g;
    g.addProduction("<S'>", {"<S>"});
    g.addProduction("<S>", {"<C>", "<C>"});
    g.addProduction("<C>", {"c", "<C>"});
    g.addProduction("<C>", {"d"});
    g.setInitialSymbol("<S'>");

    CanonicalCollection cc(g, false);

    assert(cc.size() == 7);

    int i0 = 0;
    int i1 = cc.getTransition(i0, "<S>");
    int i2 = cc.getTransition(i0, "<C>");
    int i3 = cc.getTransition(i0, "c");
    int i4 = cc.getTransition(i0, "d");

    assert(i1 != -1 && i2 != -1 && i3 != -1 && i4 != -1);

    assert(cc.getTransition(i1, "<S>") == -1);
    assert(cc.getTransition(i1, "<C>") == -1);

    int i5 = cc.getTransition(i2, "<C>");
    assert(i5 != -1);
    assert(cc.getTransition(i2, "c") == i3);
    assert(cc.getTransition(i2, "d") == i4);

    int i6 = cc.getTransition(i3, "<C>");
    assert(i6 != -1);
    assert(cc.getTransition(i3, "c") == i3);
    assert(cc.getTransition(i3, "d") == i4);

    const State & s1 = cc.getState(i1);
    assert(s1.size() == 1);
    Item acceptItem = *s1.begin();
    assert(acceptItem.prodId == 0 && acceptItem.dot == 1);

    const State & s4 = cc.getState(i4);
    assert(s4.size() == 1);
    Item s4Item = *s4.begin();
    assert(s4Item.prodId == 3 && s4Item.dot == 1);

    const State & s5 = cc.getState(i5);
    assert(s5.size() == 1);
    Item s5Item = *s5.begin();
    assert(s5Item.prodId == 1 && s5Item.dot == 2);

    const State & s6 = cc.getState(i6);
    assert(s6.size() == 1);
    Item s6Item = *s6.begin();
    assert(s6Item.prodId == 2 && s6Item.dot == 2);

    assert(cc.getStateIndex(s1) == i1);
    assert(cc.getStateIndex(s4) == i4);
}

void testGrammarWithEpsilon() {
    Grammar g;
    g.addProduction("<S>", {"<A>", "<S>", "<B>"});
    g.addProduction("<S>", {"&"});
    g.addProduction("<A>", {"a", "<A>"});
    g.addProduction("<A>", {"a"});
    g.addProduction("<B>", {"b", "<B>"});
    g.addProduction("<B>", {"&"});
    g.setInitialSymbol("<S>");

    CanonicalCollection cc(g, true);

    assert(cc.size() > 0);
    assert(g.getInitialSymbol() == "<S'>");

    for (size_t i = 0; i < cc.size(); ++i) {
        assert(cc.getTransition(static_cast<int>(i), "&") == -1);
    }

    const State & s0 = cc.getState(0);
    bool foundEpsilonItem = false;
    for (const Item & it : s0) {
        const Production & p = g.getProductions()[it.prodId];
        if (p.head == "<S>" && p.body.size() == 1 && p.body[0] == "&") {
            foundEpsilonItem = true;
            assert(cc.getClosure().isDotAtEnd(it));
        }
    }
    assert(foundEpsilonItem);
}

void testArithmeticGrammar() {
    Grammar g;
    g.addProduction("<E>", {"<E>", "+", "<T>"});
    g.addProduction("<E>", {"<T>"});
    g.addProduction("<T>", {"<T>", "*", "<F>"});
    g.addProduction("<T>", {"<F>"});
    g.addProduction("<F>", {"(", "<E>", ")"});
    g.addProduction("<F>", {"id"});
    g.setInitialSymbol("<E>");

    CanonicalCollection cc(g, true);

    assert(cc.size() == 12);

    int toE  = cc.getTransition(0, "<E>");
    int toT  = cc.getTransition(0, "<T>");
    int toF  = cc.getTransition(0, "<F>");
    int toLP = cc.getTransition(0, "(");
    int toId = cc.getTransition(0, "id");

    assert(toE != -1 && toT != -1 && toF != -1 && toLP != -1 && toId != -1);

    int toPlus = cc.getTransition(toE, "+");
    assert(toPlus != -1);

    int toMult = cc.getTransition(toT, "*");
    assert(toMult != -1);

    int toRP = cc.getTransition(cc.getTransition(toLP, "<E>"), ")");
    assert(toRP != -1);
}

int main() {
    testDragonBookExample();
    testGrammarWithEpsilon();
    testArithmeticGrammar();
    std::cout << "All canonical collection tests passed!" << std::endl;
    return 0;
}
