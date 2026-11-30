#pragma once
#include <string>
#include <vector>
#include <tuple>
#include <set>
#include <iostream>
#include "Grammar.h"

// Canonical LR(1) Item: a production with a dot marking the parsing position
// and a lookahead terminal (or "$" representing the end of input).
// Based on Aho et al. (Dragon Book), Section 4.7.
// Example: [ A -> alpha . beta , a ]
struct Item {
    int prodId;            // Index of the production in Grammar::getProductions()
    int dot;               // Position of the dot: 0 (before 1st symbol) up to body.size() (at the end)
    std::string lookahead; // Lookahead symbol (terminal or "$")

    Item();
    Item(int p, int d, std::string la = "$");

    bool operator<(const Item & other) const;
    bool operator==(const Item & other) const;
    bool operator!=(const Item & other) const;

    // Formats item as a human-readable string: "[ A -> alpha • beta , a ]"
    std::string toString(const Grammar & grammar) const;
};

// A set of LR(1) items represents a state in the LR(1) automaton.
using State = std::set<Item>;
using ItemSet = State;

class Closure {
private:
    Grammar & _grammar;

public:
    explicit Closure(Grammar & g);

    // Computes CLOSURE(I) for a set of LR(1) items according to Dragon Book Algorithm 4.53
    State closure(const State & items);

    // Computes GOTO(I, X) according to Dragon Book Algorithm 4.53
    State goTo(const State & items, const std::string & symbol);

    // Checks whether the dot has reached the end of the production body
    // (treats epsilon productions {"&"} as already completed)
    bool isDotAtEnd(const Item & item) const;

    // Returns the symbol immediately after the dot, or empty string if at the end
    std::string getNextSymbol(const Item & item) const;

    // Getter for the grammar
    Grammar & getGrammar() const;

    // Prints all items in a state
    void printState(const State & items, std::ostream & os = std::cout) const;
};
