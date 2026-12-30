#include <fstream>
#include <iostream>

#include "antlr4-runtime.h"
#include "SARLLexer.h"
#include "SARLParser.h"
#include "ast/ASTBuilder.h"
#include "ast/ASTPrinter.h"
#include "semantics/NameMangler.h"
#include "semantics/CoreApi.h"
#include "semantics/CapacityRegistry.h"
#include "codegen/PythonEmitter.h"

/*
AI use: none in the code. Written by me; Claude only answered conceptual questions (see README, "Use of AI").
*/

int main(int argc, char **argv) {
  if (argc < 2) {
    std::cerr << "usage: sarl2py <input.sarl>\n";
    return 1;
  }

  std::ifstream in(argv[1]);
  if (!in) {
    std::cerr << "cannot open " << argv[1] << "\n";
    return 1;
  }

  antlr4::ANTLRInputStream input(in);
  SARLLexer lexer(&input);
  antlr4::CommonTokenStream tokens(&lexer);
  SARLParser parser(&tokens);

  SARLParser::FileToBeCompiledContext *tree = parser.fileToBeCompiled();
  if (parser.getNumberOfSyntaxErrors() > 0) {
    return 1;
  }

  ASTBuilder builder;
  FileToBeCompiled file = std::any_cast<FileToBeCompiled>(builder.visit(tree));

  CapacityRegistry reg;
  registerCoreApi(reg);
  PythonEmitter emitter(std::cout, reg);
  try {
      emitter.emit(file);
  } catch (const std::exception &err) {
    std::cerr << "error: " << err.what() << "\n";
    return 1;
  }
  return 0;
}
