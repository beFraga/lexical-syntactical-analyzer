#include "Closure.h"
using namespace std;


Closure::Closure(Grammar & g) : _grammar(g) {}

State Closure::closure(const State & items) {
    // Recebe um conjunto de itens e devolve esse
    // conjunto mais os itens que o ponto "puxa"
    State result = items;
    bool changed;
    const vector<Production> & prods = _grammar.getProductions();
    do {
        changed = false;
        State resultCopy = result;

        for (const Item & item : resultCopy) {
            const Production & p = prods[item.prodId];

            // Ponto tá no fim do corpo, então não há símbolo depois dele
            if ((size_t)item.dot >= p.body.size()) continue;

            // B é símbolo logo depois do ponto
            const string & B = p.body[item.dot];
            if (!_grammar.isNonTerminal(B)) continue;

            // Para cada produção de B, insere o item com o ponto no começo
            for (size_t j = 0; j < prods.size(); j++) {
                if (prods[j].head == B) {
                    if (result.insert(Item{(int)j, 0}).second) changed = true;
                }
            }
        }
    } while (changed);

    return result;
}