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


    I wanted to point out one point that seemed important to me because it was an error that I've faced during compilation time and also during CI
as you guys can see instead of unique_ptr we have used shared_ptr below and the reason behind is that because ANTLR'S any class requiered for our 
object to be copiable and unfourtanetly unique_ptr doesn't allow that but we also need our pointers to be smart and delete their selves after being used
for efficient memory use and thats basically the reason why we have used shared_ptr during this implementation ! and the same goes for the ASTBuilder.cpp 


*/
#pragma once
#include <optional>
#include <memory>
#include <string>
#include <vector>

// ==================================================
// === Expression Context Struct and its Children ===
// ==================================================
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
// ==================================================
// ===== Parse Rule Context and its Children ========
// ==================================================
struct Identifier : Expression{
    std::string name;
};

struct IntLiteral : Expression{
    int value;
};

struct StringLiteral : Expression{
    std::string value;
};

struct BoolLiteral : Expression{
    bool value;
};

struct QualifiedName{
    std::vector<std::string> qualifiedName;
};

struct PackageDecl{
    QualifiedName packageQualifiedName;
};

struct ImportDecl{
    QualifiedName importQualifiedName;
};

struct TopLevelType {
    virtual ~TopLevelType() = default;
};

struct FileToBeCompiled {
    std::optional<PackageDecl> package;
    std::vector<ImportDecl> imports;
    std::vector<std::shared_ptr<TopLevelType>> types;
};

struct Param{
    std::string name;
    QualifiedName type;     
    std::shared_ptr<Expression> defaultValue;
};

struct Statement {
    virtual ~Statement() = default;
};

struct Block {
    std::vector<std::shared_ptr<Statement>> statements;
};

struct IfStatement : Statement {
    std::shared_ptr<Expression> condition;
    Block thenBranch;                 
    std::optional<Block> elseBranch;  
};

struct WhileStatement : Statement{
    std::shared_ptr<Expression> condition;
    Block block;
};

struct ForStatement :  Statement{
    std::string var;        
    QualifiedName type;
    Block body;
};

struct SarlField{
    bool isMutable; // var (true), val (false)
    std::string name;
    std::optional<QualifiedName> type;
    std::shared_ptr<Expression> init;
};

// ==================================================
