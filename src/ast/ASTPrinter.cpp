/*
AI use: none in the code. Written by me; Claude only answered conceptual questions (see README, "Use of AI").
*/
#include "ASTPrinter.h"

#include <string>
#include <vector>

static std::string pad(int indent) { return std::string(indent * 2, ' '); }

static std::string join(const QualifiedName &q) {
    std::string s;
    for (size_t i = 0; i < q.qualifiedName.size(); ++i) {
        if (i > 0) s += ".";
        s += q.qualifiedName[i];
    }
    return s;
}

static std::string joinAll(const std::vector<QualifiedName> &list) {
    std::string s;
    for (size_t i = 0; i < list.size(); ++i) {
        if (i > 0) s += ", ";
        s += join(list[i]);
    }
    return s;
}

static std::string str(const std::shared_ptr<Expression> &e);


static std::string closureToString(const Block &block) {
    std::string s = " [";
    for (size_t i = 0; i < block.statements.size(); ++i) {
        if (i > 0) s += "; ";
        if (auto *es = dynamic_cast<ExpressionStatement *>(block.statements[i].get())) s += str(es->expr);
        else s += "...";
    }
    return s + "]";
}

static std::string str(const std::shared_ptr<Expression> &e) {
    if (!e) return "<null>";
    Expression *p = e.get();

    if (auto *x = dynamic_cast<Identifier *>(p)) return x->name;
    if (auto *x = dynamic_cast<IntLiteral *>(p)) return std::to_string(x->value);
    if (auto *x = dynamic_cast<DoubleLiteral *>(p)) return x->text;
    if (auto *x = dynamic_cast<StringLiteral *>(p)) return "\"" + x->value + "\"";
    if (auto *x = dynamic_cast<BoolLiteral *>(p)) return x->value ? "true" : "false";
    if (auto *x = dynamic_cast<FieldAccess *>(p)) return str(x->object) + "." + x->fieldName;
    if (auto *x = dynamic_cast<Prefix *>(p)) return x->op + str(x->right);
    if (auto *x = dynamic_cast<Postfix *>(p)) return str(x->left) + x->op;
    if (auto *x = dynamic_cast<Unary *>(p)) return x->op+ str(x->right);
    if (auto *x = dynamic_cast<Cast *>(p)) return "(" + str(x->left) + " as " + x->type + ")";
    if (auto *x = dynamic_cast<Range *>(p)) return "(" + str(x->left) + (x->exclusive ? "..<" : "..") + str(x->right) + ")";
    if (auto *x = dynamic_cast<FunctionCall *>(p)) {
        std::string s = x->functionName + "(";
        for (size_t i = 0; i < x->args.size(); ++i) {
            if (i > 0) s += ", ";
            s += str(x->args[i]);
        }
        s += ")";
        if (x->closure) s += closureToString(*x->closure);
        return s;
    }
    if (auto *x = dynamic_cast<MethodCall *>(p)) {
        std::string s = str(x->object) + "." + x->methodName + "(";
        for (size_t i = 0; i < x->args.size(); ++i) {
            if (i > 0) s += ", ";
            s += str(x->args[i]);
        }
        return s + ")";
    }
    if (auto *x = dynamic_cast<MulDiv *>(p)) return "(" + str(x->left) + " " + x->op + " " + str(x->right) + ")";
    if (auto *x = dynamic_cast<AddSub *>(p)) return "(" + str(x->left) + " " + x->op + " " + str(x->right) + ")";
    if (auto *x = dynamic_cast<Comparison *>(p)) return "(" + str(x->left) + " " + x->op + " " + str(x->right) + ")";
    if (auto *x = dynamic_cast<Equality *>(p)) return "(" + str(x->left) + " " + x->op + " " + str(x->right) + ")";
    if (auto *x = dynamic_cast<And *>(p)) return "(" + str(x->left) + " && " + str(x->right) + ")";
    if (auto *x = dynamic_cast<Or *>(p)) return "(" + str(x->left) + " || " + str(x->right) + ")";
    if (auto *x = dynamic_cast<Assign *>(p)) return "(" + str(x->target) + " = " + str(x->value) + ")";
    if (auto *x = dynamic_cast<CompoundAssign *>(p)) return "(" + str(x->target) + x->op + str(x->value) + ")";
    return "<unknown expression>";
}

static void printBlock(const Block &block, std::ostream &out, int indent);

