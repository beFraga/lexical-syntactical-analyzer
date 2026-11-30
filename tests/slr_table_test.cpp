#include <iostream>
#include <cassert>
#include "SlrTable.h"
#include "Grammar.h"
#include "CanonicalCollection.h"

void testSlrTableDirect() {
    SlrTable table;

    Action s1{ActionType::Shift, 1};
    assert(table.addTransition(0, "a", s1));
    assert(table.addTransition(0, "a", s1));

    Action r2{ActionType::Reduce, 2};
    assert(!table.addTransition(0, "a", r2));

    Action got = table.getTransition(0, "a");
    assert(got.type == ActionType::Shift);
    assert(got.dest == 1);

    Action err = table.getTransition(0, "b");
    assert(err.type == ActionType::Error);

    Action errState = table.getTransition(99, "a");
    assert(errState.type == ActionType::Error);

    table.clear();
    assert(table.getTransition(0, "a").type == ActionType::Error);
}

void testGrammarSlrTableDragonBook() {
    Grammar g;
    g.addProduction("<S'>", {"<S>"});
    g.addProduction("<S>", {"<C>", "<C>"});
    g.addProduction("<C>", {"c", "<C>"});
    g.addProduction("<C>", {"d"});
    g.setInitialSymbol("<S'>");

    g.computeSlrTable(false);
    const SlrTable & table = g.getSlrTable();

    CanonicalCollection cc(g, false);
    int i1 = cc.getTransition(0, "<S>");
    int i3 = cc.getTransition(0, "c");
    int i4 = cc.getTransition(0, "d");

    Action aC = table.getTransition(0, "c");
    assert(aC.type == ActionType::Shift && aC.dest == i3);

    Action aD = table.getTransition(0, "d");
    assert(aD.type == ActionType::Shift && aD.dest == i4);

    Action aS = table.getTransition(0, "<S>");
    assert(aS.type == ActionType::Goto && aS.dest == i1);

    Action aAccept = table.getTransition(i1, "$");
    assert(aAccept.type == ActionType::Accept);

    Action aReduceD = table.getTransition(i4, "$");
    assert(aReduceD.type == ActionType::Reduce && aReduceD.dest == 3);
}

void testGrammarSlrTableArithmetic() {
    Grammar g;
    g.addProduction("<E>", {"<E>", "+", "<T>"});
    g.addProduction("<E>", {"<T>"});
    g.addProduction("<T>", {"<T>", "*", "<F>"});
    g.addProduction("<T>", {"<F>"});
    g.addProduction("<F>", {"(", "<E>", ")"});
    g.addProduction("<F>", {"id"});
    g.setInitialSymbol("<E>");

    g.computeSlrTable(true);
    const SlrTable & table = g.getSlrTable();

    CanonicalCollection cc(g, false);
    int toE = cc.getTransition(0, "<E>");
    int toLP = cc.getTransition(0, "(");
    int toId = cc.getTransition(0, "id");

    assert(table.getTransition(0, "id").type == ActionType::Shift);
    assert(table.getTransition(0, "id").dest == toId);

    assert(table.getTransition(0, "(").type == ActionType::Shift);
    assert(table.getTransition(0, "(").dest == toLP);

    assert(table.getTransition(0, "<E>").type == ActionType::Goto);
    assert(table.getTransition(0, "<E>").dest == toE);

    assert(table.getTransition(toE, "$").type == ActionType::Accept);
    assert(table.getTransition(toE, "+").type == ActionType::Shift);
}

int main() {
    testSlrTableDirect();
    testGrammarSlrTableDragonBook();
    testGrammarSlrTableArithmetic();
    std::cout << "All SLR table tests passed!" << std::endl;
    return 0;
}
