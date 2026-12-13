/*

- Parser Rules are written in lowercase letters and Lexer Rules are written in capital

- What Lexer Rule does is for divides the syntax into tokens for etc.
    -> agent HelloAgent { } divides into the tokens 'agent' keyword and IDENTIFIER("HelloAgent")...

- What Parser Rule does is it takes tokens and matches it with the corresponding thing from the grammar we wrote for etc.
    -> program: statement* EOF;
       statement: 'agent' IDENTIFIER '{' '}';
       // here a statement is a Parser Rule saying that a statement is constructed by a 'agent' keyword + IDENTIFIER + open curly bracelet + close curly bracelet
       // program is also another Paser Rule saying that a program after a zero or more statements its EOF(End Of File).

Why did I choose ANTLR?

    There are many other parser generators out there, like yacc/bison, or one could even
hand-write a parser. The reason I chose ANTLR as my parser generator is that it was, I think,
the most practical and easy to use among the alternatives. Let's go over some of the reasons
why I chose ANTLR.

1 - Declarative grammar (less boilerplate)

    One of the reasons I chose ANTLR as my parser generator is that it produces much less
boilerplate compared to its competitors, and compared to a parser I would have had to
implement by hand. As you can see from this *.g4 file, we are writing a declarative grammar,
which is really simple to write — it was actually quite straightforward to translate from
SARL's official grammar, which is written in the Xtext format (since SARL was built in Eclipse).
We just define everything declaratively in this grammar file, and ANTLR generates a lexer,
parser, and visitor for us.

2 - The ALL(*) algorithm

    Classic LL parsers don't directly support left-recursive rules — so if we were to write a
rule like "expression : expression '+' expression", it would enter an infinite loop. To prevent
this, we would normally have to rewrite the grammar from scratch to eliminate left recursion.
Thanks to ANTLR's ALL(*) algorithm, we don't need to do any of that.

3 - Visitor pattern support is generated automatically

    ANTLR makes things extra easy for us by generating the virtual visitor functions, which
then lets us write the ASTBuilder with much less effort.

4 (BONUS) - ANTLR supports other target languages too

    Even though it doesn't really matter in our case, ANTLR isn't tied to a specific output
language, which makes it much more flexible for anyone who wants to experiment with it.
*/

grammar SARL;

//------------------------------------
// LEXER RULES
//------------------------------------
PLUS: '+';
MINUS: '-';
DIV: '/';
MULT: '*';

PACKAGE: 'package';
IMPORT: 'import';
EXTENDS: 'extends';

