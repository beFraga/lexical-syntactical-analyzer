#include "Grammar.h"
#include "CanonicalCollection.h"

Grammar::Grammar(){}

void Grammar::addProduction(const string & head, const vector<string> & body) {
    _nonTerminals.emplace(head);
    for (const string & b : body) {
        if (b == _EPSILON) continue;
        if (b.size() > 2 && b.front() == '<' && b.back() == '>') {
            _nonTerminals.emplace(b);
        } else {
            _terminals.emplace(b);
        }
    }
    Production p{head, body};
    _productions.emplace_back(p);
}

void Grammar::setInitialSymbol(const string & i) {
    _nonTerminals.emplace(i);
    _initialSymbol = i;
}

bool Grammar::isTerminal(const string & s) {
    if (s == _stackBottom) return true;
    if (_terminals.find(s) != _terminals.end()) {
        return true;
    }
    return false;
}

bool Grammar::isNonTerminal(const string & s) {
    if (_nonTerminals.find(s) != _nonTerminals.end()) {
        return true;
    }
    return false;
}

const vector<Production> & Grammar::getProductions() {
    return _productions;
}

const vector<Production> & Grammar::getProductions() const {
    return _productions;
}

string Grammar::augment() {
    if (_initialSymbol.empty()) return "";

    // Check if grammar is already augmented:
    // The initial symbol has exactly 1 production, LHS is initial symbol, RHS has 1 symbol,
    // and initial symbol never appears in the RHS of any production.
    int countInitialHead = 0;
    bool appearsInBody = false;
    for (const auto & p : _productions) {
        if (p.head == _initialSymbol) countInitialHead++;
        for (const auto & sym : p.body) {
            if (sym == _initialSymbol) appearsInBody = true;
        }
    }
    if (countInitialHead == 1 && !appearsInBody) {
        return _initialSymbol;
    }

    // Create augmented symbol name: e.g. <S> -> <S'>, or S -> S'
    string augmentedSymbol;
    if (_initialSymbol.size() >= 2 && _initialSymbol.front() == '<' && _initialSymbol.back() == '>') {
        augmentedSymbol = _initialSymbol.substr(0, _initialSymbol.size() - 1) + "'>";
    } else {
        augmentedSymbol = _initialSymbol + "'";
    }

    _nonTerminals.insert(augmentedSymbol);
    Production p{augmentedSymbol, {_initialSymbol}};
    _productions.insert(_productions.begin(), p);
    _initialSymbol = augmentedSymbol;

    computeFirst();
    computeFollow();

    return _initialSymbol;
}

const string & Grammar::getInitialSymbol() const {
    return _initialSymbol;
}

const set<string> & Grammar::getTerminals() const {
    return _terminals;
}

const set<string> & Grammar::getNonTerminals() const {
    return _nonTerminals;
}

const string & Grammar::getStackBottom() const {
    return _stackBottom;
}

const string & Grammar::getEpsilon() {
    return _EPSILON;
}

void Grammar::computeFirst() {
    // Preenche todos os firsts em _firsts.
    // Para cada produção A -> corpo, calcula o first do corpo e acrescenta
    // ao First de A (a cabeça). Se algo novo entrou, faz mais uma volta.
    bool changed = false;
    do {
        changed = false;
        for (const Production & p : _productions) {
            set<string> novo = getFirst(p.body);
            for (const string & s : novo) {
                if (_firsts[p.head].insert(s).second) changed = true;
            }
        }
    } while (changed);
}
void Grammar::computeFollow() {
    // Adiciona fundo de pilha como follow do símbolo inicial
    _follows[_initialSymbol].insert(_stackBottom);

    bool changed;
    do {
        changed = false;
        for (Production p : _productions) {
            // Para cada B do corpo, calcula o follow
            for (size_t i = 0; i < p.body.size(); i++) {
                const string & B = p.body[i];
                if (_nonTerminals.count(B) == 0) continue;

                // Símbolos que vêm depois de B
                vector<string> beta(p.body.begin() + i + 1, p.body.end());

                // Se beta é vazio, first(beta) = {&}
                set<string> fb = getFirst(beta);

                // first(beta), sem o "&", entra no follow de B
                for (const string & s : fb) {
                    if (s != "&") {
                        if (_follows[B].insert(s).second) changed = true;
                    }   
                }
                if (fb.count("&")) {
                    // Se beta tem "&"", então o follow de A (cabeça) entra no de B
                    for (const string & fwh : _follows[p.head]) {
                        if (_follows[B].insert(fwh).second) changed = true;
                    }
                }
            }
        }
    } while (changed);
    
    return;
}

