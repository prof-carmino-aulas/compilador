#pragma once
#include <string>
#include <vector>

enum class TokenType {
    INT, FLOAT, DOUBLE, PRINT,
    IDENTIFIER, NUMBER, STRING,
    PLUS, MINUS, STAR, SLASH,
    ASSIGN, SEMICOLON, LPAREN, RPAREN,
    EOF_
};

struct Token {
    TokenType type;
    std::string value;
    int line;
};

class Lexer {
    std::string src;
    size_t pos = 0;
    int line = 1;
public:
    explicit Lexer(std::string source) : src(std::move(source)) {}
    Token nextToken();
private:
    void skipWhitespace();
    std::string readIdentifier();
    std::string readNumber();
    std::string readString();
    bool isKeyword(const std::string& s);
};
