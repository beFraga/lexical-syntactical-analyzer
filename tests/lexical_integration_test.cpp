#include <iostream>
#include <cassert>
#include <vector>
#include <string>
#include "InputReader.h"
#include "LexicalTree.h"
#include "Automaton.h"

void testFullLexicalPipeline() {
    auto exprs = InputReader::readRegexDefinitions("input.txt");
    auto test = InputReader::readLines("testcase.txt");

    assert(!exprs.empty());
    assert(!test.empty());

    std::vector<Automaton> auts;
    for (const auto & [id, exp] : exprs) {
        LexicalTree tree(exp);
        auts.push_back(tree.build_dfa(id));
    }

    Automaton united = Automaton::unite(auts);
    Automaton det = Automaton::determinize(united);
    Automaton min = Automaton::minimize(det);

    assert(min.getStates().size() <= det.getStates().size());

    for (const auto & line : test) {
        string detRes = det.eval(line);
        string minRes = min.eval(line);
        assert(detRes == minRes);
        assert(detRes != "REJECTED");
    }

    assert(min.eval("a1") == "id");
    assert(min.eval("0") == "num");
    assert(min.eval("teste2") == "id");
    assert(min.eval("21") == "num");
    assert(min.eval("alpha123") == "id");
    assert(min.eval("3444") == "num");
    assert(min.eval("a43teste") == "id");
    assert(min.eval("!@#") == "REJECTED");
}

int main() {
    testFullLexicalPipeline();
    std::cout << "All lexical integration tests passed!" << std::endl;
    return 0;
}
