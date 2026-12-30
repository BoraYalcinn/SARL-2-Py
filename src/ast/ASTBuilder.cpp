/*

    The task of ASTBuilder.cpp is really important because what this file does is basically
reading from the SARL code and then thanks to our visit implementations it will fill out the
 structs we've implemented before in node.h !

    AI use: none in the code. Written by me; Claude only answered conceptual questions (see README, "Use of AI").

*/
#include "ASTBuilder.h"

#include <cstdlib>
#include <memory>
#include <optional>
#include <string>

// Return convention (std::any_cast must match the stored type EXACTLY):
//   Expression subtypes   -> std::shared_ptr<Expression>
//   Statement subtypes    -> std::shared_ptr<Statement>
//   Member subtypes       -> std::shared_ptr<Member>
//   TopLevelType subtypes -> std::shared_ptr<TopLevelType>
//   QualifiedName, Param, Block, PackageDecl, ImportDecl, FileToBeCompiled -> by value


// === Expressions ===

std::any ASTBuilder::visitComparison(SARLParser::ComparisonContext *context) {
    auto node = std::make_shared<Comparison>();
    node->op = context->op->getText();
    node->left = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(0)));
    node->right = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(1)));
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitOr(SARLParser::OrContext *context) {
    auto node = std::make_shared<Or>();
    node->left = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(0)));
    node->right = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(1)));
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitPrimaryExpr(SARLParser::PrimaryExprContext *context) {
    return visit(context->primary());
}

