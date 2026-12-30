
<h1 align="center">SARL → Python: supported subset</h1>
Legend: `[x]` works (checked by hand or by an integration test), `[~]` partly
works, `[ ]` not done. Tick items as they land and add the integration test
that proves each one. Integration tests today (19): `hello`, `countdown`, `mini`,
`ops`, `actions`, `loop_extends`, `guard`, `constructor`, `capacity_skill`,
`behavior`, `for_range`, `unary`, `compound`, `incdec`, `break_continue`, `cast`,
`double`, `conversions`, `defaults` (`tests/integration/`).
 
Source of truth for the counts below: `grammar/SARL.g4` (every labelled
alternative and rule), `src/ast/ASTBuilder.cpp` and `src/codegen/PythonEmitter.cpp`.
 

 
---
## A. Works today
 
### Structure
- [x] `package` / `import` (parsed, ignored: Python needs no package)
- [x] `agent X { ... }` → `class X(Agent, <capacities>)`
- [x] `uses Cap1, Cap2` → added as base classes
- [x] `requires ...` (parsed, no effect on the output)
- [x] `on Event { ... }` → `def on_Event(self)`
- [x] `event X`, `event X extends Y`
- [x] `agent X extends Y` → `class X(Y, <capacities>)`; `uses` of `Y` are inherited for
      name resolution (see known limits for fields and actions)
- [x] an agent with an empty body gets `pass`
- [x] the agent passed to `run(...)` is the first one with `on Initialize`
      (the first agent if none has it)
- [x] event fields (`event Ping { val count : Int = 0 }`) → `__init__`
- [x] agent fields `val`/`var` → `__init__` with `super().__init__()` and `self.x = ...`
- [x] a field without initialiser gets the default of its declared type
      (`int` → `0`, `double` → `0.0`, `boolean` → `False`, anything else → `None`)
- [x] field name inside a handler or action → `self.x`
- [x] `def name(params) : Type { ... }` → method with `self`, default parameter
      values kept, return type dropped
- [x] call to an own action `compute(1)` → `self.compute(1)`
- [x] `on Event [guard] { ... }` → the body is wrapped in `if guard:`
- [x] constructor `new(params) { ... }` for agents, events, skills, behaviors → merged
      into the single `__init__` (field initialisers first, then the body);
      more than one constructor is a compile error (Python has no overloading)
- [x] `capacity X { def f(a) }` → `class X(Capacity)` whose methods forward to the
      installed skill (`self._skill(X).f(a)`)
- [x] `skill S extends B implements X { ... }` → `class S(B or Skill, X, <uses>)`
- [x] `setSkill(new S())` → `self.setSkill(S())`; a call to a method of a declared
      capacity that the agent `uses` → `self.f(...)`
- [x] `behavior B { ... }` → `class B(Behavior, <uses>)` with fields, actions and
      handlers (the handlers are not dispatched yet, see section D)
 
### Statements
- [x] `var` / `val` local declaration
- [x] expression statement
- [x] `if` / `else`
- [x] `return` and `return expr`
- [x] `while (cond) { ... }`
- [x] `for (x : a..b)` → `for x in range(a, b + 1)`; `for (x : a..<b)` → `range(a, b)`;
      a constant upper bound is folded (`0..3` → `range(0, 4)`)
- [x] `break`, `continue`
- [x] `x++`, `++x`, `x--`, `--x` as a statement → `x += 1` / `x -= 1`
 
