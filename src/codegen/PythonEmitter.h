#pragma once
#include <ostream>
#include <string>
#include <vector>

#include "ast/node.h"
#include "semantics/CapacityRegistry.h"
#include <map>
/*

PythonEmitter.h is a file that is essential for our project !

    its role plays a crucial role since it is the last step to be taken in our pipeline to generate our python code ! SARL -> parse tree -> AST -> (this) -> Python.
it walks the AST buily by ASTBuilder which we simply wrote thanks to ANTLR and writes Python text to an output stream which later will be executed as a python code

    Input: a FileToBeCompiled so far in our case it is the hello.sarl  (see ast/node.h) and a CapacityRegister.
    Output : Python code written to the std::ostream given in the constructor.

State kept between calls
    indent_ -> current indentation level (its really important since indentation plays a crucial role in python)
    usedCapacities -> Python code written to the std::ostream given in the constructor.


you guys might also ask why are we writing a seperate class (and not emit inside every AST node) ?
    The AST stays as plain data structure. If we add another target language (for example SARL -> C,C#) we write a second emitter and never touch the AST.
so long story short this design choice makes out project more flexible extendable and more future compatible !

Limits (for now !)
    since my cope for now is only limited to hello.sarl only one agent with the 'uses' and event handlers

*/

/*** 
AI use: written by me but most of the snippets suggested by Claude  in a web chat are used, adapted and tested by me (see README, "Use of AI").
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
        std::map<std::string, std::vector<std::string>> userCapacities_;
        std::vector<std::string> fieldNames_;
        std::vector<std::string> *capture_ = nullptr;
        std::vector<std::string> pending_;
        int closureCounter_ = 0;
        std::map<std::string, std::string> varTypes_;
        std::vector<std::string> usedClasses_;
        std::vector<std::string> actionNames_;
        std::map<std::string, const AgentDecl *> agents_;

        void line(const std::string &text);
        void blankLine();
        void emitBehaviourUnit(const BehaviourUnit &unit);
        std::string expr(const Expression &e);
        void emitBlock(const Block &block);
        void emitStatement(const Statement &stmt);
        std::string selfName(const std::string &name);
        void emitImports(const FileToBeCompiled &file);
        void emitEvent(const EventDecl& ev);
        void emitCapacity(const CapacityDecl &cap);
        void flushPending();
        std::string operand(const Expression &child, int parentPrec, bool isRight);
        void emitAction(const SarlAction &action);
        void emitFieldInit(const std::vector<std::shared_ptr<SarlField>> &fields,const std::shared_ptr<SarlConstructor> &ctor);
        std::string joinArgs(const std::vector<std::shared_ptr<Expression>> &args);
        void collectNames(const std::vector<std::shared_ptr<Member>> &members);
        void emitMembers(const std::vector<std::shared_ptr<Member>> &members);
        void emitSkill(const SkillDecl &skill);
        void emitBehavior(const BehaviorDecl &behavior);
        std::string typeOf(const Expression &e);
        std::string initValue(const std::optional<QualifiedName> &declared, const Expression &init);
};
