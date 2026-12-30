#include "codegen/PythonEmitter.h"
#include "ast/node.h"
#include "semantics/NameMangler.h"
#include <algorithm>
#include <memory>
#include <string>
#include <stdexcept>
#include <typeinfo>

/***
How the emitter works

    emit()                  loops over the top-level types and finds the agents.
      emitAgent()           collects the 'uses' list, then writes the class header
                            "class X(Agent, Cap1, Cap2):" and its handlers.
        emitBehaviourUnit() writes one "def on_<Event>(self):" per 'on <Event>'.

Notes
    - members/types are base-class pointers, so we use dynamic_pointer_cast to
      find out which concrete node (AgentDecl, CapacityUses, ...) we have.
    - line() is the only place that writes text, so indentation is handled in one spot.
    - lastName() keeps only the last part of a qualified name
      ("io.sarl.api.core.Logging" -> "Logging"), because Python does not need the package.
*/

/*** 
AI use: written by me but most of the snippets suggested by Claude in a web chat are used, adapted and tested by me (see README, "Use of AI").
*/

PythonEmitter::PythonEmitter(std::ostream &out, const CapacityRegistry &registry) : out_(out),registry_(registry){}


void PythonEmitter::line(const std::string &text) {
    std::string full = std::string(indent_ * 4, ' ') + text;
    if(capture_){
        capture_->push_back(full);
    }else{
        out_ << full << "\n";
    }
}

void PythonEmitter::blankLine() {
    if (capture_) {
        capture_->push_back("");
    } else {
        out_ << "\n";
    }
}

static std::string lastName(const QualifiedName &name){
    return name.qualifiedName.back();
}

template <typename Members>
static std::shared_ptr<SarlConstructor> findConstructor(const Members &members) {
    std::shared_ptr<SarlConstructor> found;
    for (const auto &member : members) {
        auto c = std::dynamic_pointer_cast<SarlConstructor>(member);
        if (c) {
            if (found) {
                throw std::runtime_error("unsupported: more than one constructor (Python has no overloading)");
            }
            found = c;
        }
    }
    return found;
}

static bool hasInitialize(const AgentDecl &agent) {
    for (const auto &member : agent.members) {
        auto unit = std::dynamic_pointer_cast<BehaviourUnit>(member);
        if (unit && lastName(unit->eventType) == "Initialize") {
            return true;
        }
    }
    return false;
}

static std::string guessType(const std::optional<QualifiedName> &declared,const std::shared_ptr<Expression> &init) {
    if (declared) {
        return lastName(*declared);
    }
    if (init) {
        auto n = std::dynamic_pointer_cast<New>(init);
        if (n) {
            return lastName(n->type);
        }
    }
    return "";
}

static std::string normalizeType(const std::string &t) {
    if (t == "Integer" || t == "int" || t == "Long" || t == "long") return "int";
    if (t == "Double" || t == "double" || t == "Float" || t == "float") return "double";
    if (t == "Boolean" || t == "boolean") return "boolean";
    return t;
}

static std::string arithType(const std::string &l, const std::string &r, bool allowString) {
    if (allowString && (l == "String" || r == "String")) return "String";
    if (l == "int" && r == "int") return "int";
    if ((l == "double" || l == "int") && (r == "double" || r == "int")) return "double";
    return "";
}

static std::string defaultValue(const std::optional<QualifiedName> &declared) {
    if (!declared) return "None";
    std::string t = normalizeType(lastName(*declared));
    if (t == "int") return "0";
    if (t == "double") return "0.0";
    if (t == "boolean") return "False";
    return "None";
}

static int precedence(const Expression &e) {
    if(dynamic_cast<const Or *>(&e)) return 1;
    if(dynamic_cast<const And *>(&e)) return 2;
    if(dynamic_cast<const Equality *>(&e)) return 3;
    if(dynamic_cast<const Comparison *>(&e)) return 4;
    if(dynamic_cast<const AddSub *>(&e)) return 5;
    if(dynamic_cast<const MulDiv *>(&e)) return 6;
    if(auto u = dynamic_cast<const Unary *>(&e)) return u->op == "!" ? 2 : 7;
    return 100;   // atoms, calls, field accesses never need parentheses
}