std::any ASTBuilder::visitAnd(SARLParser::AndContext *context) {
    auto node = std::make_shared<And>();
    node->left = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(0)));
    node->right = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(1)));
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitFieldAccess(SARLParser::FieldAccessContext *context) {
    auto node = std::make_shared<FieldAccess>();
    node->object = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression()));
    node->fieldName = context->IDENTIFIER()->getText();
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitPrefix(SARLParser::PrefixContext *context){
    auto node = std::make_shared<Prefix>();
    node->right = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression()));
    node->op = context->op->getText();
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitPostfix(SARLParser::PostfixContext *context){
    auto node = std::make_shared<Postfix>();
    node->left = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression()));
    node->op = context->op->getText();
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitUnary(SARLParser::UnaryContext *context){
    auto node = std::make_shared<Unary>();
    node->right = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression()));
    node->op = context->op->getText();
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitCast(SARLParser::CastContext *context){
    auto node = std::make_shared<Cast>();
    node->left = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression()));
    node->type = context->type->getText();
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitAddSub(SARLParser::AddSubContext *context) {
    auto node = std::make_shared<AddSub>();
    node->op = context->op->getText();
    node->left = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(0)));
    node->right = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(1)));
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitEquality(SARLParser::EqualityContext *context) {
    auto node = std::make_shared<Equality>();
    node->op = context->op->getText();
    node->left = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(0)));
    node->right = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(1)));
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitMulDiv(SARLParser::MulDivContext *context) {
    auto node = std::make_shared<MulDiv>();
    node->op = context->op->getText();
    node->left = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(0)));
    node->right = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(1)));
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitAssign(SARLParser::AssignContext *context) {
    auto node = std::make_shared<Assign>();
    node->target = std::any_cast<std::shared_ptr<Expression>>(visit(context->target));
    node->value = std::any_cast<std::shared_ptr<Expression>>(visit(context->value));
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitCompoundAssign(SARLParser::CompoundAssignContext *context){
    auto node = std::make_shared<CompoundAssign>();
    node->target = std::any_cast<std::shared_ptr<Expression>>(visit(context->target));
    node->value = std::any_cast<std::shared_ptr<Expression>>(visit(context->value));
    node->op = context->op->getText();
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitMethodCall(SARLParser::MethodCallContext *context) {
    auto node = std::make_shared<MethodCall>();
    // expression(0) is the receiver (the "a" in a.f(x, y)); expression(1..n) are the arguments
    node->object = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(0)));
    node->methodName = context->IDENTIFIER()->getText();
    for (size_t i = 1; i < context->expression().size(); ++i) {
        node->args.push_back(std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(i))));
    }
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitPrimary(SARLParser::PrimaryContext *context) {

    if (context->IDENTIFIER()) {
        auto node = std::make_shared<Identifier>();
        node->name = context->IDENTIFIER()->getText();
        return std::shared_ptr<Expression>(node);
    }

    if (context->INT()) {
        auto node = std::make_shared<IntLiteral>();
        node->value = std::stoi(context->INT()->getText());
        return std::shared_ptr<Expression>(node);
    }

    if (context->DOUBLE()) {
        auto node = std::make_shared<DoubleLiteral>();
        node->text = context->DOUBLE()->getText();
        return std::shared_ptr<Expression>(node);
    }

    if (context->STRING()) {
        auto node = std::make_shared<StringLiteral>();
        std::string text = context->STRING()->getText();
        node->value = text.substr(1, text.size() - 2);   // strip the surrounding quotes
        return std::shared_ptr<Expression>(node);
    }

    if (context->expression()) {
        return visit(context->expression());                // '(' expression ')': no node of its own
    }

    // what is left is 'true' | 'false'
    auto node = std::make_shared<BoolLiteral>();
    node->value = (context->getText() == "true");
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitFunctionCall(SARLParser::FunctionCallContext *context) {
    auto node = std::make_shared<FunctionCall>();
    node->functionName = context->IDENTIFIER()->getText();
    // no receiver here, so every expression() is an argument (unlike visitMethodCall)
    for (auto *arg : context->expression()) {
        node->args.push_back(std::any_cast<std::shared_ptr<Expression>>(visit(arg)));
    }
    if (context->closure()) {
        node->closure = std::any_cast<Block>(visit(context->closure()));
    }
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitClosure(SARLParser::ClosureContext *context) {
    Block result;
    for (auto *stmt : context->blockStatement()) {
        result.statements.push_back(std::any_cast<std::shared_ptr<Statement>>(visit(stmt)));
    }
    return result;
}

std::any ASTBuilder::visitNewExpr(SARLParser::NewExprContext *context) {
    auto node = std::make_shared<New>();
    node->type = std::any_cast<QualifiedName>(visit(context->qualifiedName()));
    for(auto *arg : context -> expression()){
        node->args.push_back(std::any_cast<std::shared_ptr<Expression>>(visit(arg)));
    }
    return std::shared_ptr<Expression>(node);
}

// ================= File structure =================

std::any ASTBuilder::visitFileToBeCompiled(SARLParser::FileToBeCompiledContext *context) {
    FileToBeCompiled file;
    if (context->packageDecl()) {
        file.package = std::any_cast<PackageDecl>(visit(context->packageDecl()));
    }
    for (auto *imp : context->importDecl()) {
        file.imports.push_back(std::any_cast<ImportDecl>(visit(imp)));
    }
    for (auto *type : context->topLevelType()) {
        file.types.push_back(std::any_cast<std::shared_ptr<TopLevelType>>(visit(type)));
    }
    return file;
}

std::any ASTBuilder::visitPackageDecl(SARLParser::PackageDeclContext *context) {
    PackageDecl result;
    result.packageQualifiedName = std::any_cast<QualifiedName>(visit(context->qualifiedName()));
    return result;
}

std::any ASTBuilder::visitImportDecl(SARLParser::ImportDeclContext *context) {
    ImportDecl result;
    result.importQualifiedName = std::any_cast<QualifiedName>(visit(context->qualifiedName()));
    return result;
}

std::any ASTBuilder::visitQualifiedName(SARLParser::QualifiedNameContext *context) {
    QualifiedName result;
    for (auto *idToken : context->IDENTIFIER()) {
        result.qualifiedName.push_back(idToken->getText());
    }
    return result;
}

std::any ASTBuilder::visitParam(SARLParser::ParamContext *context) {
    Param result;
    result.name = context->name->getText();
    result.type = std::any_cast<QualifiedName>(visit(context->type));
    if (context->defaultValue) {
        result.defaultValue = std::any_cast<std::shared_ptr<Expression>>(visit(context->defaultValue));
    }
    return result;
}


// ================= Statements =====================


std::any ASTBuilder::visitBlock(SARLParser::BlockContext *context) {
    Block result;
    for (auto *statement : context->blockStatement()) {
        result.statements.push_back(std::any_cast<std::shared_ptr<Statement>>(visit(statement)));
    }
    return result;
}

std::any ASTBuilder::visitIfStatement(SARLParser::IfStatementContext *context) {
    auto node = std::make_shared<IfStatement>();
    node->condition  = std::any_cast<std::shared_ptr<Expression>>(visit(context->condition));
    node->thenBranch = std::any_cast<Block>(visit(context->thenBranch));

    if (context->elseBranch) {
        node->elseBranch = std::any_cast<Block>(visit(context->elseBranch));
    }
    return std::shared_ptr<Statement>(node);
}

std::any ASTBuilder::visitWhileStatement(SARLParser::WhileStatementContext *context) {
    auto node = std::make_shared<WhileStatement>();
    node->condition = std::any_cast<std::shared_ptr<Expression>>(visit(context->condition));
    node->block = std::any_cast<Block>(visit(context->body));     // label is "body", our field is "block"
    return std::shared_ptr<Statement>(node);
}

std::any ASTBuilder::visitForStatement(SARLParser::ForStatementContext *context) {
    auto node = std::make_shared<ForStatement>();
    node->var = context->var->getText();
    node->iterable = std::any_cast<std::shared_ptr<Expression>>(visit(context->iterable));
    node->body = std::any_cast<Block>(visit(context->body));
    return std::shared_ptr<Statement>(node);
}

std::any ASTBuilder::visitBreakStatement(SARLParser::BreakStatementContext *context){
    return std::shared_ptr<Statement>(std::make_shared<BreakStatement>());
}

std::any ASTBuilder::visitContinueStatement(SARLParser::ContinueStatementContext *context){
    return std::shared_ptr<Statement>(std::make_shared<ContinueStatement>());
}

std::any ASTBuilder::visitRange(SARLParser::RangeContext *context) {
    auto node = std::make_shared<Range>();
    node->left = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(0)));
    node->right = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression(1)));
    node->exclusive = context->op->getText() == "..<";
    return std::shared_ptr<Expression>(node);
}

