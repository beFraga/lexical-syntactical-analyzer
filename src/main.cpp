#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include "InputReader.h"
#include "Grammar.h"
#include "Lexer.h"

void printSlrTable(const Grammar & grammar) {
    const SlrTable & table = grammar.getSlrTable();
    const auto & allTransitions = table.getTransitions();

    std::cout << "\n==========================================================================================" << std::endl;
    std::cout << "                                  TABELA SLR(1)" << std::endl;
    std::cout << "==========================================================================================" << std::endl;
    std::cout << std::left << std::setw(8) << "Estado"
              << "| " << std::setw(45) << "Ações (Terminais)"
              << "| Goto (Não-Terminais)" << std::endl;
    std::cout << std::string(8, '-') << "+-" << std::string(44, '-') << "+-" << std::string(35, '-') << std::endl;

    for (const auto & [stateId, transMap] : allTransitions) {
        std::vector<std::string> actions;
        for (const auto & term : grammar.getTerminals()) {
            auto it = transMap.find(term);
            if (it != transMap.end()) {
                const Action & act = it->second;
                if (act.type == ActionType::Shift) {
                    actions.push_back(term + ": s" + std::to_string(act.dest));
                } else if (act.type == ActionType::Reduce) {
                    actions.push_back(term + ": r" + std::to_string(act.dest));
                }
            }
        }
        auto itDollar = transMap.find(grammar.getStackBottom());
        if (itDollar != transMap.end()) {
            const Action & act = itDollar->second;
            if (act.type == ActionType::Accept) {
                actions.push_back("$: acc");
            } else if (act.type == ActionType::Reduce) {
                actions.push_back("$: r" + std::to_string(act.dest));
            }
        }

        std::vector<std::string> gotos;
        for (const auto & nt : grammar.getNonTerminals()) {
            auto it = transMap.find(nt);
            if (it != transMap.end()) {
                const Action & act = it->second;
                if (act.type == ActionType::Goto) {
                    gotos.push_back(nt + ": " + std::to_string(act.dest));
                }
            }
        }

        std::string actStr = "";
        for (size_t i = 0; i < actions.size(); ++i) {
            if (i > 0) actStr += ", ";
            actStr += actions[i];
        }

        std::string gotoStr = "";
        for (size_t i = 0; i < gotos.size(); ++i) {
            if (i > 0) gotoStr += ", ";
            gotoStr += gotos[i];
        }

        std::cout << std::left << std::setw(8) << stateId
                  << "| " << std::setw(45) << (actStr.empty() ? "-" : actStr)
                  << "| " << (gotoStr.empty() ? "-" : gotoStr) << std::endl;
    }
    std::cout << "==========================================================================================\n" << std::endl;
}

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
	std::string dir;
	std::cin >> dir;
    std::string grammarFile = dir + "/Grammar.txt";
    std::string lexFile = dir + "/Lex.txt";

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
    printSlrTable(grammar);

    std::cout << "Carregando definições léxicas: " << lexFile << std::endl;
    Lexer lexer;
    if (!lexer.init(lexFile, grammar)) {
        std::cerr << "Erro: falha ao inicializar o analisador léxico com " << lexFile << std::endl;
        return 1;
    }
    std::cout << "Autômato léxico construído e minimizado com sucesso." << std::endl;

    for (const auto & example : examples) {
        runAnalysis(dir +'/'+ example, lexer, grammar);
    }

    std::cout << "\n=== Fim da Execução ===" << std::endl;
    return 0;
}
