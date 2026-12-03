# NOTES.md: OS and C concepts

## Milestone 1: Reading input
- EOF is not a character. It is `read` returning 0. A terminal gives that on Ctrl+D with an empty buffer.
- The stdio EOF flag is sticky (`clearerr` resets it). The kernel is not. Behaviour depends on the glibc version, so verify with `strace -e trace=read`.
- `fgets` keeps the newline and stops at newline, full buffer, or EOF. Use `strcspn(buf, "\n")` to find the newline safely, never `strlen(buf)-1`.
- An over-long line leaves the rest in the stream, so the shell detects it, rejects it, and discards the remainder.

## Milestone 2: Tokeniser
- `argv` is a `char **`: a NULL-terminated array of pointers, each to its own `malloc`'d word (`len + 1` bytes).
- Design choice: copy each word (Design B), because the input buffer is overwritten on every loop iteration.
- Count first, then allocate: one `malloc` for the array, no `realloc`.
- `isspace` takes an `unsigned char` value (or EOF). A plain `char` holding `0xE9` is negative, which is undefined behaviour.
- `memcpy` plus an explicit `'\0'` is the right tool. `strncpy` is designed for fixed-width fields and does not guarantee termination.
- `extract_word` must be safe on its own: return NULL at `'\0'` instead of relying on the caller's count.

### Ownership and lifetime
- Ownership is who is responsible for calling `free`, not who called `malloc`.
- While `tokenizer` runs, it owns the half-built array and cleans up on failure. On success, ownership transfers to `main`, which calls `clean(argv)`.
- `clean` frees the words first, then the array. The array is the only place the word addresses are stored, so freeing it first makes the word loop a use-after-free.
- `clean` walks to `NULL`, which relies on an invariant: the array is always a valid NULL-terminated array, even half-built. That is why the slots are filled with `NULL` before the first `extract_word`. (Explicit loop instead of `calloc`: all-zero bytes being a null pointer is a platform guarantee, not a C guarantee.)

### Tools and what they showed
- Valgrind: "definitely lost" is the block nothing points at (the array). "Indirectly lost" is memory reachable only through a lost block (the words). Fixing one pointer fixes all four blocks.
- For `ls -l /tmp`: 4 allocations of mine (array 32 bytes + words 3, 3, 5 = 11 bytes). The other 2 allocations are stdio buffers that glibc frees at exit.
- AddressSanitizer (`-fsanitize=address,undefined`) catches stack and use-after-free errors that valgrind is weak on.
- `test.sh`: 22 behaviour tests, all passing. It checks output, not memory, so run valgrind on the heavy cases too (512 words: clean).

### Known limitations
- **Embedded NUL.** `printf 'ls\0x\nls\n' | ./mysh` prints "input is too long" and loses the next line. `fgets` copies the NUL into the buffer, `strcspn` stops there (returns 2), so the code sees no newline and takes the over-long branch. The peek `getchar()` reads `l`, and the discard loop eats the rest. `fgets` cannot report how many bytes it read. Fix later with `getline`.
- The peek `getchar()` can block on an interactive stream when a line exactly fills the buffer.
- The 5,120 extra heap bytes are probably stdin plus stdout buffers (inferred, not verified). Check with `ltrace -e malloc`.
- No quoting or escaping yet: `echo "a b"` gives 3 tokens (planned for Milestone 8).    