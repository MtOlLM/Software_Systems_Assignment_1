# ELEC50014 Assignment 1: shell implementation

### Martin Oliver Li Ma, CID: 02654816
### Rupert Lam, CID: 02675126
---

All core features required by the assignment are fully implemented.

### Stretch features

| Feature | description |
|-|-|
| **Redirection on a whole subshell** | Fully implemented for `<`, `>` and `>>` written after the `)`. As in bash, a redirection written *before* the `(` is a syntax error. |
| **Input and output redirection in one command** | Fully implemented. The core features only asked for one operator per command. |
| **Quotes** (`""` and `''`) | Fully implemented. Quoted text stays one argument and the quotes are removed, brackets and glob characters inside quotes are treated as plain text. |
| **Globbing** (`*`, `?`, `[]`) | Fully implemented using `glob()` from `<glob.h>`. A pattern with no match is kept as typed (similar to bash as zsh reports an error). |

`man` somehow does not work with glob so I used [geeksforgeeks.org](https://www.geeksforgeeks.org/linux-unix/file-globbing-linux/) to learn all types of globbing and [pubs.opengroup.org](https://pubs.opengroup.org/onlinepubs/009695399/functions/glob.html) to learn about `<glob.h>` library.

### Design

**Parsing order.** A line goes through three levels, from the outside in:

1. `shell_handler()` first calls `syntax_ok()`. It checks the quotes and parentheses and refuses the line with `missing closing quote` or `unmatched parenthesis` if needed. The line is then cut at every **top-level** `;` and handed over to `pipeline_handler()`.
2. `pipeline_handler()` cuts each part at every **top-level** `|`. each stage is either a normal command (`parse_command()` then `single_stage_command()`) or a subshell (`subshell_stage()`).
3. `parse_command()` splits a single command into `args[]`, removing quotes and expanding globs.
4. `single_stage_command()` check for `cd` and `exit` first. Then fork a child to run the command, `child_with_redirection()` for redirecting commands, `child()` for non-redirecting commands.


"Top-level" means outside quotes and brackets. The helper `find_top_level()` scans the string, tracking the current quote and the bracket depth, and returns the first matching separator. The cuts are made by writing `'\0'` into the line itself, so no copies or fixed-size buffers are needed.

**Subshells and recursion.** `subshell_stage()` finds the matching `)`, forks, and in the child connects the pipe ends (`pipe_redirection()`). It then applies any `<`, `>` or `>>` written after the `)` and calls `shell_handler()` on the text inside the brackets. Because that call goes through the same process again, nesting to any depth comes for free. Each subshell is a separate process, so `cd` inside it changes only the child's directory. The parent counts its children and reaps them all at the end of the pipeline.

**Globbing.** While `parse_command()` copies each character, it notes whether an **unquoted** `*`, `?` or `[` has appeared. When the word ends, `expand_glob()` calls `glob()` and replaces the word with the matching names. `GLOB_NOCHECK` flag keeps the pattern as it is when nothing matches.

### Testing

All test commands on the assignment webpage are tested and I added a few more.

All tests can be found in `test_commands.txt`. `run.sh` is a tiny little script that builds and runs the shell. The executable file is cleaned afterwards.

### Individual Contribution

Both of us completed the assignment independently and we compared our code to determine the structuraly cleaner code.

Martin implemented all the streched features.
