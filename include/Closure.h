#pragma once
#include <string>
#include <vector>
#include <tuple>
#include <set>
#include <iostream>
#include "Grammar.h"

struct Item {
    int prodId;
    int dot;

    Item();
    Item(int p, int d);

    bool operator<(const Item & other) const;
    bool operator==(const Item & other) const;
    bool operator!=(const Item & other) const;

    std::string toString(const Grammar & grammar) const;
};

using State = std::set<Item>;
using ItemSet = State;

class Closure {
private:
    Grammar & _grammar;

public:
    explicit Closure(Grammar & g);

    State closure(const State & items);
    State goTo(const State & items, const std::string & symbol);

    bool isDotAtEnd(const Item & item) const;
    std::string getNextSymbol(const Item & item) const;

    Grammar & getGrammar() const;
    void printState(const State & items, std::ostream & os = std::cout) const;
};
