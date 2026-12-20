# Compiler Architecture

```text
[Frontend] Source (.w) -> Lexer -> Parser (AST) -> Semantic Analysis
                                                          |
                                    (All modules loaded & validated)
                                                          ▼
[Middle-end & Backend] MIR (SSA) -> SSA destructuring -> Post Order -> LIR -> Liveness -> RegAlloc -> ASM -> as / ld -> Binary
```

## Driver & Module System

The compiler begins by resolving the arguments and input files.
Immediately after, it creates an `ArenaAllocator` and a temporary folder where the `.s` and `.o` files are stored.
When a file performs an import, whether local or otherwise, `load_module` opens the imported `.w` file, runs the entire pipeline on it, generates its corresponding `.o` file, and saves the public symbols into an `exports` cache to avoid repeating the same import.
Once all modules have been converted into `.o` files within a temporary folder, `main.c` assembles the final `ld` command, linking these `.o` files with the runtime, either `rtw.o` or the `libc` runtime, and finally deletes the temporary folder.

## Frontend

### Lexer

The lexer, or lexical analyzer, is responsible for transforming the `.w` source code into tokens.
It also resolves interpolated strings using state machines and supports suffixes as well as different numerical bases.

### Parser

The parser, or syntactic analyzer, is responsible for constructing the abstract syntax tree (AST).
It scans through the tokens one by one, creating their corresponding representation in the AST as Declarations, Statements, or Expressions.

### Semantic

The semantic analyzer is responsible for flagging semantic errors, such as assigning a type that differs from what was expected.
It is also responsible for creating a symbol table, loading external modules, and handling scopes.

## Middle-end

It is at this stage that the AST is reduced to a mid-level intermediate representation (MIR) in static single assignment (SSA) format.
SSA is one of many ways to represent an MIR; SSA stipulates that each virtual register can be defined only once.
ASTs are no longer used from this point forward, because an MIR facilitates integration with new backends as well as optimizations that would be nearly impossible with an AST.
Since we cannot have more than one definition for a virtual register, the SSA form uses the `phi` opcode, which serves precisely to indicate that a given virtual register may take on one value or another, depending on the path the program execution follows.
Wlang uses the algorithm by Braun et al. to implement the phis, avoiding heavy graph-related computations.
However, not all variables reside in virtual registers; in certain cases, some variables are placed on the stack using the `alloca` opcode, for example, structs, slices, arrays, and any variables whose address is exposed during the program's execution (via the `&` operator).

## Backend

### SSA Destruction & Post-Order Traversal

Before proceeding with the pipeline, we need to destroy the SSA form; we do this in two stages.
The first stage consists of identifying a critical edge, which occurs when an edge leads from a block with multiple successors to a block with multiple predecessors; to resolve this, we create a new block and insert *opcodes* into it to replace the `phi` *opcodes*.
The second stage consists of analyzing each "phi" and storing it in a container (or "bag") to ensure that no information is lost in the event of a dependency. Once these containers are prepared, we iterate through them to determine whether or not they are utilized, that is, we check if any other container depends on the current one. If there is no such dependency, we remove the item from its container and place it into a queue of elements ready for emission. If, however, another container does depend on it, we create a temporary container, containing the same value as the original, and add this temporary version to the ready queue; the container that previously depended on it can then be resolved easily.
And finally, we reorganize the blocks into an order that allows us to analyze them linearly, without needing to jump to the end due to dependencies.

### Low-level IR (LIR)

Now, let's lower the MIR to a low-level intermediate representation.
Like MIR, LIR also serves to facilitate the generation of assembly code and the corresponding optimizations.

### Liveness Analysis & Register Allocation

In assembly, we do not have the luxury of an infinite number of registers, as we might in intermediate representations (IRs), so we must decide how to map each virtual register to a physical one without any loss of information.
We do this by assigning a lifetime to virtual registers, tracking when they were first and last used. This allows us to determine, for instance, if register A "dies" well before register B; in such a case, we can assign register B to the same physical space previously occupied by A.
If all physical registers are occupied, the virtual register undergoes a "spill", that is, it is moved to the stack.
However, we cannot have instructions where all operands reside in memory; therefore, we need a temporary register. When an instruction with all its operands in memory is encountered, one operand is moved to this temporary register, the operation is performed, and the result is then returned to the stack.

### Runtime & Code Generation

Now we need to convert the LIR into ASM; to do this, we check the opcodes and translate them into the actual ASM instructions.
The runtime is just as important as the rest, because without it, the machine wouldn't know how to begin executing the user's code. It is responsible for providing a mechanism that allows the standard library (stdlib) to make calls to the kernel, known as "syscalls", as well as initializing `argc` and `argv` (input arguments) and, ultimately, invoking the `main` function.
