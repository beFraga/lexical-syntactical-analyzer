#include <cassert>
#include "Grammar.h"

int main() {
    // Dragon Book Fig. 4.38: moves of the LR parser on "id * id + id".
    // After augmentation the production ids match the book: 0 = E' -> E, 1 = E -> E + T, ..., 6 = F -> id
    Grammar e;
    e.addProduction("<E>", {"<E>", "+", "<T>"});
    e.addProduction("<E>", {"<T>"});
    e.addProduction("<T>", {"<T>", "*", "<F>"});
    e.addProduction("<T>", {"<F>"});
    e.addProduction("<F>", {"(", "<E>", ")"});
    e.addProduction("<F>", {"id"});
    e.setInitialSymbol("<E>");
    e.computeSlrTable();
    assert((e.parse({"id", "*", "id", "+", "id"}) == vector<int>{6, 4, 6, 3, 2, 6, 4, 1}));
    assert(!e.parse({"id", "+"}));
    assert(!e.parse({"id", "id"}));

    // Epsilon production pops nothing: S -> a S b | &
    Grammar g;
    g.addProduction("<S>", {"a", "<S>", "b"});
    g.addProduction("<S>", {"&"});
    g.setInitialSymbol("<S>");
    g.computeSlrTable();
    assert((g.parse({"a", "a", "b", "b"}) == vector<int>{2, 1, 1}));
    assert((g.parse({}) == vector<int>{2}));
    assert(!g.parse({"a", "b", "b"}));

    cout << "All LR-parsing tests passed!" << endl;
}
