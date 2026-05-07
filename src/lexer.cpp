#include "lexer.h"
#include <cctype>
#include <stdexcept>

bool Lexer::isKeyword(const std::string &s)
{
    if (s == "int")
        return true;
    if (s == "float")
        return true;
    if (s == "double")
        return true;
    if (s == "print")
        return true;
    if (s == "if")
        return true;
    if (s == "else")
        return true;
    return false;
}

Token Lexer::nextToken()
{
    skipWhitespace();
    if (pos >= src.size())
        return {TokenType::EOF_, "", line};

    char c = src[pos];
    Token tok;
    tok.line = line;

    if (std::isalpha(c) || c == '_')
    {
        tok.value = readIdentifier();
        if (tok.value == "int")
            tok.type = TokenType::INT;
        else if (tok.value == "float")
            tok.type = TokenType::FLOAT;
        else if (tok.value == "double")
            tok.type = TokenType::DOUBLE;
        else if (tok.value == "print")
            tok.type = TokenType::PRINT;
        else if (tok.value == "if")
            tok.type = TokenType::IF;
        else if (tok.value == "else")
            tok.type = TokenType::ELSE;
        else
            tok.type = TokenType::IDENTIFIER;
    }
    else if (std::isdigit(c))
    {
        tok.value = readNumber();
        tok.type = TokenType::NUMBER;
    }
    else if (c == '"')
    {
        tok.value = readString();
        tok.type = TokenType::STRING;
    }
    else
    {
        switch (c)
        {
        case '+':
            tok.type = TokenType::PLUS;
            break;
        case '-':
            tok.type = TokenType::MINUS;
            break;
        case '*':
            tok.type = TokenType::STAR;
            break;
        case '/':
            tok.type = TokenType::SLASH;
            break;
        case '=':
            if (pos + 1 < src.size() && src[pos + 1] == '=')
            {
                tok.type = TokenType::EQ;
                tok.value = "==";
                pos += 2;
                return tok;
            }
            tok.type = TokenType::ASSIGN;
            break;

        case '!':
            if (pos + 1 < src.size() && src[pos + 1] == '=')
            {
                tok.type = TokenType::NE;
                tok.value = "!=";
                pos += 2;
                return tok;
            }
            throw std::runtime_error("Caractere inválido na linha " + std::to_string(line));

        case '<':
            if (pos + 1 < src.size() && src[pos + 1] == '=')
            {
                tok.type = TokenType::LE;
                tok.value = "<=";
                pos += 2;
                return tok;
            }
            tok.type = TokenType::LT;
            break;

        case '>':
            if (pos + 1 < src.size() && src[pos + 1] == '=')
            {
                tok.type = TokenType::GE;
                tok.value = ">=";
                pos += 2;
                return tok;
            }
            tok.type = TokenType::GT;
            break;

        case ';':
            tok.type = TokenType::SEMICOLON;
            break;
        case '(':
            tok.type = TokenType::LPAREN;
            break;
        case ')':
            tok.type = TokenType::RPAREN;
            break;
        case '{':
            tok.type = TokenType::LBRACE;
            break;
        case '}':
            tok.type = TokenType::RBRACE;
            break;
        default:
            throw std::runtime_error("Caractere inválido na linha " + std::to_string(line));
        }
        tok.value = std::string(1, c);
        pos++;
    }
    return tok;
}

void Lexer::skipWhitespace()
{
    while (pos < src.size() && std::isspace(src[pos]))
    {
        if (src[pos] == '\n')
            line++;
        pos++;
    }
}

std::string Lexer::readIdentifier()
{
    size_t start = pos;
    while (pos < src.size() && (std::isalnum(src[pos]) || src[pos] == '_'))
        pos++;
    return src.substr(start, pos - start);
}

std::string Lexer::readNumber()
{
    size_t start = pos;
    bool hasDot = false;
    while (pos < src.size() && (std::isdigit(src[pos]) || (!hasDot && src[pos] == '.')))
    {
        if (src[pos] == '.')
            hasDot = true;
        pos++;
    }
    return src.substr(start, pos - start);
}

std::string Lexer::readString()
{
    pos++; // abre "
    size_t start = pos;
    while (pos < src.size() && src[pos] != '"')
        pos++;
    std::string s = src.substr(start, pos - start);
    pos++; // fecha "
    return s;
}