static void printStatement(const std::shared_ptr<Statement> &s, std::ostream &out, int indent) {
    Statement *p = s.get();

    if (auto *x = dynamic_cast<LocalVarDecl *>(p)) {
        out << pad(indent) << (x->isMutable ? "var " : "val ") << x->name;
        if (x->type) out << " : " << join(*x->type);
        out << " = " << str(x->init) << "\n";
    } else if (auto *x = dynamic_cast<ExpressionStatement *>(p)) {
        out << pad(indent) << "expr " << str(x->expr) << "\n";
    } else if (auto *x = dynamic_cast<Return *>(p)) {
        out << pad(indent) << "return";
        if (x->returnStatement) out << " " << str(x->returnStatement);
        out << "\n";
    } else if (auto *x = dynamic_cast<IfStatement *>(p)) {
        out << pad(indent) << "if " << str(x->condition) << "\n";
        printBlock(x->thenBranch, out, indent + 1);
        if (x->elseBranch) {
            out << pad(indent) << "else\n";
            printBlock(*x->elseBranch, out, indent + 1);
        }
    } else if (auto *x = dynamic_cast<WhileStatement *>(p)) {
        out << pad(indent) << "while " << str(x->condition) << "\n";
        printBlock(x->block, out, indent + 1);
    } else if (auto *x = dynamic_cast<ForStatement *>(p)) {
        out << pad(indent) << "for " << x->var << " : " << str(x->iterable) << "\n";
        printBlock(x->body, out, indent + 1);
    } else if (auto *x = dynamic_cast<BreakStatement *>(p)){
        out << pad(indent) << "break;\n";
    } else if (auto *x = dynamic_cast<ContinueStatement *>(p)){
        out << pad(indent) << "continue;\n";
    } else {
        out << pad(indent) << "<unknown statement>\n";
    }
}

static void printBlock(const Block &block, std::ostream &out, int indent) {
    for (const auto &s : block.statements) printStatement(s, out, indent);
}

static std::string paramsToString(const std::vector<Param> &params) {
    std::string s;
    for (size_t i = 0; i < params.size(); ++i) {
        if (i > 0) s += ", ";
        s += params[i].name + " : " + join(params[i].type);
        if (params[i].defaultValue) s += " = " + str(params[i].defaultValue);
    }
    return s;
}

static void printMember(const std::shared_ptr<Member> &m, std::ostream &out, int indent) {
    Member *p = m.get();

    if (auto *x = dynamic_cast<SarlField *>(p)) {
        out << pad(indent) << "field " << (x->isMutable ? "var " : "val ") << x->name;
        if (x->type) out << " : " << join(*x->type);
        if (x->init) out << " = " << str(x->init);
        out << "\n";
    } else if (auto *x = dynamic_cast<SarlConstructor *>(p)) {
        out << pad(indent) << "new(" << paramsToString(x->params) << ")\n";
        printBlock(x->body, out, indent + 1);
    } else if (auto *x = dynamic_cast<SarlAction *>(p)) {
        out << pad(indent) << "def " << x->name << "(" << paramsToString(x->params) << ")";
        if (x->returnType) out << " : " << join(*x->returnType);
        out << "\n";
        if (x->body) printBlock(*x->body, out, indent + 1);
    } else if (auto *x = dynamic_cast<BehaviourUnit *>(p)) {
        out << pad(indent) << "on " << join(x->eventType);
        if (x->guard) out << " [" << str(x->guard) << "]";
        out << "\n";
        printBlock(x->body, out, indent + 1);
    } else if (auto *x = dynamic_cast<CapacityUses *>(p)) {
        out << pad(indent) << "uses " << joinAll(x->capacities) << "\n";
    } else if (auto *x = dynamic_cast<RequiredCapacities *>(p)) {
        out << pad(indent) << "requires " << joinAll(x->capacities) << "\n";
    } else {
        out << pad(indent) << "<unknown member>\n";
    }
}

static void printMembers(const std::vector<std::shared_ptr<Member>> &members, std::ostream &out, int indent) {
    for (const auto &m : members) printMember(m, out, indent);
}

static std::string extendsPart(const std::optional<QualifiedName> &superClass) {
    return superClass ? " extends " + join(*superClass) : "";
}

void printAST(const FileToBeCompiled &file, std::ostream &out) {
    if (file.package) out << "package " << join(file.package->packageQualifiedName) << "\n";
    for (const auto &imp : file.imports) out << "import " << join(imp.importQualifiedName) << "\n";

    for (const auto &t : file.types) {
        TopLevelType *p = t.get();

        if (auto *x = dynamic_cast<EventDecl *>(p)) {
            out << "event " << x->name << extendsPart(x->superClass) << "\n";
            printMembers(x->members, out, 1);
        } else if (auto *x = dynamic_cast<AgentDecl *>(p)) {
            out << "agent " << x->name << extendsPart(x->superClass) << "\n";
            printMembers(x->members, out, 1);
        } else if (auto *x = dynamic_cast<CapacityDecl *>(p)) {
            out << "capacity " << x->name;
            if (!x->superTypes.empty()) out << " extends " << joinAll(x->superTypes);
            out << "\n";
            printMembers(x->members, out, 1);
        } else if (auto *x = dynamic_cast<SkillDecl *>(p)) {
            out << "skill " << x->name << extendsPart(x->superClass);
            if (!x->interfaces.empty()) out << " implements " << joinAll(x->interfaces);
            out << "\n";
            printMembers(x->members, out, 1);
        } else if (auto *x = dynamic_cast<BehaviorDecl *>(p)) {
            out << "behavior " << x->name << extendsPart(x->superClass) << "\n";
            printMembers(x->members, out, 1);
        } else {
            out << "<unknown type>\n";
        }
    }
}