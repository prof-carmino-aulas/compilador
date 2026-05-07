#include "evaluator.h"
#include <stdexcept>
#include <cmath>
#include <iostream>

void Evaluator::run(const std::unique_ptr<Node>& root) {
    if (!root) return;

    if (auto* prog = dynamic_cast<Program*>(root.get())) {
        for (auto& stmt : prog->stmts) {
            run(stmt); // Executa cada instrução sequencialmente
        }
    } else {
        // Execução de statement único (fallback)
        if (auto* decl = dynamic_cast<DeclStmt*>(root.get())) executeDecl(decl);
        else if (auto* assign = dynamic_cast<AssignStmt*>(root.get())) executeAssign(assign);
        else if (auto* print = dynamic_cast<PrintStmt*>(root.get())) executePrint(print);
        else if (auto* ifStmt = dynamic_cast<IfStmt*>(root.get())) executeIf(ifStmt);
        else std::cerr << "Aviso: Nó não suportado na execução.\n";
    }
}


double Evaluator::eval(const Node* node) {
    if (!node) throw std::runtime_error("AST nulo na avaliação");
    
    if (auto* lit = dynamic_cast<const NumLiteral*>(node)) return lit->value;
    
    if (auto* str = dynamic_cast<const StringLiteral*>(node)) {
        throw std::runtime_error("Erro: String literal não pode ser avaliado como número");
    }
    
    if (auto* ref = dynamic_cast<const VarRef*>(node)) {
        auto it = env.find(ref->name);
        if (it == env.end()) throw std::runtime_error("Variável não declarada: " + ref->name);
        return it->second;
    }
    
    if (auto* bin = dynamic_cast<const BinOp*>(node)) {
        double left = eval(bin->left.get());
        double right = eval(bin->right.get());
        if (bin->op == "+") return left + right;
        if (bin->op == "-") return left - right;
        if (bin->op == "*") return left * right;
        if (bin->op == "<") return left < right ? 1.0 : 0.0;
        if (bin->op == ">") return left > right ? 1.0 : 0.0;
        if (bin->op == "<=") return left <= right ? 1.0 : 0.0;
        if (bin->op == ">=") return left >= right ? 1.0 : 0.0;
        if (bin->op == "==") return std::abs(left - right) < 1e-9 ? 1.0 : 0.0;
        if (bin->op == "!=") return std::abs(left - right) >= 1e-9 ? 1.0 : 0.0;
        if (bin->op == "/") {
            if (std::abs(right) < 1e-9) throw std::runtime_error("Divisão por zero");
            return left / right;
        }
    }
    throw std::runtime_error("Tipo de nó não suportado na avaliação");
}

void Evaluator::executeDecl(const DeclStmt* stmt) {
    double val = stmt->init ? eval(stmt->init.get()) : 0.0;
    env[stmt->name] = val;
    typeEnv[stmt->name] = stmt->type; // Guarda tipo para validação futura
}

void Evaluator::executeAssign(const AssignStmt* stmt) {
    double val = eval(stmt->expr.get());
    if (env.find(stmt->name) == env.end())
        throw std::runtime_error("Atribuição a variável não declarada: " + stmt->name);
    env[stmt->name] = val;
}

void Evaluator::executePrint(const PrintStmt* stmt) {
    try {
        double val = eval(stmt->arg.get());
        std::cout << val << "\n";
    } catch (...) {
        // Se for string literal
        if (auto* str = dynamic_cast<const StringLiteral*>(stmt->arg.get())) {
            std::cout << str->value << "\n";
        } else {
            throw;
        }
    }
}

void Evaluator::executeIf(const IfStmt* stmt) {
    double condition = eval(stmt->condition.get());

    if (std::abs(condition) >= 1e-9) {
        run(stmt->thenBranch);
    } else if (stmt->elseBranch) {
        run(stmt->elseBranch);
    }
}

// Se quiser implementar verificação de tipo depois, descomente aqui:
/*
void Evaluator::checkType(const std::string& var, const std::string& type, int line) {
    // Lógica de validação
}
*/
