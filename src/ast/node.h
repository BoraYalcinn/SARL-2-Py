/*
My Takes:

So What's a AST builder ?

    In this project we create the parse tree thanks to ANTLR but thats also could've been done by hand! but unfourtonately it was out of scope 
for our project since it would take a lot of time and wouldn't fit in the deadline time and the semester UTBM. Okey so Parse Tree is a tree 
that is established from contexts like "SARLParser::AgentDeclContext*". This tree carries the information of our grammer like every '{' or 
every ';' and what ast builder does is traverse this tree throughly and transfers these context into structs we defined here at node.h. The
output of AST builder is what our python code builder will be working on to form our final translated code !

    So the logic behind this is like this SARLBaseVisitor.h creates a virtual function that can be overridden like visit..() for every rule in
our grammar (every one of them has an empty body!) and our job is to write a ASTBuilder that derives from this class. Every method in this code 
does the following: 

    take parse tree context ---> visit and process every node it has ---> fill your own AST struct ---> return
    
    the following two files will be my reference files for me to be able to build ASTBuilder:
    - SARLParser.h (created by ANTLR)
    - SARLVisitor.h (also created by ANTLR)

*/
#pragma once
#include <optional>
#include <memory>
#include <string>
#include <vector>


// ==== Expression Struct and its Children ====
struct Expression{
    virtual ~Expression() = default;
};

struct Comparison : Expression{
    std::string op;
    std::shared_ptr<Expression> left;
    std::shared_ptr<Expression> right;
};


struct Or : Expression{
    std::shared_ptr<Expression> left;
    std::shared_ptr<Expression> right;
};

struct PrimaryExpression : Expression{
    std::shared_ptr<Expression> left;
};

struct And : Expression{
    std::shared_ptr<Expression> left;
    std::shared_ptr<Expression> right;
};

struct FieldAccess : Expression{
    std::shared_ptr<Expression> object;
    std::string fieldName;
};

struct AddSub : Expression{
    std::string op;
    std::shared_ptr<Expression> left;
    std::shared_ptr<Expression> right;
};

struct Equality : Expression{
    std::string op;
    std::shared_ptr<Expression> left;
    std::shared_ptr<Expression> right;
};

struct MulDiv : Expression{
    std::string op;
    std::shared_ptr<Expression> left;
    std::shared_ptr<Expression> right;
};

struct Assign : Expression{
    std::shared_ptr<Expression> target;
    std::shared_ptr<Expression> value;
};

struct MethodCall : Expression{
    std::shared_ptr<Expression> object;
    std::string methodName;
    std::vector<std::shared_ptr<Expression>> args;
};
// ============================================

using QualifiedName = std::vector<std::string>;

struct SarlField{
    bool isMutable; // var (true), val (false)
    std::string name;
    std::optional<QualifiedName> type;
    std::shared_ptr<Expression> init;
};