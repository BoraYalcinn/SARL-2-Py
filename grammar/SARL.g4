/*

- Parser Rules are written in lowercase letters and Lexer Rules are written in capital

- What Lexer Rule does is for divides the syntax into tokens for etc.
    -> agent HelloAgent { } divides into the tokens 'agent' keyword and IDENTIFIER("HelloAgent")...

- What Parser Rule does is it takes tokens and matches it with the corresponding thing from the grammar we wrote for etc.
    -> program: statement* EOF;
       statement: 'agent' IDENTIFIER '{' '}';   
       // here a statement is a Parser Rule saying that a statement is constructed by a 'agent' keyword + IDENTIFIER + open curly bracelet + close curly bracelet
       // program is also another Paser Rule saying that a program after a zero or more statements its EOF(End Of File).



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
INT: [0-9]+;
STRING: '"' (~["\\] | '\\' .)* '"';
IDENTIFIER: [a-zA-Z_][a-zA-Z0-9_]*;


// ignore white space
WS: [ \t\r\n] + -> skip; 

//------------------------------------
// PARSER RULES
//------------------------------------
// The order is really important here
expression
    : primary                                                            # primaryExpr
    | expression '.' IDENTIFIER '(' (expression (',' expression)*)? ')'  # methodCall
    | expression '.' IDENTIFIER                                          # fieldAccess
    | expression op=('*'|'/') expression                                 # mulDiv
    | expression op=('+'|'-') expression                                 # addSub
    | expression op=('<'|'>'|'<='|'>=') expression                       # comparison
    | expression op=('=='|'!=') expression                               # equality
    | expression '&&' expression                                         # and
    | expression '||' expression                                         # or
    | <assoc=right> target=expression '=' value=expression               # assign
    ;

primary
    : IDENTIFIER
    | INT
    | STRING
    | 'true' | 'false'
    | '(' expression ')'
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
    : 'for' '(' var=IDENTIFIER ':' type=qualifiedName ')' body=block
    ;

blockStatement
    : localVarDecl
    | expression ';'?
    | ifStatement
    | whileStatement
    | forStatement
    | returnStatement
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
        '{' eventMember* '}' 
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


