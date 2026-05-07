#pragma once
#include "ast.h"
#include "lexer.h"
#include <vector>
#include <memory>

class Parser
{
    std::vector<Token> tokens;
    size_t pos = 0;

public:
    explicit Parser(std::vector<Token> t) : tokens(std::move(t)) {}
    std::unique_ptr<Node> parseProgram();

private:
    Token current() const { return tokens[pos]; }
    Token peek() const { return pos + 1 < tokens.size() ? tokens[pos + 1] : current(); }
    void advance() { pos++; }
    void expect(TokenType type);
    std::unique_ptr<Node> parseStatementList();
    std::unique_ptr<Node> parseStatement();
    std::unique_ptr<Node> parseDeclaration();
    std::unique_ptr<Node> parseAssignment();
    std::unique_ptr<Node> parsePrintStmt();
    std::unique_ptr<Node> parseIfStmt();
    std::unique_ptr<Node> parseBlock();
    std::unique_ptr<Node> parseBlockOrStatement();
    std::unique_ptr<Node> parsePrintArg();
    std::unique_ptr<Node> parseExpression();
    std::unique_ptr<Node> parseComparison();
    std::unique_ptr<Node> parseAdditive();
    std::unique_ptr<Node> parseTerm();
    std::unique_ptr<Node> parseFactor();
    std::unique_ptr<Node> parseType();
    std::string parseIdentifier();
};
