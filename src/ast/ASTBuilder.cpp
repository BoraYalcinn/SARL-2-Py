
#include "ASTBuilder.h"


// Qualified Name
std::any ASTBuilder::visitQualifiedName(SARLParser::QualifiedNameContext *context) {
    QualifiedName result;
    for (auto *idToken : context->IDENTIFIER()) {
        result.qualifiedName.push_back(idToken->getText());
    }
    return result; 
}

// Sarl Field
std::any ASTBuilder::visitSarlField(SARLParser::SarlFieldContext *context){
    auto resultField = std::make_shared<SarlField>();
    resultField->name = context->name->getText();
    resultField->isMutable = context->getStart()->getText() == "var";

    if(context->type){
        auto typeResult = visit(context -> type);
        resultField->type = std::any_cast<QualifiedName>(typeResult);
    }
    if(context->init){
        auto initResult = visit(context -> init);
        resultField->init = std::any_cast<std::shared_ptr<Expression>>(std::move(initResult));
    }
    return resultField;
}
