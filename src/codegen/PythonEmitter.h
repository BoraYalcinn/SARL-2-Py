#pragma once 
#include <ostream>
#include <string>
#include <vector>

#include "ast/node.h"
#include "semantics/CapacityRegistry.h"
/*



*/


class PythonEmitter{

    public:
        PythonEmitter(std::ostream &out, const CapacityRegistry &registry);
        
        void emit(const FileToBeCompiled &file);
        void emitAgent(const AgentDecl &agent);

    private:
        std::ostream &out_;
        const CapacityRegistry &registry_;
        int indent_ = 0;
        std::vector<std::string> usedCapacities_;

        void line(const std::string &text);
        void blankLine();

};