#include "codegen/PythonEmitter.h"

/*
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

PythonEmitter::PythonEmitter(std::ostream &out, const CapacityRegistry &registry) : out_(out),registry_(registry){}


void PythonEmitter::line(const std::string &text) {
    out_ << std::string(indent_ * 4, ' ') << text << "\n";
}

void PythonEmitter::blankLine() {
    out_ << "\n";
}

static std::string lastName(const QualifiedName &name){
    return name.qualifiedName.back();
}

void PythonEmitter::emitAgent(const AgentDecl &agent) {
    // 1) gather agent's uses list
    usedCapacities_.clear();
    for (const auto &member : agent.members) {
        auto uses = std::dynamic_pointer_cast<CapacityUses>(member);
        if (uses) {
            for(QualifiedName capName : uses->capacities){
                usedCapacities_.push_back(lastName(capName));
            }
        }
    }

    // 2) construct the "class HelloAgent(Agent, Lifecycle, Schedules, Logging):" line 
    std::string header = "class " + agent.name + "(Agent";
    for(std::string usedCap : usedCapacities_){
        header += ", " + usedCap; 
    }
    header += "):";
    line(header);

    indent_++;
    for(const auto &member : agent.members){
        auto unit = std::dynamic_pointer_cast<BehaviourUnit>(member);
        if(unit){
            blankLine();
            emitBehaviourUnit(*unit);
        }
    }
}

void PythonEmitter::emitBehaviourUnit(const BehaviourUnit &unit){
    line("def on_" + lastName(unit.eventType) + "(self):");
    indent_++;
    emitBlock(unit.body);
    indent_--;
}

std::string PythonEmitter::expr(const Expression &e) {
    if (auto id = dynamic_cast<const Identifier *>(&e)){
        return id->name;
    }
    if (auto n = dynamic_cast<const IntLiteral *>(&e)){
        return std::to_string(n->value);
    }
    if (auto a = dynamic_cast<const Assign *>(&e)){
        return expr(*a->target) + " = " + expr(*a->value);
    }
    if (auto s = dynamic_cast<const StringLiteral *>(&e)) {
        return "\"" + s->value + "\"";
    }
    return "<unsupported>";
}

void PythonEmitter::emitStatement(const Statement &stmt) {
    if (auto es = dynamic_cast<const ExpressionStatement *>(&stmt)) {
        line(expr(*es->expr));
        return;
    }
    line("pass  # unsupported statement");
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
    for (const auto &type : file.types) {
        auto agent = std::dynamic_pointer_cast<AgentDecl>(type);
        if (agent) {
            emitAgent(*agent);
        }
    }
}