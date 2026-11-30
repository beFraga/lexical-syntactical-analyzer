#include "Closure.h"
#include <iomanip>

Item::Item() : prodId(-1), dot(0) {}

Item::Item(int p, int d) : prodId(p), dot(d) {}

bool Item::operator<(const Item & other) const {
    return std::tie(prodId, dot) < std::tie(other.prodId, other.dot);
}

bool Item::operator==(const Item & other) const {
    return prodId == other.prodId && dot == other.dot;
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

    s += " ]";
    return s;
}

Closure::Closure(Grammar & g) : _grammar(g) {}

bool Closure::isDotAtEnd(const Item & item) const {
    const auto & prods = _grammar.getProductions();
    if (item.prodId < 0 || static_cast<size_t>(item.prodId) >= prods.size()) {
        return true;
    }

    const auto & body = prods[item.prodId].body;
    if (body.empty()) {
        return true;
    }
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

            if (!_grammar.isNonTerminal(B)) continue;

            for (size_t j = 0; j < prods.size(); ++j) {
                if (prods[j].head == B) {
                    Item newItem(static_cast<int>(j), 0);
                    if (result.insert(newItem).second) {
                        changed = true;
                    }
                }
            }
        }
    } while (changed);

    return result;
}

State Closure::goTo(const State & items, const std::string & symbol) {
    State j;
    const auto & prods = _grammar.getProductions();

    for (const Item & item : items) {
        if (isDotAtEnd(item)) continue;

        const Production & p = prods[item.prodId];
        if (p.body[item.dot] == symbol) {
            j.insert(Item(item.prodId, item.dot + 1));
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
