#pragma once
#include <string>
#include <vector>
#include <set>
#include <map>
#include <optional>
#include "Automaton.h"
#include "Grammar.h"

struct Token {
    std::string type;   // Terminal symbol expected by grammar (e.g. "id", "state", "\":\"")
    std::string lexeme; // Literal string from source file (e.g. "q0", "state", ":")
    int line;           // 1-based line number
    int col;            // 1-based column number
};

struct ParseErrorInfo {
    int tokenIndex;
    Token token;
    std::vector<std::string> expectedTokens;
    std::string message;
};

class Lexer {
private:
    Automaton _dfa;
    const Grammar * _grammar;
    std::map<std::string, std::string> _punctuationToTerminal;
    std::set<std::string> _keywords;
    std::set<std::string> _regexTags;

public:
    Lexer();

    bool init(const std::string & lexFile, const Grammar & grammar);

    bool tokenize(const std::string & sourceFile,
                  std::vector<Token> & tokens,
                  std::string & errorMsg) const;

    bool tokenizeString(const std::string & input,
                        std::vector<Token> & tokens,
                        std::string & errorMsg) const;

    const Automaton & getDfa() const;
    const std::set<std::string> & getKeywords() const;
    const std::map<std::string, std::string> & getPunctuationMap() const;

    static std::optional<ParseErrorInfo> diagnoseSyntaxError(
        const Grammar & grammar,
        const std::vector<Token> & tokens);
};
