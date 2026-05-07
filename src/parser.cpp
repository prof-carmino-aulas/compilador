#include "parser.h"
#include <stdexcept>

void Parser::expect(TokenType type) {
    if (current().type != type) {
        std::string expected;
        switch(type) {
            case TokenType::LPAREN:   expected = "'('"; break;
            case TokenType::RPAREN:   expected = "')'"; break;
            case TokenType::SEMICOLON: expected = "';'"; break;
            case TokenType::PRINT:    expected = "'print'"; break;
            case TokenType::INT:      expected = "'int'"; break;
            case TokenType::FLOAT:    expected = "'float'"; break;
            case TokenType::DOUBLE:   expected = "'double'"; break;
            default:                  expected = std::to_string((int)type);
        }
        throw std::runtime_error("Erro de sintaxe na linha " + std::to_string(current().line) + 
                                 ": Esperado " + expected + 
                                 " mas encontrou '" + current().value + "'");
    }
    advance();
}


std::unique_ptr<Node> Parser::parseProgram() {
    std::vector<std::unique_ptr<Node>> stmts;
    // Percorre todos os statements até o EOF
    while (current().type != TokenType::EOF_) {
        stmts.push_back(parseStatement());
    }
    return std::make_unique<Program>(std::move(stmts));
}


std::unique_ptr<Node> Parser::parseStatementList() {
    // Retorna o primeiro statement. 
    // Em um compilador real, criaria um nó "Block" ou "Program" que guarda uma lista.
    return parseStatement();
}

std::unique_ptr<Node> Parser::parseStatement() {
    if (current().type == TokenType::INT || current().type == TokenType::FLOAT || current().type == TokenType::DOUBLE)
        return parseDeclaration();
    if (current().type == TokenType::IDENTIFIER)
        return parseAssignment();
    if (current().type == TokenType::PRINT)
        return parsePrintStmt();
    throw std::runtime_error("Instrução inválida na linha " + std::to_string(current().line));
}

std::unique_ptr<Node> Parser::parseDeclaration() {
    std::string typeStr = "";
    
    // Lê o tipo
    if (current().type == TokenType::INT) { typeStr = "int"; advance(); }
    else if (current().type == TokenType::FLOAT) { typeStr = "float"; advance(); }
    else if (current().type == TokenType::DOUBLE) { typeStr = "double"; advance(); }
    else throw std::runtime_error("Tipo inválido na linha " + std::to_string(current().line));

    auto name = parseIdentifier();
    
    std::unique_ptr<Node> init = nullptr;
    
    // Verifica se tem inicialização opcional
    if (current().type == TokenType::ASSIGN) {
        advance();
        init = parseExpression();
    }
    
    expect(TokenType::SEMICOLON);
    
    // Usa o construtor da DeclStmt definido em ast.h
    return std::make_unique<DeclStmt>(typeStr, name, std::move(init));
}

std::unique_ptr<Node> Parser::parseAssignment() {
    auto name = parseIdentifier();
    expect(TokenType::ASSIGN);
    auto expr = parseExpression();
    expect(TokenType::SEMICOLON);
    
    return std::make_unique<AssignStmt>(name, std::move(expr));
}

std::unique_ptr<Node> Parser::parsePrintStmt() {
    expect(TokenType::PRINT);
    expect(TokenType::LPAREN);
    auto arg = parsePrintArg();
    expect(TokenType::RPAREN);
    expect(TokenType::SEMICOLON);
    
    return std::make_unique<PrintStmt>(std::move(arg));
}

std::unique_ptr<Node> Parser::parsePrintArg() {
    if (current().type == TokenType::STRING) {
        auto s = std::make_unique<StringLiteral>(current().value);
        advance();
        return s;
    }
    return parseExpression();
}

std::unique_ptr<Node> Parser::parseExpression() {
    auto left = parseTerm();
    while (current().type == TokenType::PLUS || current().type == TokenType::MINUS) {
        auto op = current().value;
        advance();
        auto right = parseTerm();
        // Usa o construtor de BinOp definido em ast.h
        left = std::make_unique<BinOp>(op, std::move(left), std::move(right));
    }
    return left;
}

std::unique_ptr<Node> Parser::parseTerm() {
    auto left = parseFactor();
    while (current().type == TokenType::STAR || current().type == TokenType::SLASH) {
        auto op = current().value;
        advance();
        auto right = parseFactor();
        // Usa o construtor de BinOp definido em ast.h
        left = std::make_unique<BinOp>(op, std::move(left), std::move(right));
    }
    return left;
}

std::unique_ptr<Node> Parser::parseFactor() {
    if (current().type == TokenType::NUMBER) {
        auto lit = std::make_unique<NumLiteral>(std::stod(current().value));
        advance();
        return lit;
    }
    if (current().type == TokenType::IDENTIFIER) {
        auto ref = std::make_unique<VarRef>(current().value);
        advance();
        return ref;
    }
    if (current().type == TokenType::LPAREN) {
        advance();
        auto expr = parseExpression();
        expect(TokenType::RPAREN);
        return expr;
    }
    throw std::runtime_error("Fator inválido na linha " + std::to_string(current().line));
}

std::string Parser::parseIdentifier() {
    if (current().type != TokenType::IDENTIFIER)
        throw std::runtime_error("Esperado identificador na linha " + std::to_string(current().line));
    auto name = current().value;
    advance();
    return name;
}