### Expressions
- [x] identifier, integer literal, decimal literal (`3.14`), string literal, `true` / `false`
- [x] `+  -  *  /  %`
- [x] unary `-` and `!` (`!` → `not`, with the parentheses Python's precedence needs)
- [x] `<  >  <=  >=  ==  !=`
- [x] `&&` → `and`, `||` → `or`
- [x] parentheses are rebuilt from operator precedence (the AST drops them),
      so `(a + 2) * 3` and `a - (2 - 3)` keep their meaning
- [x] a `+` with a string side wraps the other side in `str()`
- [x] assignment `a = b`
- [x] compound assignment `+=  -=  *=  /=  %=`
- [x] function call `f(a, b)`
- [x] closure `[ ... ]`: one statement → `lambda`, several → nested `def _closure_N`
- [x] `new X(args)` (class imported from `sarl_runtime` if it is registered)
- [x] field access `a.b`; parenless Java method (`counter.decrementAndGet`) → `()`
      when the variable's type is known and the registry says it is a method
- [x] method call `obj.m(args)`
- [x] range `a..b` (inclusive) and `a..<b` (exclusive) → `range(...)`
 
### Type conversion
- [x] explicit cast `x as T` → `int(x)` (`Integer`, `int`, `Long`, `long`), `float(x)`
      (`Double`, `double`, `Float`, `float`), `str(x)` (`String`), `bool(x)`
      (`Boolean`, `boolean`); any other target type (an upcast) is written as the
      plain expression
- [x] simple type inference (`int`, `double`, `boolean`, `String`) for literals,
      variables, fields, parameters, casts, arithmetic, comparisons and logic
- [x] widening in a typed declaration: `var d : double = 5` → `d = 5.0`,
      `var d : double = n` (n is `int`) → `d = float(n)`
- [x] narrowing in a typed declaration without a cast is a compile error:
      `var i : int = 3.5` → `error: narrowing conversion from double to int needs
      an explicit cast (use 'as int')`; `var i : int = x as int` is accepted
 
### Library (registry + `sarl_runtime.py`)
- [x] `Logging`: `info`, `loggingName`
- [x] `Schedules`: `in` (→ `in_`), `every`
- [x] `Lifecycle`: `killMe`
- [x] `AtomicInteger`: `get`, `incrementAndGet`, `decrementAndGet`
- [x] Python keywords are mangled (`in` → `in_`)
 
---

## B. Not in the grammar yet 
 
- [ ] `emit(new Ping)`: the grammar requires parentheses, `new Ping()`
- [ ] `null`, `this`, `super`
- [ ] long literals (`2000L`); decimal literals without a digit before or after the dot
- [ ] list and map literals (`#[1, 2]`), `typeof`
      (`for` can only iterate over a range until lists exist)
- [ ] `switch`, `try` / `catch`, `do ... while`
- [ ] modifiers (`public`, `private`, `static`, `override`, `abstract`),
      annotations (`@Pure`), generics (`<T>`)
- [ ] closures with parameters (`[ x | x + 1 ]`)
- [ ] `for` over a list or collection (only ranges `a..b` / `a..<b` work today)
- [ ] `this` / `super` inside constructors (`this.count = c` does not parse; a bare
      field name `count = c` works when the parameter has a different name)
 
and some other major parts of the SARL programming language since my project only covers a little subset.
 
## C. Runtime features (multi-agent behaviour)
 
 
- [ ] `occurrence`
- [ ] `emit(event)` and `defaultSpace` (`DefaultContextInteractions`): 
- [ ] `spawn(AgentType)`
- [ ] more than one agent in a process
- [ ] behaviors:
 
I haven't implemented any multi-agent behaviours

---
 
## Known limits of what is already ticked
 
Type conversion and arithmetic
- `/` is emitted as Python `/`. so it gives a float
- `%` floor operator also behaves like it does in python I'havent done the sarl implementation for that also
- Widening and narrowing are applied to typed declarations and to explicit casts
  only. Plain assignments (`d = 5` with `d : double`), function arguments and
  `return` values are not converted or checked.
- The type inference knows `int`, `double`, `boolean` and `String`; the result of
  a call, a field access or an unknown name has no type, and no check is made.
  `Long` and `Float` are treated as `int` and `double`.
- Packages are also not recognized implemented they just a plain text
 
Statements and operators
- `x++` and `x--` work only as statements. Inside an expression (`y = x++`)
  the transpiler stops with an error.
- Assignment inside an expression is not supported and is not detected. In SARL
  `(i = 3) + 1` is an expression, but the output is wrong: `var j = (i = 3) + 1`
  becomes `j = i = 3 + 1`, and `var j = (i += 3) + 1` becomes the invalid
  `j = i += 3 + 1`.
- `a && !b` becomes `a and (not b)`: the extra parentheses are harmless.
 
Names and structure
- A Java method called without parentheses only gets `()` when the variable's
  type is known (declared, or initialised with `new X(...)`) and `X` is in the
  registry. Anything else is emitted as plain attribute access.
- The registry lists Java classes by hand (`AtomicInteger` only). A new class
  is one `registry.add(...)` entry plus a Python class in `sarl_runtime.py`.
- `agent X extends Y`: only the `uses` of `Y` are inherited for name resolution.
  Fields and actions of `Y` are not, so inside `X` a bare name of a field or action
  of `Y` gets no `self.`. Python also needs `Y` to be defined before `X` in the file;
  SARL does not care.
- A program without `on Initialize` (like `mini.sarl`) transpiles fine but
  `run(...)` then waits forever, because nothing calls `killMe`.
- Python needs a class defined before it is used as a base or referenced at
  import time. The emitter writes types in file order, so a capacity, skill or
  parent agent declared after its user breaks at run time; SARL does not care.
- A skill is installed per capacity with `setSkill`; calling a capacity method
  before that raises `RuntimeError: no skill installed for ...`. Capacity
  inheritance (`capacity A extends B`) only affects the Python base classes, so
  method names of `B` are not resolved to `self.` inside an agent that uses `A`.
- Only the `uses` of declared capacities and skills are resolved by name; a
  skill that `implements` a library capacity (such as `Logging`) is not imported.
 
---
 
## Errors
 
The transpiler stops instead of guessing. The message goes to stderr as
`error: <message>` and the exit code is 1 (any other run exits with 0). I've only covered so little of these error messages.
 
| Input | Message |
|---|---|
| a construct the emitter has no rule for | `unsupported expression: ...`, `unsupported statement: ...`, `unsupported top-level type: ...` |
| more than one constructor | `unsupported: more than one constructor (since Python has no overloading)` |
| `x++` / `x--` inside an expression | `unsupported: ++/-- inside an expression (use it as a statement)` |
| `var i : int = 3.5` | `narrowing conversion from double to int needs an explicit cast (use 'as int')` |
 
What is **not** detected: see "Known limits" (assignment inside an expression, `int / int`,
names that are not declared). There are no source line numbers in the messages.
 
---
 

