#include "codegen/PythonEmitter.h"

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
}

void PythonEmitter::emit(const FileToBeCompiled &file) {
    for (const auto &type : file.types) {
        auto agent = std::dynamic_pointer_cast<AgentDecl>(type);
        if (agent) {
            emitAgent(*agent);
        }
    }
}