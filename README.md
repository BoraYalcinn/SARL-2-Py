<p align="center">
  <img align="middle" src="docs/images/SARL-logo.png" height="110" alt="SARL">
  <img align="middle" src="docs/images/arrow.svg" height="60" alt="to">
  <img align="middle" src="docs/images/PY-logo.png" height="110" alt="Python">
</p>
 

 
<p align="center"><b>A transpiler from SARL to readable Python</b></p>
 
A transpiler from [SARL](http://www.sarl.io) (an agent-oriented language that compiles
to Java) to readable Python. SY48 project, UTBM.

```
agent HelloAgent {
    uses Logging
    uses Lifecycle
    on Initialize {
        info("Hello World!")
        killMe
    }
}
```

becomes

```python
from sarl_runtime import Agent, Initialize, Logging, Lifecycle, run

class HelloAgent(Agent, Logging, Lifecycle):

    def on_Initialize(self):
        self.info("Hello World!")
        self.killMe()

if __name__ == "__main__":
    run(HelloAgent)
```

## Use of AI

I used Claude (the claude.ai chat in a web browser) as a tutor while building this project. It explained concepts (ANTLR, visitors, operator precedence, type conversion), answered my questions about transpilers, architecure and about the course material, and suggested code snippets. The chat was never connected to this repository so I typed, adapted and tested the code myself, and the design decisions (scope, what to cut, how to test) are mine. Boilerplate, parts of this readme and some of the parts in docs/ were drafted with Claude and by me.

Because the snippets were discussed in a conversation and then adapted, I couldn't keep a line-by-line record of which lines came from Claude. Instead, every source file starts with a comment in the beginning disclosing the use of AI.

But then again this was a project I've made and given by my professor so that I can learn how a transpiler works. So I tried my best to avoid relying on AI
as much as possible and when I did I used as a source to learn and ask questions rather making the AI do the work. I must say I've learned a lot about transpiler & compilers through this course and the project !

## How it works

```
.sarl  ->  ANTLR lexer/parser  ->  ASTBuilder  ->  PythonEmitter  ->  .py
                (parse tree)         (AST)        (+ registry of the
                                                    SARL library)
```

The generated code imports a small runtime, `src/runtime_template/sarl_runtime.py`
(`Agent`, `Event`, `Logging`, `Schedules`, `Lifecycle`, `AtomicInteger`, ...), so that
capabilities without a Python equivalent are written once. A construct the emitter
does not know stops the transpiler with `error: unsupported ...` on stderr and exit code 1
instead of guessing (the list is in `docs/subset.md`, section "Errors").


the exact list of what is supported is in [`docs/subset.md`](docs/subset.md).

## What is supported

- `agent` with fields, constructor, `def` actions and `on Event [guard]` handlers
- `event`, `capacity`, `skill`, `behavior`, `extends`, `uses`
- `var` / `val`, assignment, compound assignment (`+=` ...), `++` / `--` as statements
- `if` / `else`, `while`, `for (i : a..b)` and `a..<b`, `break`, `continue`, `return`
- arithmetic, comparison and logical operators, unary `!` and `-`, string `+`
- closures, `new`, method calls, field access
- type conversion: explicit casts (`x as Double`), decimal literals, widening of typed
  declarations, a compile error for narrowing without a cast

Not supported (see `docs/subset.md`): lists and maps, `switch`, `try`/`catch`, modifiers
and annotations, `null` / `this` / `super`, and the multi-agent runtime (event bus,
`emit`, `spawn`).

## Build

Requirements: a C++17 compiler, CMake, Java (for the ANTLR tool), Python 3. The
first configure downloads the ANTLR C++ runtime.

```bash
cmake -S . -B build
cmake --build build
```

The grammar (`grammar/SARL.g4`) is turned into a lexer, parser and visitor during
the build, and again whenever it changes.

## Use

```bash
./build/sarl2py examples/hello.sarl > hello.py
PYTHONPATH=src/runtime_template python3 hello.py
```

## Test

```bash
bash tests/integration/run.sh
```

Every `tests/integration/inputs/*.sarl` is transpiled and compared with
`tests/integration/expected/<name>.py`; each line prints `PASS` or `FAIL`. The same
script runs in GitHub Actions after the build on every push and pull request.
To add a test, write the `.sarl` file, check the output by eye, then save it as
the expected file:

```bash
./build/sarl2py tests/integration/inputs/name.sarl > tests/integration/expected/name.py
```

## Project layout

```
grammar/SARL.g4                 the language (ANTLR grammar)
src/ast/                        AST nodes, parse tree -> AST, AST printer
src/semantics/                  registry of the SARL library, name mangling
src/codegen/PythonEmitter.*     AST -> Python
src/runtime_template/           sarl_runtime.py, imported by the generated code
src/main.cpp                    command line
tests/integration/              input / expected pairs and run.sh
examples/                       sample SARL programs
docs/                           subset.md
```

