#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include "InputReader.h"
#include "Grammar.h"
#include "Lexer.h"

void runAnalysis(const std::string & filename, const Lexer & lexer, const Grammar & grammar) {
    std::cout << "\n==================================================" << std::endl;
    std::cout << "Análise do arquivo: " << filename << std::endl;
    std::cout << "==================================================" << std::endl;

    std::vector<Token> tokens;
    std::string lexError;

    // 1. Análise Léxica
    if (!lexer.tokenize(filename, tokens, lexError)) {
        std::cout << "[FALHA LÉXICA] " << lexError << std::endl;
        return;
    }

    std::cout << "[LÉXICO] Sucesso! " << tokens.size() << " tokens identificados." << std::endl;

    // 2. Análise Sintática
    std::vector<std::string> stream;
    stream.reserve(tokens.size());
    for (const auto & t : tokens) {
        stream.push_back(t.type);
    }

    auto parseResult = grammar.parse(stream);
    if (parseResult.has_value()) {
        std::cout << "[SINTÁTICO] Código ACEITO pela gramática!" << std::endl;
        std::cout << "[SINTÁTICO] Total de reduções executadas: " << parseResult->size() << std::endl;

        std::cout << "Reduções (ordem bottom-up):" << std::endl;
        for (size_t i = 0; i < parseResult->size(); ++i) {
            int prodId = (*parseResult)[i];
            const auto & prod = grammar.getProductions()[prodId];
            std::cout << "  #" << std::setw(2) << (i + 1) << " | Prod " << std::setw(2) << prodId << ": "
                      << prod.head << " ->";
            for (const auto & s : prod.body) {
                std::cout << " " << s;
            }
            std::cout << std::endl;
        }
    } else {
        std::cout << "[SINTÁTICO] Código REJEITADO (Erro de sintaxe)!" << std::endl;

        auto errorInfo = Lexer::diagnoseSyntaxError(grammar, tokens);
        if (errorInfo.has_value()) {
            std::cout << "Detalhes do erro:" << std::endl;
            std::cout << "  " << errorInfo->message << std::endl;
            if (!errorInfo->expectedTokens.empty()) {
                std::cout << "  Tokens esperados neste ponto: {";
                for (size_t j = 0; j < errorInfo->expectedTokens.size(); ++j) {
                    if (j > 0) std::cout << ", ";
                    std::cout << errorInfo->expectedTokens[j];
                }
                std::cout << "}" << std::endl;
            }
        }
    }
}

int main(int argc, char * argv[]) {
    std::string grammarFile = "Grammar.txt";
    std::string lexFile = "Lex.txt";

    std::vector<std::string> examples;
    if (argc > 1) {
        for (int i = 1; i < argc; ++i) {
            examples.push_back(argv[i]);
        }
    } else {
        examples = {"turing_machine_example.txt", "wrong_machine_example.txt"};
    }

    std::cout << "=== Inicializando Analisador Léxico e Sintático ===" << std::endl;
    std::cout << "Carregando gramática: " << grammarFile << std::endl;

    auto prods = InputReader::readGrammar(grammarFile);
    if (prods.empty()) {
        std::cerr << "Erro: não foi possível carregar produções de " << grammarFile << std::endl;
        return 1;
    }

    Grammar grammar;
    for (const auto & p : prods) {
        grammar.addProduction(p.head, p.body);
    }
    grammar.setInitialSymbol("<base>");

    std::cout << "Construindo tabela SLR..." << std::endl;
    if (!grammar.computeSlrTable()) {
        std::cerr << "Erro: gramática possui conflitos SLR(1)!" << std::endl;
        return 1;
    }
    std::cout << "Tabela SLR construída com sucesso." << std::endl;

    std::cout << "Carregando definições léxicas: " << lexFile << std::endl;
    Lexer lexer;
    if (!lexer.init(lexFile, grammar)) {
        std::cerr << "Erro: falha ao inicializar o analisador léxico com " << lexFile << std::endl;
        return 1;
    }
    std::cout << "Autômato léxico construído e minimizado com sucesso." << std::endl;

    for (const auto & example : examples) {
        runAnalysis(example, lexer, grammar);
    }

    std::cout << "\n=== Fim da Execução ===" << std::endl;
    return 0;
}
