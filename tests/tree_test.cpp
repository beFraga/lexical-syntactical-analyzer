#include <iostream>
#include <cassert>
#include "LexicalTree.h"
#include "Automaton.h"

void testBasicTree() {
    LexicalTree tree("a|b");
    auto * root = tree.get_root();
    assert(root != nullptr);
    assert(root->type == NodeT::CAT);
    assert(!root->nullable);
    assert(!root->firstpos.empty());

    Automaton dfa = tree.build_dfa("tok_ab");
    assert(dfa.eval("a") == "tok_ab");
    assert(dfa.eval("b") == "tok_ab");
    assert(dfa.eval("c") == "REJECTED");
    assert(dfa.eval("ab") == "REJECTED");
}

void testConcatAndStar() {
    LexicalTree tree("a b*");
    Automaton dfa = tree.build_dfa("tok_star");

    assert(dfa.eval("a") == "tok_star");
    assert(dfa.eval("ab") == "tok_star");
    assert(dfa.eval("abbb") == "tok_star");
    assert(dfa.eval("b") == "REJECTED");
    assert(dfa.eval("") == "REJECTED");
}

void testGroupsAndPlus() {
    LexicalTree tree("[0-9]+");
    Automaton dfa = tree.build_dfa("num");

    assert(dfa.eval("0") == "num");
    assert(dfa.eval("123") == "num");
    assert(dfa.eval("999") == "num");
    assert(dfa.eval("") == "REJECTED");
    assert(dfa.eval("12a") == "REJECTED");
}

void testOptional() {
    LexicalTree tree("a b?");
    Automaton dfa = tree.build_dfa("tok_opt");

    assert(dfa.eval("a") == "tok_opt");
    assert(dfa.eval("ab") == "tok_opt");
    assert(dfa.eval("abb") == "REJECTED");
}

int main() {
    testBasicTree();
    testConcatAndStar();
    testGroupsAndPlus();
    testOptional();
    std::cout << "All tree tests passed!" << std::endl;
    return 0;
}
