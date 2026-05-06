#ifndef codegen_hpp
#define codegen_hpp
#include "ast.hpp"
#include "object.hpp"
#include <iostream>
#include <stack>
#include <map>
#include <cmath>
#include <unordered_map>
using namespace std;

struct CodeGenVisitor : Visitor {

    void print(string msg) {
        cout<<msg<<endl;
    }
    CodeGenVisitor() {
    }
    void generate(AST* ast) {
        if (ast == nullptr) 
            return;
        if (dynamic_cast<StmtSequence*>(ast) != nullptr) {
            visit(dynamic_cast<StmtSequence*>(ast));
        } else if (ast != nullptr && dynamic_cast<ExprStmt*>(ast) != nullptr) {
            visit(dynamic_cast<ExprStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<WhileStmt*>(ast) != nullptr) {
            visit(dynamic_cast<WhileStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<LetStmt*>(ast) != nullptr) {
            visit(dynamic_cast<LetStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<PrintStmt*>(ast) != nullptr) {
            visit(dynamic_cast<PrintStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<DefStmt*>(ast) != nullptr) {
            visit(dynamic_cast<DefStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<IfStmt*>(ast) != nullptr) {
            visit(dynamic_cast<IfStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<RetStmt*>(ast) != nullptr) {
            visit(dynamic_cast<RetStmt*>(ast));
        }
    }
    void visit(Subscript* ss) {
        ss->obj->accept(this);
        ss->indx->accept(this);
    }
    void visit(RetStmt* rs) {

        rs->expr->accept(this);
    }
    void visit(Number* n) { 
        print("ldconst " + n->value); 
    }
    void visit(Identifier* n) { 
        print("ldstr " + n->name); 
    }
    void visit(ExprStmt* es) { 
        es->expr->accept(this); 
    }
    void visit(Binary* bexpr) {
        if (bexpr->left != nullptr)
            bexpr->left->accept(this);
        if (bexpr->right != nullptr)
            bexpr->right->accept(this);
        print(bexpr->op);
    }
    void visit(Unary* uexpr) {
        print("Op: " + uexpr->op);
        uexpr->left->accept(this);
    }
    void visit(PrintStmt* ps) {
        print("PrintStmt: ");
        ps->expr->accept(this);
    }
    void visit(WhileStmt* ws) {
        print("While Stmnt: ");
        if (ws->testExpr != nullptr) {
            print("  Predicate: ");
            ws->testExpr->accept(this);
        } else {
            cout<<"Error: Missing predicate."<<endl;
        }
        if (ws->body != nullptr) {
            print("  Body: ");
            ws->body->accept(this);
        }
    }
    void visit(IfStmt* is) {
        print("if stmt ");
        print("  Predicate: ");
        is->testExpr->accept(this);
        print("  True path: ");
        is->truePath->accept(this);
    }
    void visit(LetStmt* ls) {
        print("declare");
        ls->expr->accept(this);
    }
    void visit(StmtSequence* ss) {
        if (ss->stmt != nullptr) {
            ss->stmt->accept(this);
        }
        if (ss->next != nullptr) {
            ss->next->accept(this);
        }
    }
    void visit(DefStmt* ds) {
        print("Procedure Def: ");
        if (ds->name != nullptr) {
            print("name");
            ds->name->accept(this);
        }
        if (ds->args != nullptr) {
            print("Arguments: ");
            ds->args->accept(this);
        }
        if (ds->body != nullptr) {
            print("Body: ");
            ds->body->accept(this);
        }
    }
    void visit(FuncExpr* fe) {
        print("call");
        fe->name->accept(this);
        if (fe->args != nullptr) {
            print("Arguments");
            fe->args->accept(this);
        }
    }
    void visit(ArgsList* ast) {
        for (auto t : ast->arguments) {
            t->accept(this);
        }
    }
    void visit(ExprList* ast) {
        for (auto t : ast->arguments) {
            t->accept(this);
        }
    }
    void visit(ListConstructor* lc) {
        lc->args->accept(this);
        print("Make List");
    }
    void visit(ElsePart* ep) {
        ep->body->accept(this);
    }
    void visit(StringConstant* cs) {
        print("ldconst " + cs->info);
    }
};

#endif