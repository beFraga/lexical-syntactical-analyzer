#include "Closure.h"
#include <iomanip>

Item::Item() : prodId(-1), dot(0), lookahead("$") {}

Item::Item(int p, int d, std::string la)
    : prodId(p), dot(d), lookahead(std::move(la)) {}

bool Item::operator<(const Item & other) const {
    return std::tie(prodId, dot, lookahead) < std::tie(other.prodId, other.dot, other.lookahead);
}

bool Item::operator==(const Item & other) const {
    return prodId == other.prodId && dot == other.dot && lookahead == other.lookahead;
}

bool Item::operator!=(const Item & other) const {
    return !(*this == other);
}

std::string Item::toString(const Grammar & grammar) const {
    const auto & prods = grammar.getProductions();
    if (prodId < 0 || static_cast<size_t>(prodId) >= prods.size()) {
        return "[ invalid item ]";
    }

    const auto & p = prods[prodId];
    std::string s = "[ " + p.head + " ->";

    if (p.body.empty() || (p.body.size() == 1 && p.body[0] == Grammar::getEpsilon())) {
        s += " •";
    } else {
        for (size_t i = 0; i < p.body.size(); ++i) {
            if (static_cast<int>(i) == dot) {
                s += " •";
            }
            s += " " + p.body[i];
        }
        if (dot >= static_cast<int>(p.body.size())) {
            s += " •";
        }
    }

    s += " , " + lookahead + " ]";
    return s;
}

Closure::Closure(Grammar & g) : _grammar(g) {
    _grammar.computeFirst();
}

bool Closure::isDotAtEnd(const Item & item) const {
    const auto & prods = _grammar.getProductions();
    if (item.prodId < 0 || static_cast<size_t>(item.prodId) >= prods.size()) {
        return true;
    }

    const auto & body = prods[item.prodId].body;
    if (body.empty()) {
        return true;
    }
    // Epsilon production (e.g. A -> &) is already at its end
    if (body.size() == 1 && body[0] == Grammar::getEpsilon()) {
        return true;
    }

    return static_cast<size_t>(item.dot) >= body.size();
}

std::string Closure::getNextSymbol(const Item & item) const {
    if (isDotAtEnd(item)) {
        return "";
    }
    return _grammar.getProductions()[item.prodId].body[item.dot];
}

State Closure::closure(const State & items) {
    // Implements CLOSURE(I) for LR(1) items (Dragon Book, Algorithm 4.53 / Figure 4.38)
    State result = items;
    bool changed;
    const auto & prods = _grammar.getProductions();

    do {
        changed = false;
        State current = result;

        for (const Item & item : current) {
            if (isDotAtEnd(item)) continue;

            const Production & p = prods[item.prodId];
            const std::string & B = p.body[item.dot];

            // Only expand non-terminals
            if (!_grammar.isNonTerminal(B)) continue;

            // beta is the sequence of symbols following B in the production body: A -> alpha . B beta
            std::vector<std::string> beta;
            for (size_t k = item.dot + 1; k < p.body.size(); ++k) {
                if (p.body[k] != Grammar::getEpsilon()) {
                    beta.push_back(p.body[k]);
                }
            }

            // beta a: sequence beta followed by lookahead 'a'
            std::vector<std::string> betaA = beta;
            betaA.push_back(item.lookahead);

            // Compute FIRST(beta a)
            std::set<std::string> lookaheads = _grammar.getFirst(betaA);
            lookaheads.erase(Grammar::getEpsilon());

            // For each production B -> gamma in G'
            for (size_t j = 0; j < prods.size(); ++j) {
                if (prods[j].head == B) {
                    // For each terminal b in FIRST(beta a)
                    for (const std::string & b : lookaheads) {
                        Item newItem(static_cast<int>(j), 0, b);
                        if (result.insert(newItem).second) {
                            changed = true;
                        }
                    }
                }
            }
        }
    } while (changed);

    return result;
}

State Closure::goTo(const State & items, const std::string & symbol) {
    // Implements GOTO(I, X) for LR(1) items (Dragon Book, Algorithm 4.53 / Figure 4.38)
    State j;
    const auto & prods = _grammar.getProductions();

    for (const Item & item : items) {
        if (isDotAtEnd(item)) continue;

        const Production & p = prods[item.prodId];
        if (p.body[item.dot] == symbol) {
            // Shift the dot past the symbol X
            j.insert(Item(item.prodId, item.dot + 1, item.lookahead));
        }
    }

    return closure(j);
}

Grammar & Closure::getGrammar() const {
    return _grammar;
}

void Closure::printState(const State & items, std::ostream & os) const {
    for (const Item & item : items) {
        os << "  " << item.toString(_grammar) << "\n";
    }
}
