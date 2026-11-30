#include "Lexer.h"
#include "InputReader.h"
#include "LexicalTree.h"
#include <fstream>
#include <cctype>
#include <algorithm>
#include <iostream>

Lexer::Lexer() : _grammar(nullptr) {}

bool Lexer::init(const std::string & lexFile, const Grammar & grammar) {
    _grammar = &grammar;
    _punctuationToTerminal.clear();
    _keywords.clear();
    _regexTags.clear();

    auto regexDefs = InputReader::readRegexDefinitions(lexFile);
    if (regexDefs.empty()) {
        std::cerr << "Error: no regular definitions found in " << lexFile << std::endl;
        return false;
    }

    std::vector<Automaton> auts;
    for (const auto & [tag, exp] : regexDefs) {
        _regexTags.insert(tag);
        LexicalTree tree(exp);
        auts.push_back(tree.build_dfa(tag));
    }

    Automaton united = Automaton::unite(auts);
    Automaton det = Automaton::determinize(united);
    _dfa = Automaton::minimize(det);

    for (const std::string & term : _grammar->getTerminals()) {
        if (term.size() >= 2 && term.front() == '"' && term.back() == '"') {
            std::string lit = term.substr(1, term.size() - 2);
            _punctuationToTerminal[lit] = term;
        } else if (term.size() >= 2 && term.front() == '\'' && term.back() == '\'') {
            std::string lit = term.substr(1, term.size() - 2);
            _punctuationToTerminal[lit] = term;
        } else {
            bool allWordChars = true;
            for (char c : term) {
                if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_') {
                    allWordChars = false;
                    break;
                }
            }
            if (allWordChars) {
                if (_regexTags.find(term) == _regexTags.end()) {
                    _keywords.insert(term);
                }
            } else {
                _punctuationToTerminal[term] = term;
            }
        }
    }

    return true;
}

bool Lexer::tokenize(const std::string & sourceFile,
                     std::vector<Token> & tokens,
                     std::string & errorMsg) const {
    std::ifstream file(sourceFile);
    if (!file.is_open()) {
        errorMsg = "Cannot open source file: " + sourceFile;
        return false;
    }

    tokens.clear();
    std::string line;
    int lineNum = 0;

    while (std::getline(file, line)) {
        lineNum++;
        size_t i = 0;

        while (i < line.size()) {
            if (std::isspace(static_cast<unsigned char>(line[i]))) {
                i++;
                continue;
            }

            // 1. Try matching punctuation/literal terminals (longest match first)
            bool matchedPunct = false;
            for (int len = 4; len >= 1; --len) {
                if (i + len <= line.size()) {
                    std::string sub = line.substr(i, len);
                    auto it = _punctuationToTerminal.find(sub);
                    if (it != _punctuationToTerminal.end()) {
                        tokens.push_back({it->second, sub, lineNum, static_cast<int>(i + 1)});
                        i += len;
                        matchedPunct = true;
                        break;
                    }
                }
            }
            if (matchedPunct) continue;

            // 2. Try matching words (keywords or regex patterns like id)
            if (std::isalpha(static_cast<unsigned char>(line[i])) ||
                std::isdigit(static_cast<unsigned char>(line[i])) ||
                line[i] == '_') {
                size_t start = i;
                while (i < line.size() &&
                       (std::isalnum(static_cast<unsigned char>(line[i])) || line[i] == '_')) {
                    i++;
                }
                std::string word = line.substr(start, i - start);

                if (_keywords.find(word) != _keywords.end()) {
                    tokens.push_back({word, word, lineNum, static_cast<int>(start + 1)});
                } else {
                    std::string match = _dfa.eval(word);
                    if (match == "REJECTED") {
                        errorMsg = "Lexical error at line " + std::to_string(lineNum) +
                                   ", col " + std::to_string(start + 1) +
                                   ": unrecognized token '" + word + "'";
                        return false;
                    }
                    tokens.push_back({match, word, lineNum, static_cast<int>(start + 1)});
                }
                continue;
            }

            // 3. Unrecognized character
            errorMsg = "Lexical error at line " + std::to_string(lineNum) +
                       ", col " + std::to_string(i + 1) +
                       ": unexpected character '" + std::string(1, line[i]) + "'";
            return false;
        }
    }

    return true;
}

const Automaton & Lexer::getDfa() const {
    return _dfa;
}

const std::set<std::string> & Lexer::getKeywords() const {
    return _keywords;
}

const std::map<std::string, std::string> & Lexer::getPunctuationMap() const {
    return _punctuationToTerminal;
}

std::optional<ParseErrorInfo> Lexer::diagnoseSyntaxError(
    const Grammar & grammar,
    const std::vector<Token> & tokens) {

    std::vector<int> stack{0};
    const SlrTable & table = grammar.getSlrTable();
    const std::string stackBottom = grammar.getStackBottom();

    size_t i = 0;
    while (true) {
        std::string currentSym = (i < tokens.size()) ? tokens[i].type : stackBottom;
        Action act = table.getTransition(stack.back(), currentSym);

        if (act.type == ActionType::Shift) {
            stack.push_back(act.dest);
            i++;
        } else if (act.type == ActionType::Reduce) {
            const Production & p = grammar.getProductions()[act.dest];
            size_t n = (p.body == std::vector<std::string>{Grammar::getEpsilon()}) ? 0 : p.body.size();
            stack.resize(stack.size() - n);
            stack.push_back(table.getTransition(stack.back(), p.head).dest);
        } else if (act.type == ActionType::Accept) {
            return std::nullopt; // No error!
        } else {
            // ActionType::Error
            ParseErrorInfo info;
            info.tokenIndex = static_cast<int>(i);
            if (i < tokens.size()) {
                info.token = tokens[i];
            } else {
                info.token = {stackBottom, stackBottom, -1, -1};
            }

            // Find what terminals would be valid in state stack.back()
            for (const std::string & term : grammar.getTerminals()) {
                Action cand = table.getTransition(stack.back(), term);
                if (cand.type == ActionType::Shift || cand.type == ActionType::Reduce) {
                    info.expectedTokens.push_back(term);
                }
            }
            Action cand = table.getTransition(stack.back(), stackBottom);
            if (cand.type == ActionType::Accept || cand.type == ActionType::Reduce) {
                info.expectedTokens.push_back(stackBottom);
            }

            if (i < tokens.size()) {
                info.message = "Syntax error at line " + std::to_string(tokens[i].line) +
                               ", col " + std::to_string(tokens[i].col) +
                               ": unexpected token '" + tokens[i].lexeme + "'";
            } else {
                info.message = "Syntax error at end of file: unexpected EOF";
            }

            return info;
        }
    }
}
