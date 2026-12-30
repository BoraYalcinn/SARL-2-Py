#include "NameMangler.h"
#include <unordered_set>
/*
AI use: none in the code. Written by me; Claude only answered conceptual questions (see README, "Use of AI").
*/
static const std::unordered_set<std::string> PYTHON_KEYWORDS = {
    "False", "None", "True" ,"and", "as" ,"assert", "async","await", "break", "class", "continue", "def", "del", "elif", "else",
    "except", "finally", "for", "from", "global", "if", "import", "in", "is", "lambda", "nonlocal", "not", "or", "pass", "raise",
    "return", "try", "while", "with", "yield"
};

std::string mangle(const std::string &name) {
    // 1) does the keyword is inside PYTHON_KEYWORDS
    if(PYTHON_KEYWORDS.count(name) > 0){
        return name+"_";
    }else{
        return name;
    }
}
