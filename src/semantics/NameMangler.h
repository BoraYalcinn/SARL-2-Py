#pragma once
#include <string>

/*

NameMangler is a important file beacuse when we are translating our code from SARL -> Python there will be keywords that are named
differently in each programming language for instance the in(2000) in SARL will have to be converted into in_(2000) in Python and 
thus this cpp and h file contains a single function which the emitter will call every single time when its writing a name.

the list of keywords that we'll store inside a unordered set are:
        False None True and as assert async await break class continue def del elif else
    except finally for from global if import in is lambda nonlocal not or pass raise
    return try while with yield

And you may ask why we are using an unordered_set because we are simply asking the question does this name exists in the list of keywords 
in python and unordered sets are the most natural and best fitting data structures for that specific case. (since it doesn't have an order 
and searches the words in a mixed hash table with the O(1) average time complexity)

TL:DR =  Renames SARL identifiers that are reserved words in Python (e.g. `in` -> `in_`).

why mangle ? 
    "Mangling" means deliberately distorting a name in a systematic, repeatable way so that
the target system accepts it. Here, `in` (reserved in Python) becomes `in_`.

*/

/*
AI use: none in the code. Written by me; Claude only answered conceptual questions (see README, "Use of AI").
*/
std::string mangle(const std::string &name);