BOOL: 'true' | 'false';
DOUBLE: [0-9]+ '.' [0-9]+;
INT: [0-9]+;
STRING: '"' (~["\\] | '\\' .)* '"';
IDENTIFIER: [a-zA-Z_][a-zA-Z0-9_]*;


// ignore white space
WS: [ \t\r\n] + -> skip;
// ignore and skip comments
LINE_COMMENT: '//' ~[\r\n]* -> skip;
BLOCK_COMMENT: '/*' .*? '*/' -> skip;

//------------------------------------
// PARSER RULES
//------------------------------------
// The order (presence) is really important here
expression
    : IDENTIFIER '(' (expression (',' expression)*)? ')' closure?                               # functionCall
    | primary                                                                                   # primaryExpr
    | expression '.' IDENTIFIER '(' (expression (',' expression)*)? ')'                         # methodCall
    | expression '.' IDENTIFIER                                                                 # fieldAccess
    | expression op=('++'|'--')                                                                 # prefix
    | op=('++'|'--') expression                                                                 # postfix
    | op=('!'|'-') expression                                                                   # unary
    | expression 'as' type=qualifiedName                                                        # cast 
    | expression op=('%'|'*'|'/') expression                                                    # mulDiv
    | expression op=('+'|'-') expression                                                        # addSub
    | expression op=('..'|'..<') expression                                                     # range
    | expression op=('<'|'>'|'<='|'>=') expression                                              # comparison
    | expression op=('=='|'!=') expression                                                      # equality
    | expression '&&' expression                                                                # and
    | expression '||' expression                                                                # or
    | <assoc=right> target=expression '=' value=expression                                      # assign
    | <assoc=right> target=expression op=('+='|'-='|'*='|'/='|'%=') value=expression            # compoundAssign
    | 'new' qualifiedName '(' (expression (',' expression)*)? ')'                               # newExpr
    ;

primary
    : IDENTIFIER
    | INT
    | DOUBLE
    | STRING
    | 'true' | 'false'
    | '(' expression ')'
    ;

closure
    : '[' blockStatement* ']'
    ;


fileToBeCompiled
    : packageDecl? importDecl* topLevelType* EOF
    ;

packageDecl
    : 'package' qualifiedName ';'?
    ;

importDecl
    : 'import' qualifiedName ';' ?
    ;

qualifiedName
    : IDENTIFIER ('.' IDENTIFIER)*
    ;

param
    : name=IDENTIFIER ':' type=qualifiedName ('=' defaultValue=expression)?
    ;

block
    : '{' blockStatement* '}'
    ;

ifStatement
    : 'if' '(' condition=expression ')' thenBranch=block ('else' elseBranch=block)?
    ;

whileStatement
    : 'while' '(' condition=expression ')' body=block
    ;

forStatement
    : 'for' '(' var=IDENTIFIER ':' iterable=expression ')' body=block
    ;

blockStatement
    : localVarDecl
    | expression ';'?
    | ifStatement
    | whileStatement
    | forStatement
    | breakStatement
    | continueStatement
    | returnStatement
    ;

breakStatement    
    : 'break' ';'? 
    ;

continueStatement 
    : 'continue' ';'? 
    ;

localVarDecl
    : ('var' | 'val') name=IDENTIFIER (':' type=qualifiedName)? '=' init=expression ';'?
    ;

returnStatement
    : 'return' expression? ';'?
    ;
    
// sarl classes

topLevelType
    : eventDecl
    | agentDecl
    | capacityDecl
    | skillDecl
    | behaviorDecl
    ;

skillMember
    : capacityUses
    | requiredCapacities
    | sarlField
    | sarlConstructor
    | sarlAction block
    ;

behaviorMember
    : behaviorUnit
    | capacityUses
    | requiredCapacities
    | sarlField
    | sarlConstructor
    | sarlAction block
    ;

eventDecl
    : 'event' name=IDENTIFIER ('extends' superClass=qualifiedName) ?
        ( '{' eventMember* '}' )?
    ;

agentDecl
    : 'agent' name=IDENTIFIER ('extends' superClass=qualifiedName) ?
        '{' agentMember* '}'
    ;

capacityDecl
    : 'capacity' name=IDENTIFIER
      ('extends' superTypes+=qualifiedName (',' superTypes+=qualifiedName)*)?
      '{' capacityMember* '}'
    ;

skillDecl
    : 'skill' name=IDENTIFIER
      ('extends' superClass=qualifiedName)?
      ('implements' interfaces+=qualifiedName (',' interfaces+=qualifiedName)*)?
      '{' skillMember* '}'
    ;

behaviorDecl
    : 'behavior' name=IDENTIFIER ('extends' superClass=qualifiedName) ?
        '{' behaviorMember* '}'
    ;

// class members

sarlField
    : ('var' | 'val') name=IDENTIFIER (':' type=qualifiedName)? ('=' init=expression)? ';'?
    ;

sarlConstructor
    : 'new' '(' (param (',' param)*)? ')' block
    ;

sarlAction
    : 'def' name=IDENTIFIER '(' (param (',' param)*)? ')' (':' returnType=qualifiedName)?
    ;

behaviorUnit
    : 'on' eventType=qualifiedName ('[' guard=expression ']')?
      block
    ;

capacityUses
    : 'uses' capacities+=qualifiedName (',' capacities+=qualifiedName)* ';'?
    ;

requiredCapacities
    : 'requires' capacities+=qualifiedName (',' capacities+=qualifiedName)* ';'?
    ;


eventMember
    : sarlField
    | sarlConstructor
    ;

agentMember
    : behaviorUnit
    | capacityUses
    | requiredCapacities
    | sarlField
    | sarlConstructor
    | sarlAction block
    ;

capacityMember
    : sarlAction ';' ?
    ;