std::string PythonEmitter::typeOf(const Expression &e) {
    if (dynamic_cast<const IntLiteral *>(&e)) return "int";
    if (dynamic_cast<const DoubleLiteral *>(&e)) return "double";
    if (dynamic_cast<const BoolLiteral *>(&e)) return "boolean";
    if (dynamic_cast<const StringLiteral *>(&e)) return "String";
    if (auto id = dynamic_cast<const Identifier *>(&e)) {
        auto it = varTypes_.find(id->name);
        return it != varTypes_.end() ? it->second : "";
    }
    if (auto u = dynamic_cast<const Unary *>(&e)) {
        return u->op == "!" ? "boolean" : typeOf(*u->right);
    }
    if (auto c = dynamic_cast<const Cast *>(&e)) return normalizeType(c->type);
    if (dynamic_cast<const Comparison *>(&e) || dynamic_cast<const Equality *>(&e) ||
        dynamic_cast<const And *>(&e) || dynamic_cast<const Or *>(&e)) return "boolean";
    if (auto a = dynamic_cast<const AddSub *>(&e)) {
        return arithType(typeOf(*a->left), typeOf(*a->right), a->op == "+");
    }
    if (auto m = dynamic_cast<const MulDiv *>(&e)) {
        return arithType(typeOf(*m->left), typeOf(*m->right), false);
    }
    return "";
}

// widening int -> double is done for the user, narrowing double -> int is an error
// (SARL requires an explicit 'as int').
std::string PythonEmitter::initValue(const std::optional<QualifiedName> &declared, const Expression &init) {
    std::string s = expr(init);
    if (!declared) {
        return s;
    }
    std::string want = normalizeType(lastName(*declared));
    std::string have = typeOf(init);
    if (want == "double" && have == "int") {
        if (dynamic_cast<const IntLiteral *>(&init)) {
            return s + ".0";
        }
        return "float(" + s + ")";
    }
    if (want == "int" && have == "double") {
        throw std::runtime_error("narrowing conversion from double to int needs an explicit cast (use 'as int')");
    }
    return s;
}

std::string PythonEmitter::operand(const Expression &child, int parentPrec, bool isRight) {
    std::string s = expr(child);
    int p = precedence(child);
    if(p < parentPrec || (p == parentPrec && isRight)){
        return "(" + s + ")";
    }
    return s;
}

std::string PythonEmitter::joinArgs(const std::vector<std::shared_ptr<Expression>> &args) {
    std::string out;
    for (const auto &arg : args) {
        if (!out.empty()) {
            out += ", ";
        }
        out += expr(*arg);
    }
    return out;
}


static void addUnique(std::vector<std::string> &names, const std::string &name) {
    if(std::find(names.begin(),names.end(),name) == names.end()){
        names.push_back(name);
    }
}

void PythonEmitter::collectNames(const std::vector<std::shared_ptr<Member>> &members) {
    usedCapacities_.clear();
    varTypes_.clear();
    actionNames_.clear();
    for (const auto &member : members) {
        auto uses = std::dynamic_pointer_cast<CapacityUses>(member);
        if (uses) {
            for (const auto &capName : uses->capacities) {
                usedCapacities_.push_back(lastName(capName));
            }
        }
        auto act = std::dynamic_pointer_cast<SarlAction>(member);
        if (act) {
            actionNames_.push_back(act->name);
        }
    }
}

void PythonEmitter::emitMembers(const std::vector<std::shared_ptr<Member>> &members) {
    std::vector<std::shared_ptr<SarlField>> fields;
    fieldNames_.clear();
    for (const auto &member : members) {
        auto f = std::dynamic_pointer_cast<SarlField>(member);
        if (f) {
            fields.push_back(f);
            fieldNames_.push_back(f->name);
            std::string t = guessType(f->type, f->init);
            if (t.empty() && f->init) {
                t = typeOf(*f->init);
            }
            if (!t.empty()) {
                varTypes_[f->name] = normalizeType(t);
            }
        }
    }
    auto ctor = findConstructor(members);
    bool wroteMember = !fields.empty() || ctor;
    if (wroteMember) {
        emitFieldInit(fields, ctor);
    }
    for (const auto &member : members) {
        auto unit = std::dynamic_pointer_cast<BehaviourUnit>(member);
        if (unit) {
            blankLine();
            emitBehaviourUnit(*unit);
            wroteMember = true;
        }
        auto action = std::dynamic_pointer_cast<SarlAction>(member);
        if (action) {
            blankLine();
            emitAction(*action);
            wroteMember = true;
        }
    }
    if (!wroteMember) {
        line("pass");
    }
}

