#pragma once
#include <string>
#include <memory>
#include <iostream>

// Base polimórfica para a AST
struct Node
{
    virtual ~Node() = default;
};

// Literais
struct NumLiteral : Node
{
    double value;
    NumLiteral(double v) : value(v) {}
};

struct StringLiteral : Node
{
    std::string value;
    StringLiteral(std::string v) : value(std::move(v)) {}
};

// Referência a variável
struct VarRef : Node
{
    std::string name;
    VarRef(std::string n) : name(std::move(n)) {}
};

// Operadores binários: left op right
struct BinOp : Node
{
    std::string op;
    std::unique_ptr<Node> left, right;
    // Construtor necessário para o make_unique funcionar
    BinOp(std::string o, std::unique_ptr<Node> l, std::unique_ptr<Node> r)
        : op(std::move(o)), left(std::move(l)), right(std::move(r)) {}
};

// Estruturas de comando
struct PrintStmt : Node
{
    std::unique_ptr<Node> arg;
    PrintStmt(std::unique_ptr<Node> a) : arg(std::move(a)) {}
};

struct DeclStmt : Node
{
    std::string type, name;
    std::unique_ptr<Node> init; // pode ser nulo
    DeclStmt(std::string t, std::string n, std::unique_ptr<Node> i)
        : type(std::move(t)), name(std::move(n)), init(std::move(i)) {}
};

struct AssignStmt : Node
{
    std::string name;
    std::unique_ptr<Node> expr;
    AssignStmt(std::string n, std::unique_ptr<Node> e)
        : name(std::move(n)), expr(std::move(e)) {}
};

// Função auxiliar para debug (uso didático)
void printAST(const std::unique_ptr<Node> &node, int indent = 0);

#include <vector> // Adicione esta linha no topo, se não estiver

struct IfStmt : Node
{
    std::unique_ptr<Node> condition;
    std::unique_ptr<Node> thenBranch;
    std::unique_ptr<Node> elseBranch; // pode ser nulo

    IfStmt(
        std::unique_ptr<Node> c,
        std::unique_ptr<Node> t,
        std::unique_ptr<Node> e = nullptr)
        : condition(std::move(c)),
          thenBranch(std::move(t)),
          elseBranch(std::move(e)) {}
};

struct Program : Node
{
    std::vector<std::unique_ptr<Node>> stmts;
    Program(std::vector<std::unique_ptr<Node>> s) : stmts(std::move(s)) {}
};