std::any ASTBuilder::visitBlockStatement(SARLParser::BlockStatementContext *context) {
    if (context->localVarDecl())
        return visit(context->localVarDecl());     // already shared_ptr<Statement>

    if (context->ifStatement())
        return visit(context->ifStatement());

    if (context->whileStatement())
        return visit(context->whileStatement());

    if (context->forStatement())
        return visit(context->forStatement());

    if (context->returnStatement())
        return visit(context->returnStatement());

    if (context->breakStatement())
        return visit(context->breakStatement());

    if (context->continueStatement())
        return visit(context->continueStatement());

    // remaining alternative: expression ';'?  -> wrap it, an Expression is not a Statement
    auto node = std::make_shared<ExpressionStatement>();
    node->expr = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression()));
    return std::shared_ptr<Statement>(node);
}

std::any ASTBuilder::visitLocalVarDecl(SARLParser::LocalVarDeclContext *context) {
    auto node = std::make_shared<LocalVarDecl>();
    node->isMutable = (context->getStart()->getText() == "var");
    node->name = context->name->getText();
    if (context->type) {
        node->type = std::any_cast<QualifiedName>(visit(context->type));
    }
    node->init = std::any_cast<std::shared_ptr<Expression>>(visit(context->init));
    return std::shared_ptr<Statement>(node);
}

std::any ASTBuilder::visitReturnStatement(SARLParser::ReturnStatementContext *context) {
    auto node = std::make_shared<Return>();
    if (context->expression()) {                      // plain "return" has no expression: stays nullptr
        node->returnStatement = std::any_cast<std::shared_ptr<Expression>>(visit(context->expression()));
    }
    return std::shared_ptr<Statement>(node);
}


// ============ Top level types and members =========