void PythonEmitter::emitAgent(const AgentDecl &agent) {
    // 1) gather the 'uses' list and the action names
    collectNames(agent.members);

    // 2) construct the "class HelloAgent(Agent, Lifecycle, Schedules, Logging):" line
    std::string base = "Agent";
    if (agent.superClass) {
        base = lastName(*agent.superClass);
    }
    std::string header = "class " + agent.name + "(" + base;
    for (std::string usedCap : usedCapacities_) {
        header += ", " + usedCap;
    }
    header += "):";
    line(header);

    // inherited 'uses' are only for name resolution; the header already inherits in Python
    const AgentDecl *parent = nullptr;
    if (agent.superClass) {
        auto it = agents_.find(lastName(*agent.superClass));
        if (it != agents_.end()) {
            parent = it->second;
        }
    }
    for (int depth = 0; parent && depth < 16; depth++) {
        for (const auto &member : parent->members) {
            auto uses = std::dynamic_pointer_cast<CapacityUses>(member);
            if (uses) {
                for (const auto &capName : uses->capacities) {
                    addUnique(usedCapacities_, lastName(capName));
                }
            }
        }
        if (!parent->superClass) {
            break;
        }
        auto it = agents_.find(lastName(*parent->superClass));
        parent = (it != agents_.end()) ? it->second : nullptr;
    }

    // 3) fields, constructor, handlers and actions
    indent_++;
    emitMembers(agent.members);
    indent_--;
}

void PythonEmitter::emitFieldInit(const std::vector<std::shared_ptr<SarlField>> &fields,const std::shared_ptr<SarlConstructor> & ctor) {
    std::string params = "self";
    if (ctor) {
        for (const auto &p : ctor->params) {
            params += ", " + mangle(p.name);
            if (p.defaultValue) {
                params += "=" + expr(*p.defaultValue);
            }
        }
    }
    blankLine();
    line("def __init__(" + params + "):");
    indent_++;
    line("super().__init__()");
    for (const auto &f : fields) {
        if (f->init) {
            line("self." + mangle(f->name) + " = " + initValue(f->type, *f->init));
        } else {
            line("self." + mangle(f->name) + " = " + defaultValue(f->type));
        }
    }
    if (ctor) {
        emitBlock(ctor->body);
    }
    indent_--;
}

void PythonEmitter::emitBehaviourUnit(const BehaviourUnit &unit){
    line("def on_" + lastName(unit.eventType) + "(self):");
    indent_++;
    if (unit.guard) {
        line("if " + expr(*unit.guard) + ":");
        indent_++;
        emitBlock(unit.body);
        indent_--;
    } else {
        emitBlock(unit.body);
    }
    indent_--;
}

void PythonEmitter::emitAction(const SarlAction &action) {
    std::string params = "self";
    for (const auto &p : action.params) {
        params += ", " + mangle(p.name);
        varTypes_[p.name] = normalizeType(lastName(p.type));
        if(p.defaultValue){
            params += "=" + expr(*p.defaultValue);
        }
    }
    line("def " + mangle(action.name) + "(" + params + "):");
    indent_++;
    if(action.body){
        emitBlock(*action.body);
    }else{
        line("pass");
    }
    indent_--;
}

static bool isStringExpr(const Expression &e) {
    if (dynamic_cast<const StringLiteral *>(&e)) {
        return true;
    }
    if (auto a = dynamic_cast<const AddSub *>(&e)) {
        if (a->op == "+") {
            return isStringExpr(*a->left) || isStringExpr(*a->right);
        }
    }
    return false;
}

