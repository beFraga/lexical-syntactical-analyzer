#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <optional>
#include "SlrTable.h"

using namespace std;

struct Production {
    string head;
    vector<string> body;
};

class Grammar {
private:
    static inline const string _EPSILON = "&";
    const string _stackBottom = "$";
    
    // Não terminais, Terminais, Simbolo Inicial, Produções
    set<string> _terminals;
    set<string> _nonTerminals;
    string _initialSymbol;
    vector<Production> _productions;
    
    // Firsts e Follows
    map<string, set<string>> _firsts;
    map<string, set<string>> _follows;

    // SLR Table
    SlrTable _slrTable;

public:
    Grammar();

    // Montar a gramática
    void addProduction(const string & head, const vector<string> & body);
    void setInitialSymbol(const string & i);

    // Consultas
    bool isTerminal(const string & s);
    bool isNonTerminal(const string & s);
    const vector<Production> & getProductions();
    const vector<Production> & getProductions() const;

    // Calcular Firsts e Follows
    void computeFirst();
    void computeFollow();

    // Calcula SLR Table
    bool computeSlrTable(bool autoAugment = true);

    // Algoritmo 4.44: ids das produções reduzidas no parse de w, ou nullopt se w ∉ L(G). Requer computeSlrTable().
    optional<vector<int>> parse(vector<string> w) const;

    // Augment the grammar with S' -> S if not already augmented
    string augment();

    // Getters
    const string & getInitialSymbol() const;
    const set<string> & getTerminals() const;
    const set<string> & getNonTerminals() const;
    const string & getStackBottom() const;
    static const string & getEpsilon();
    set<string> getFirst(const string & A);
    set<string> getFirst(const vector<string> & symbols);
    set<string> getFollow(const string & A);
    const Production & getProduction(int prodId);
    const SlrTable & getSlrTable() const;

    void print();
};