// "sarlAction block" appears in agent/skill/behavior members: the grammar splits the
// action signature and its body, so we build the action and then attach the body to it.
static std::shared_ptr<Member> actionWithBody(ASTBuilder &self,SARLParser::SarlActionContext *action, SARLParser::BlockContext *body) {
    auto member = std::any_cast<std::shared_ptr<Member>>(self.visit(action));
    auto sarlAction = std::dynamic_pointer_cast<SarlAction>(member);
    sarlAction->body = std::any_cast<Block>(self.visit(body));
    return member;
}

std::any ASTBuilder::visitTopLevelType(SARLParser::TopLevelTypeContext *context) {
    if (context->eventDecl())
        return visit(context->eventDecl());       // already shared_ptr<TopLevelType>
    if (context->agentDecl())
        return visit(context->agentDecl());
    if (context->capacityDecl())
        return visit(context->capacityDecl());
    if (context->skillDecl())
        return visit(context->skillDecl());
    return visit(context->behaviorDecl());
}

std::any ASTBuilder::visitSkillMember(SARLParser::SkillMemberContext *context) {
    if (context->capacityUses())
        return visit(context->capacityUses());
    if (context->requiredCapacities())
        return visit(context->requiredCapacities());
    if (context->sarlField())
        return visit(context->sarlField());
    if (context->sarlConstructor())
        return visit(context->sarlConstructor());
    return actionWithBody(*this, context->sarlAction(), context->block());
}

std::any ASTBuilder::visitBehaviorMember(SARLParser::BehaviorMemberContext *context) {
    if (context->behaviorUnit())
        return visit(context->behaviorUnit());
    if (context->capacityUses())
        return visit(context->capacityUses());
    if (context->requiredCapacities())
        return visit(context->requiredCapacities());
    if (context->sarlField())
        return visit(context->sarlField());
    if (context->sarlConstructor())
        return visit(context->sarlConstructor());
    return actionWithBody(*this, context->sarlAction(), context->block());
}

std::any ASTBuilder::visitEventDecl(SARLParser::EventDeclContext *context) {
    auto node = std::make_shared<EventDecl>();
    node->name = context->name->getText();
    if (context->superClass) {
        node->superClass = std::any_cast<QualifiedName>(visit(context->superClass));
    }
    for (auto *member : context->eventMember()) {
        node->members.push_back(std::any_cast<std::shared_ptr<Member>>(visit(member)));
    }
    return std::shared_ptr<TopLevelType>(node);
}

std::any ASTBuilder::visitAgentDecl(SARLParser::AgentDeclContext *context) {
    auto node = std::make_shared<AgentDecl>();
    node->name = context->name->getText();
    if (context->superClass) {
        node->superClass = std::any_cast<QualifiedName>(visit(context->superClass));
    }
    for (auto *member : context->agentMember()) {
        node->members.push_back(std::any_cast<std::shared_ptr<Member>>(visit(member)));
    }
    return std::shared_ptr<TopLevelType>(node);
}

std::any ASTBuilder::visitCapacityDecl(SARLParser::CapacityDeclContext *context) {
    auto node = std::make_shared<CapacityDecl>();
    node->name = context->name->getText();
    for (auto *superType : context->superTypes) {      // list label: superTypes+=qualifiedName
        node->superTypes.push_back(std::any_cast<QualifiedName>(visit(superType)));
    }
    for (auto *member : context->capacityMember()) {
        node->members.push_back(std::any_cast<std::shared_ptr<Member>>(visit(member)));
    }
    return std::shared_ptr<TopLevelType>(node);
}

std::any ASTBuilder::visitSkillDecl(SARLParser::SkillDeclContext *context) {
    auto node = std::make_shared<SkillDecl>();
    node->name = context->name->getText();
    if (context->superClass) {
        node->superClass = std::any_cast<QualifiedName>(visit(context->superClass));
    }
    for (auto *iface : context->interfaces) {          // list label: interfaces+=qualifiedName
        node->interfaces.push_back(std::any_cast<QualifiedName>(visit(iface)));
    }
    for (auto *member : context->skillMember()) {
        node->members.push_back(std::any_cast<std::shared_ptr<Member>>(visit(member)));
    }
    return std::shared_ptr<TopLevelType>(node);
}