std::string PythonEmitter::expr(const Expression &e) {
    if (auto id = dynamic_cast<const Identifier *>(&e)){
        std::string py = selfName(id->name);
        auto provider = registry_.findProvider(id->name,usedCapacities_);
        if(provider){
            const CapacityMember *m = registry_.findMember(*provider,id->name);
            if(m->kind == MemberKind::Method){
                py += "()"; // (killMe -> self.killMe())
            }
        }
        return py;
    }
    if (auto n = dynamic_cast<const IntLiteral *>(&e)){
        return std::to_string(n->value);
    }
    if (auto d = dynamic_cast<const DoubleLiteral *>(&e)) {
        return d->text;
    }
    if (auto a = dynamic_cast<const Assign *>(&e)){
        return expr(*a->target) + " = " + expr(*a->value);
    }
    if (auto a = dynamic_cast<const CompoundAssign *>(&e)){
        return expr(*a->target) + " " + a->op + " " + expr(*a->value);
    }
    if (auto c = dynamic_cast<const Comparison *>(&e)) {
        return operand(*c->left, 4, false) + " " + c->op + " " + operand(*c->right, 4, true);
    }
    if (auto a = dynamic_cast<const AddSub *>(&e)) {
        std::string l = operand(*a->left, 5, false);
        std::string r = operand(*a->right, 5, true);
        if (a->op == "+" && (isStringExpr(*a->left) || isStringExpr(*a->right))) {
            if (!isStringExpr(*a->left)) {
                l = "str(" + l + ")";
            }
            if (!isStringExpr(*a->right)) {
                r = "str(" + r + ")";
            }
        }
        return l + " " + a->op + " " + r;
    }
    if (auto s = dynamic_cast<const StringLiteral *>(&e)) {
        return "\"" + s->value + "\"";
    }
    if (auto m = dynamic_cast<const MulDiv *>(&e)) {
        return operand(*m->left, 6, false) + " " + m->op + " " + operand(*m->right, 6, true);
    }
    if (auto q = dynamic_cast<const Equality *>(&e)) {
        return operand(*q->left, 3, false) + " " + q->op + " " + operand(*q->right, 3, true);
    }
    if (auto n = dynamic_cast<const And *>(&e)) {
        return operand(*n->left, 2, false) + " and " + operand(*n->right, 2, true);
    }
    if (auto o = dynamic_cast<const Or *>(&e)) {
        return operand(*o->left, 1, false) + " or " + operand(*o->right, 1, true);
    }
    if (auto b = dynamic_cast<const BoolLiteral *>(&e)) {
        return b->value ? "True" : "False";
    }
    if (auto f = dynamic_cast<const FieldAccess *>(&e)) {
        std::string py = expr(*f->object) + "." + f->fieldName;
        auto id = dynamic_cast<const Identifier *>(f->object.get());
        if (id) {
            auto it = varTypes_.find(id->name);
            if (it != varTypes_.end()) {
                const CapacityMember *m = registry_.findMember(it->second, f->fieldName);
                if(m && m->kind == MemberKind::Method){
                    py += "()";
                }
            }
        }
        return py;
    }
    if (dynamic_cast<const Prefix *>(&e) || dynamic_cast<const Postfix *>(&e)) {
        throw std::runtime_error("unsupported: ++/-- inside an expression (use it as a statement)");
    }
    if (auto u = dynamic_cast<const Unary *>(&e)) {
        if (u->op == "!") {
            return "not " + operand(*u->right, 3, false);
        }
        return "-" + operand(*u->right, 7, false);
    }
    if (auto c = dynamic_cast<const Cast *>(&e)) {
        const std::string &t = c->type;
        std::string inner = expr(*c->left);
        if (t == "Integer" || t == "int" || t == "Long" || t == "long")
            return "int(" + inner + ")";
        if (t == "Double" || t == "double" || t == "Float" || t == "float") 
            return "float(" + inner + ")";
        if (t == "String") 
            return "str(" + inner + ")";
        if (t == "Boolean" || t == "boolean") 
            return "bool(" + inner + ")";
        return inner;
    }
    if (auto mc = dynamic_cast<const MethodCall *>(&e)) {
        return expr(*mc->object) + "." + mc->methodName + "(" + joinArgs(mc->args) + ")";
    }
    if (auto n = dynamic_cast<const New *>(&e)) {
        addUnique(usedClasses_, lastName(n->type));
        std::string args = joinArgs(n->args);
        return lastName(n->type) + "(" + args + ")";
    }
    if (auto call = dynamic_cast<const FunctionCall *>(&e)) {
        std::string args = joinArgs(call->args);
        if (call->closure) {
            const auto &stmts = call->closure->statements;
            std::string lambda;
            std::shared_ptr<ExpressionStatement> es;
            if (stmts.size() == 1) {
                es = std::dynamic_pointer_cast<ExpressionStatement>(stmts[0]);
            }
            if (es) {
                lambda = "lambda: " + expr(*es->expr);
            } else {
                std::string name = "_closure_" + std::to_string(++closureCounter_);
                std::vector<std::string> buf;
                auto *saved = capture_;
                capture_ = &buf;
                line("def " + name + "():");
                indent_++;
                emitBlock(*call->closure);
                indent_--;
                capture_ = saved;
                pending_.insert(pending_.end(), buf.begin(), buf.end());
                lambda = name;
            }
            if (!args.empty()) {
                args += ", ";
            }
            args += lambda;
        }
        return selfName(call->functionName) + "(" + args + ")";
    }
    if (auto r = dynamic_cast<const Range *>(&e)) {
        std::string l = operand(*r->left, 5, false);
        std::string h = operand(*r->right, 5, false);
        if (!r->exclusive) {
            if (auto lit = dynamic_cast<const IntLiteral *>(r->right.get())) {
                h = std::to_string(lit->value + 1);
            } else {
                h += " + 1";
            }
        }
        return "range(" + l + ", " + h + ")";
    }
    throw std::runtime_error(std::string("unsupported expression: ") + typeid(e).name());
}

