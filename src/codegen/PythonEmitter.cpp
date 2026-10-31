#include "codegen/PythonEmitter.h"

PythonEmitter::PythonEmitter(std::ostream &out, const CapacityRegistry &registry) : out_(out),registry_(registry){}


void PythonEmitter::line(const std::string &text) {
    out_ << std::string(indent_ * 4, ' ') << text << "\n";
}

void PythonEmitter::blankLine() {
    out_ << "\n";
}

void PythonEmitter::emit(const FileToBeCompiled &file){
    line("class Test: ");
    indent_++;
    line("pass"),
    indent_--;
}