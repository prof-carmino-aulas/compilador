#pragma once
#include "ast.h"
#include <map>
#include <string>
#include <stdexcept>
#include <iostream>

class Evaluator {
    std::map<std::string, double> env;
    std::map<std::string, std::string> typeEnv; // int, float, double
public:
    void run(const std::unique_ptr<Node>& root);
    double eval(const Node* node);
private:
    void executeDecl(const DeclStmt* stmt);
    void executeAssign(const AssignStmt* stmt);
    void executePrint(const PrintStmt* stmt);
    void executeIf(const IfStmt* stmt);
};