void PythonEmitter::flushPending() {
    if (pending_.empty()) {
        return;
    }
    blankLine();
    for (const auto &p : pending_) {
        if (capture_) {
            capture_->push_back(p);
        } else {
            out_ << p << "\n";
        }
    }
    blankLine();
    pending_.clear();
}

void PythonEmitter::emitStatement(const Statement &stmt) {

    if (auto es = dynamic_cast<const ExpressionStatement *>(&stmt)) {
        // ExpressionStatement:
        const Expression &x = *es->expr;
        if (auto pre = dynamic_cast<const Prefix *>(&x)) {
            line(expr(*pre->right) + (pre->op == "++" ? " += 1" : " -= 1"));
            return;
        }
        if (auto post = dynamic_cast<const Postfix *>(&x)) {
            line(expr(*post->left) + (post->op == "++" ? " += 1" : " -= 1"));
            return;
        }

        std::string s = expr(*es->expr);
        flushPending();
        line(s);
        return;
    }
    if (auto d = dynamic_cast<const LocalVarDecl *>(&stmt)) {
        // LocalVarDecl:
        std::string s = initValue(d->type, *d->init);
        flushPending();
        line(mangle(d->name) + " = " + s);
        std::string t = guessType(d->type, d->init);
        if (t.empty()) {
            t = typeOf(*d->init);
        }
        if (!t.empty()) {
            varTypes_[d->name] = normalizeType(t);
        }
        return;
    }
    if (auto w = dynamic_cast<const WhileStatement *>(&stmt)) {
        line("while " + expr(*w->condition) + ":");
        indent_++;
        emitBlock(w->block);
        indent_--;
        return;
    }
    if (auto i = dynamic_cast<const IfStatement *>(&stmt)) {
        line("if " + expr(*i->condition) + ":");
        indent_++;
        emitBlock(i->thenBranch);
        indent_--;
        if (i->elseBranch) {
            line("else:");
            indent_++;
            emitBlock(*i->elseBranch);
            indent_--;
        }
        return;
    }

    if (auto r = dynamic_cast<const Return *>(&stmt)) {
        if (r->returnStatement) {
            std::string s = expr(*r->returnStatement);
            flushPending();
            line("return " + s);
        } else {
            line("return");
        }
        return;
    }
    if (auto f = dynamic_cast<const ForStatement *>(&stmt)) {
        std::string it = expr(*f->iterable);
        flushPending();
        line("for " + mangle(f->var) + " in " + it + ":");
        indent_++;
        emitBlock(f->body);
        indent_--;
        return;
    }

    if (dynamic_cast<const BreakStatement *>(&stmt)) {
        line("break");
        return;
    }

    if (dynamic_cast<const ContinueStatement *>(&stmt)) {
        line("continue");
        return;
    }
    throw std::runtime_error(std::string("unsupported statement: ") + typeid(stmt).name());
}

void PythonEmitter::emitBlock(const Block &block) {
    // there is no empty body in python so we'll have to at least put the keyword pass in there !
    if (block.statements.empty()) {
        line("pass");
        return;
    }
    for (const auto &stmt : block.statements) {
        emitStatement(*stmt);
    }
}

