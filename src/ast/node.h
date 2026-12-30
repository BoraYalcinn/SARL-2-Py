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

What is node.h is for ? Why do we spent so many time just creating structs ?

    So another question I've asked myself during implementing an ASTBuilder is that why do we need this file for ? (node.h) do we really need to just spend
time coding just structs ? Well yes... Its an important part of our ASTBuilder actually. We need this because ANTLR just provides us a noise of our grammer
and not like an actual dictionary that our c++ code can just look an understand in order to make that happen we need to create structs so we can create our
own definitions of what ANTLR produced.

AI use: none in the code. Written by me; Claude only answered conceptual questions (see README, "Use of AI").

*/
#pragma once
#include <optional>
#include <memory>
#include <string>
#include <vector>

//* ==================================================
//* === Expression Context Struct and its Children ===
//* ==================================================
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

struct  Prefix : Expression{
    std::string op;
    std::shared_ptr<Expression> right; 
};

struct Postfix : Expression{
    std::string op;
    std::shared_ptr<Expression> left;
};

struct Unary : Expression{
    std::string op;
    std::shared_ptr<Expression> right;
};

struct Cast : Expression{
    std::shared_ptr<Expression> left;
    std::string type;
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

struct CompoundAssign : Expression{
    std::shared_ptr<Expression> target;
    std::shared_ptr<Expression> value;
    std::string op;
};

struct MethodCall : Expression{
    std::shared_ptr<Expression> object;
    std::string methodName;
    std::vector<std::shared_ptr<Expression>> args;
};


//* ==================================================
//* ===== Parse Rule Context and its Children ========
//* ==================================================
struct Identifier : Expression{
    std::string name;
};

struct IntLiteral : Expression{
    int value;
};

struct DoubleLiteral : Expression{
    std::string text;
};

struct StringLiteral : Expression{
    std::string value;
};

struct BoolLiteral : Expression{
    bool value;
};

struct Range : Expression{
    std::shared_ptr<Expression> left;
    std::shared_ptr<Expression> right;
    bool exclusive;   //* true for a..<b, false for a..b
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

struct New : Expression {
    QualifiedName type;
    std::vector<std::shared_ptr<Expression>> args;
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

struct FunctionCall : Expression{
    std::string functionName;
    std::vector<std::shared_ptr<Expression>> args;
    std::optional<Block> closure;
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
    std::shared_ptr<Expression> iterable;
    Block body;
};

struct BreakStatement : Statement{};

struct ContinueStatement : Statement{};

struct LocalVarDecl : Statement {
    bool isMutable;
    std::string name;
    std::optional<QualifiedName> type;
    std::shared_ptr<Expression> init;
};

struct Return : Statement {
    std::shared_ptr<Expression> returnStatement;
};

struct ExpressionStatement : Statement {
    std::shared_ptr<Expression> expr;
};

struct Member {
    virtual ~Member() = default;
};

struct EventDecl : TopLevelType{
    std::string name;
    std::optional<QualifiedName> superClass;
    std::vector<std::shared_ptr<Member>> members;
};

struct AgentDecl : TopLevelType{
    std::string name;
    std::optional<QualifiedName> superClass;
    std::vector<std::shared_ptr<Member>> members;
};

struct CapacityDecl : TopLevelType{
    std::string name;
    std::vector<QualifiedName> superTypes;
    std::vector<std::shared_ptr<Member>> members;
};
struct SkillDecl : TopLevelType{
    std::string name;
    std::optional<QualifiedName> superClass;
    std::vector<QualifiedName> interfaces;
    std::vector<std::shared_ptr<Member>> members;
};

struct BehaviorDecl : TopLevelType{
    std::string name;
    std::optional<QualifiedName> superClass;
    std::vector<std::shared_ptr<Member>> members;
};

struct SarlField : Member{
    bool isMutable; //* var (true), val (false)
    std::string name;
    std::optional<QualifiedName> type;
    std::shared_ptr<Expression> init;
};

struct SarlConstructor : Member{
    std::vector<Param> params;
    Block body;
};

struct SarlAction : Member{
    std::string name;
    std::vector<Param> params;
    std::optional<QualifiedName> returnType;
    std::optional<Block> body;
};

struct BehaviourUnit : Member{
    QualifiedName eventType;
    std::shared_ptr<Expression> guard;
    Block body;
};

struct CapacityUses : Member{
    std::vector<QualifiedName> capacities;
};

struct RequiredCapacities : Member{
    std::vector<QualifiedName> capacities;
};



//* ==================================================