bool Grammar::computeSlrTable(bool autoAugment) {
    _slrTable.clear();
    CanonicalCollection collection(*this, autoAugment);
    computeFirst();
    computeFollow();
    const vector<State> &colStates = collection.getStates();
    const Closure closure = collection.getClosure();
    for (const State &state : colStates) {
        int stateId = collection.getStateIndex(state);
        for (const Item &item : state) {
            const Production &prod = _productions[item.prodId];
            if (!closure.isDotAtEnd(item)) {
                Action action;
                const string &s = closure.getNextSymbol(item);
                if (isTerminal(s))
                    action.type = ActionType::Shift;
                else
                    action.type = ActionType::Goto;
                action.dest = collection.getTransition(stateId, s);
                if (!_slrTable.addTransition(stateId, s, action)) {
                    cerr << "Erro: conflito gerado ao analisar o item " << item.toString(*this) << ", gramatica nao SLR!!" << endl;
                    _slrTable.clear();
                    return false;
                }
            } else {
                if (prod.head == getInitialSymbol()) {
                    if (!_slrTable.addTransition(stateId, _stackBottom, Action{ActionType::Accept})) {
                        cerr << "Erro: conflito gerado ao analisar o item " << item.toString(*this) << ", gramatica nao SLR!!" << endl;
                        _slrTable.clear();
                        return false;
                    }
                } else {
                    Action action{ActionType::Reduce, item.prodId};
                    for (const string &fol: getFollow(prod.head)) {
                        if (!_slrTable.addTransition(stateId, fol, action)) {
                            cerr << "Erro: conflito gerado ao analisar o item " << item.toString(*this) << ", gramatica nao SLR!!" << endl;
                            _slrTable.clear();
                            return false;
                        }
                    }
                }
            }
        }
    }
    return true;
}

optional<vector<int>> Grammar::parse(vector<string> w) const {
    w.push_back(_stackBottom);
    vector<int> stack{0}, reductions;
    size_t i = 0;
    while (true) {
        Action act = _slrTable.getTransition(stack.back(), w[i]);
        if (act.type == ActionType::Shift) {
            stack.push_back(act.dest);
            i++;
        } else if (act.type == ActionType::Reduce) {
            const Production & p = _productions[act.dest];
            size_t n = p.body == vector<string>{_EPSILON} ? 0 : p.body.size(); // |β|; ε não desempilha nada
            stack.resize(stack.size() - n);
            stack.push_back(_slrTable.getTransition(stack.back(), p.head).dest); // GOTO[t, A]
            reductions.push_back(act.dest);
        } else if (act.type == ActionType::Accept) {
            return reductions;
        } else {
            return nullopt;       
        }
    }
}

set<string> Grammar::getFirst(const string & A) {
    // Apenas lê os firsts, não calcula nada.
    if (_terminals.count(A) > 0 || A == _EPSILON || A == _stackBottom || _nonTerminals.count(A) == 0) return {A};
    return _firsts[A];
}
set<string> Grammar::getFirst(const vector<string> & symbols) {
    // Retorna o first de uma sequência de símbolos
    // Basicamente junta o first de cada um, em ordem, e para no primeiro sem '&'.
    set<string> result;
    bool todosTemEpsilon = true;
    for (const string & x : symbols) {
        set<string> fx;
        fx = getFirst(x);
        result.insert(fx.begin(), fx.end());
        result.erase("&");
        
        if (fx.count("&") == 0) {
            todosTemEpsilon = false;
            break;
        }
    }
    if (todosTemEpsilon) {
        result.emplace("&");
    }
    return result;
}
set<string> Grammar::getFollow(const string & A) {
    // Apenas lê os follows, não calcula nada.
    return _follows[A];
}

const Production& Grammar::getProduction(int prodId) {
    return _productions[prodId];
}

const SlrTable& Grammar::getSlrTable() const {
    return _slrTable;
}

void Grammar::print() {
    cout << "Simbolo inicial: " << _initialSymbol << endl << endl;

    cout << "Producoes:" << endl;
    for (size_t i = 0; i < _productions.size(); i++) {
        const Production & p = _productions[i];
        cout << "  (" << i << ") " << p.head << " ::=";
        for (const string & symbol : p.body)
            cout << " " << symbol;
        cout << endl;
    }

    cout << endl << "First:" << endl;
    for (const auto & [symbol, firstSet] : _firsts) {
        cout << "  First(" << symbol << ") = { ";
        for (const string & s : firstSet)
            cout << s << " ";
        cout << "}" << endl;
    }

    cout << endl << "Follow:" << endl;
    for (const auto & [symbol, followSet] : _follows) {
        cout << "  Follow(" << symbol << ") = { ";
        for (const string & s : followSet)
            cout << s << " ";
        cout << "}" << endl;
    }
}