void PythonEmitter::emit(const FileToBeCompiled &file) {
    usedClasses_.clear();
    std::vector<std::string> body;
    capture_ = &body;
    agents_.clear();
    for (const auto &type : file.types) {
        auto a = std::dynamic_pointer_cast<AgentDecl>(type);
        if (a) {
            agents_[a->name] = a.get();
        }
    }
    userCapacities_.clear();
    for (const auto &type : file.types) {
        auto c = std::dynamic_pointer_cast<CapacityDecl>(type);
        if (c) {
            auto &methods = userCapacities_[c->name];
            for (const auto &member : c->members) {
                auto a = std::dynamic_pointer_cast<SarlAction>(member);
                if (a) {
                    methods.push_back(a->name);
                }
            }
        }
    }

    std::string mainAgent;
    bool mainHasInit = false;
    for (const auto &type : file.types) {
        auto event = std::dynamic_pointer_cast<EventDecl>(type);
        if (event) {
            blankLine();
            emitEvent(*event);
            continue;
        }
        auto agent = std::dynamic_pointer_cast<AgentDecl>(type);
        if (agent) {
            blankLine();
            emitAgent(*agent);
            if (mainAgent.empty() || (!mainHasInit && hasInitialize(*agent))) {
                mainAgent = agent->name;
                mainHasInit = hasInitialize(*agent);
            }
            continue;
        }
        
        auto capacity = std::dynamic_pointer_cast<CapacityDecl>(type);
        if (capacity) {
            blankLine();
            emitCapacity(*capacity);
            continue;
        }
        auto skill = std::dynamic_pointer_cast<SkillDecl>(type);
        if (skill) {
            blankLine();
            emitSkill(*skill);
            continue;
        }
        auto behavior = std::dynamic_pointer_cast<BehaviorDecl>(type);
        if (behavior) {
            blankLine();
            emitBehavior(*behavior);
            continue;
        }
        throw std::runtime_error(std::string("unsupported top-level type: ") + typeid(*type).name());
    }

    if (!mainAgent.empty()) {
        blankLine();
        line("if __name__ == \"__main__\":");
        indent_++;
        line("run(" + mainAgent + ")");
        indent_--;
    }

    capture_ = nullptr;
    emitImports(file);
    for (const auto &l : body) {
        out_ << l << "\n";
    }

}

std::string PythonEmitter::selfName(const std::string &name){
    auto provider = registry_.findProvider(name,usedCapacities_);
    if (std::find(fieldNames_.begin(), fieldNames_.end(), name) != fieldNames_.end()) {
        return "self." + mangle(name);
    }
    if (std::find(actionNames_.begin(), actionNames_.end(), name) != actionNames_.end()) {
        return "self." + mangle(name);
    }
    for (const auto &capName : usedCapacities_) {
        auto it = userCapacities_.find(capName);
        if (it != userCapacities_.end() &&
            std::find(it->second.begin(), it->second.end(), name) != it->second.end()) {
            return "self." + mangle(name);
        }
    }
    if (name == "setSkill") {
        return "self.setSkill";
    }
    if(!provider){
        return mangle(name);
    }
    return "self." + mangle(name);
}

void PythonEmitter::emitCapacity(const CapacityDecl &cap) {
    std::string bases;
    for (const auto &s : cap.superTypes) {
        if (!bases.empty()) {
            bases += ", ";
        }
        bases += lastName(s);
    }
    if (bases.empty()) {
        bases = "Capacity";
    }
    line("class " + cap.name + "(" + bases + "):");
    indent_++;
    bool wrote = false;
    for (const auto &member : cap.members) {
        auto action = std::dynamic_pointer_cast<SarlAction>(member);
        if (!action) {
            continue;
        }
        std::string params = "self";
        std::string callArgs;
        for (const auto &p : action->params) {
            params += ", " + mangle(p.name);
            if (p.defaultValue) {
                params += "=" + expr(*p.defaultValue);
            }
            if (!callArgs.empty()) {
                callArgs += ", ";
            }
            callArgs += mangle(p.name);
        }
        blankLine();
        line("def " + mangle(action->name) + "(" + params + "):");
        indent_++;
        line("return self._skill(" + cap.name + ")." + mangle(action->name) + "(" + callArgs + ")");
        indent_--;
        wrote = true;
    }
    if (!wrote) {
        line("pass");
    }
    indent_--;
}

void PythonEmitter::emitSkill(const SkillDecl &skill) {
    collectNames(skill.members);
    std::vector<std::string> bases;
    bases.push_back(skill.superClass ? lastName(*skill.superClass) : "Skill");
    for (const auto &i : skill.interfaces) {
        addUnique(bases, lastName(i));
    }
    for (const auto &c : usedCapacities_) {
        addUnique(bases, c);
    }
    std::string header = "class " + skill.name + "(";
    for (size_t i = 0; i < bases.size(); i++) {
        if (i > 0) {
            header += ", ";
        }
        header += bases[i];
    }
    header += "):";
    line(header);
    indent_++;
    emitMembers(skill.members);
    indent_--;
}