std::any ASTBuilder::visitBehaviorDecl(SARLParser::BehaviorDeclContext *context) {
    auto node = std::make_shared<BehaviorDecl>();
    node->name = context->name->getText();
    if (context->superClass) {
        node->superClass = std::any_cast<QualifiedName>(visit(context->superClass));
    }
    for (auto *member : context->behaviorMember()) {
        node->members.push_back(std::any_cast<std::shared_ptr<Member>>(visit(member)));
    }
    return std::shared_ptr<TopLevelType>(node);
}

std::any ASTBuilder::visitSarlField(SARLParser::SarlFieldContext *context) {
    auto node = std::make_shared<SarlField>();
    node->name  = context->name->getText();
    node->isMutable = (context->getStart()->getText() == "var");
    if (context->type) {
        node->type = std::any_cast<QualifiedName>(visit(context->type));
    }
    if (context->init) {
        node->init = std::any_cast<std::shared_ptr<Expression>>(visit(context->init));
    }
    return std::shared_ptr<Member>(node);
}

std::any ASTBuilder::visitSarlConstructor(SARLParser::SarlConstructorContext *context) {
    auto node = std::make_shared<SarlConstructor>();
    for (auto *param : context->param()) {
        node->params.push_back(std::any_cast<Param>(visit(param)));
    }
    node->body = std::any_cast<Block>(visit(context->block()));
    return std::shared_ptr<Member>(node);
}

std::any ASTBuilder::visitSarlAction(SARLParser::SarlActionContext *context) {
    auto node = std::make_shared<SarlAction>();
    node->name = context->name->getText();
    for (auto *param : context->param()) {
        node->params.push_back(std::any_cast<Param>(visit(param)));
    }
    if (context->returnType) {
        node->returnType = std::any_cast<QualifiedName>(visit(context->returnType));
    }
    // body stays empty here: the parent rule (agent/skill/behavior member) attaches it
    return std::shared_ptr<Member>(node);
}

std::any ASTBuilder::visitBehaviorUnit(SARLParser::BehaviorUnitContext *context) {
    auto node = std::make_shared<BehaviourUnit>();
    node->eventType = std::any_cast<QualifiedName>(visit(context->eventType));
    if (context->guard) {
        node->guard = std::any_cast<std::shared_ptr<Expression>>(visit(context->guard));
    }
    node->body = std::any_cast<Block>(visit(context->block()));
    return std::shared_ptr<Member>(node);
}

std::any ASTBuilder::visitCapacityUses(SARLParser::CapacityUsesContext *context) {
    auto node = std::make_shared<CapacityUses>();
    for (auto *capacity : context->capacities) {
        node->capacities.push_back(std::any_cast<QualifiedName>(visit(capacity)));
    }
    return std::shared_ptr<Member>(node);
}

std::any ASTBuilder::visitRequiredCapacities(SARLParser::RequiredCapacitiesContext *context) {
    auto node = std::make_shared<RequiredCapacities>();
    for (auto *capacity : context->capacities) {
        node->capacities.push_back(std::any_cast<QualifiedName>(visit(capacity)));
    }
    return std::shared_ptr<Member>(node);
}

std::any ASTBuilder::visitEventMember(SARLParser::EventMemberContext *context) {
    if (context->sarlField()) return visit(context->sarlField());
    return visit(context->sarlConstructor());
}

std::any ASTBuilder::visitAgentMember(SARLParser::AgentMemberContext *context) {
    if (context->behaviorUnit())
        return visit(context->behaviorUnit());
    if (context->capacityUses())
        return visit(context->capacityUses());
    if (context->requiredCapacities())
        return visit(context->requiredCapacities());
    if (context->sarlField())
        return visit(context->sarlField());
    if (context->sarlConstructor())
        return visit(context->sarlConstructor());
    return actionWithBody(*this, context->sarlAction(), context->block());
}

std::any ASTBuilder::visitCapacityMember(SARLParser::CapacityMemberContext *context) {
    return visit(context->sarlAction());              // a capacity action has no body
}