void PythonEmitter::emitBehavior(const BehaviorDecl &behavior) {
    collectNames(behavior.members);
    std::string header = "class " + behavior.name + "(";
    header += behavior.superClass ? lastName(*behavior.superClass) : "Behavior";
    for (const auto &c : usedCapacities_) {
        header += ", " + c;
    }
    header += "):";
    line(header);
    indent_++;
    emitMembers(behavior.members);
    indent_--;
}

void PythonEmitter::emitEvent(const EventDecl& ev) {
    std::string base = "Event";
    if (ev.superClass) {
        base = lastName(*ev.superClass);
    }
    line("class " + ev.name + "(" + base + "):");
    indent_++;
    fieldNames_.clear();
    actionNames_.clear();
    usedCapacities_.clear();
    varTypes_.clear();
    std::vector<std::shared_ptr<SarlField>> fields;
    for (const auto &member : ev.members) {
        auto f = std::dynamic_pointer_cast<SarlField>(member);
        if (f) {
            fields.push_back(f);
            fieldNames_.push_back(f->name);
        }
    }
    auto ctor = findConstructor(ev.members);
    if (fields.empty() && !ctor) {
        line("pass");
    } else {
        emitFieldInit(fields, ctor);
    }
    indent_--;
}



void PythonEmitter::emitImports(const FileToBeCompiled &file) {
    std::vector<std::string> names = {"Agent"};
    std::vector<std::string> declared;

    // pass 0: gather declared events
    for (const auto &type : file.types) {
        auto event = std::dynamic_pointer_cast<EventDecl>(type);
        if(event){
            addUnique(declared, event->name);
        }
    }
    if (!declared.empty()) {
        addUnique(names, "Event");
    }

    std::vector<std::string> declaredCaps;
    for (const auto &type : file.types) {
        auto cap = std::dynamic_pointer_cast<CapacityDecl>(type);
        if (cap) {
            addUnique(declaredCaps, cap->name);
        }
    }
    if (!declaredCaps.empty()) {
        addUnique(names, "Capacity");
    }

    for (const auto &type : file.types) {
        if (std::dynamic_pointer_cast<SkillDecl>(type)) {
            addUnique(names, "Skill");
        }
        if (std::dynamic_pointer_cast<BehaviorDecl>(type)) {
            addUnique(names, "Behavior");
        }
    }

    // 1. pass: event types
    for (const auto &type : file.types) {
        auto agent = std::dynamic_pointer_cast<AgentDecl>(type);
        if (!agent) continue;
        for (const auto &member : agent->members) {
            auto unit = std::dynamic_pointer_cast<BehaviourUnit>(member);
            if (unit) {
                std::string ev = lastName(unit->eventType);
                if (std::find(declared.begin(), declared.end(), ev) == declared.end()) {
                    addUnique(names, ev);
                }
            }
        }
    }

    // 2. pass: capacities that come with "uses" (agents, skills and behaviors)
    for (const auto &type : file.types) {
        const std::vector<std::shared_ptr<Member>> *members = nullptr;
        if (auto a = std::dynamic_pointer_cast<AgentDecl>(type)) {
            members = &a->members;
        } else if (auto s = std::dynamic_pointer_cast<SkillDecl>(type)) {
            members = &s->members;
        } else if (auto b = std::dynamic_pointer_cast<BehaviorDecl>(type)) {
            members = &b->members;
        }
        if (!members) continue;
        for (const auto &member : *members) {
            auto uses = std::dynamic_pointer_cast<CapacityUses>(member);
            if (uses) {
                for (const auto &cap : uses->capacities) {
                    std::string capName = lastName(cap);
                    if (std::find(declaredCaps.begin(), declaredCaps.end(), capName) == declaredCaps.end()) {
                        addUnique(names, capName);
                    }
                }
            }
        }
    }

    for (const auto &c : usedClasses_) {
        if (registry_.find(c)) {
            addUnique(names, c);
        }
    }

    names.push_back("run");

    std::string text = "from sarl_runtime import ";
    for (size_t i = 0; i < names.size(); i++) {
        if (i > 0) {
            text += ", ";
        }
        text += names[i];
    }
    line(text);
}
