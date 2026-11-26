# libromano

[![ci](https://github.com/romainaugier/libromano/actions/workflows/ci.yml/badge.svg)](https://github.com/romainaugier/libromano/actions/workflows/ci.yml)
[![codecov](https://codecov.io/gh/romainaugier/libromano/branch/main/graph/badge.svg)](https://codecov.io/gh/romainaugier/libromano)

C99 utility library for projects and learning.

The library follows consistent naming conventions to make the API easy to read and use.

## Structs and functions

All structs have their members exposed in all header files, but for member access prefer methods when available
instead of direct member access. For some structs we use some shenanigans to optimize storage (Str for example).
Members prefixed with _ should not be accessed and are used internally, and so for functions.

## Naming

All members/variables suffixed with _sz refers to the size/length.

All structs use capitalized names so they can be easily identified when reading code:

```c
Str str;
HashMap hashmap;
Arena arena;
Json json;
```

## Object Lifecycle

Each struct type X supports two creation and destruction methods:
 - Stack-based — using x_init / x_release
 - Heap-based — using x_new / x_free

This dual approach provides flexibility while keeping the API uniform and predictable.

### Stack-based Initialization

Use these functions when working with local (stack-allocated) instances of a struct.

```c
/*
 * Initialize an existing X struct.
 * No memory allocation occurs, except possibly for internal members of X.
 */
void x_init(X*);

/*
 * Release the resources held by a stack-allocated X struct.
 * Must only be called on structs initialized with x_init.
 */
void x_release(X*);

/* Example */

X x;
x_init(&x);
/* ... */
x_release(&x);
```

### Heap-based Allocation

Use these functions when working with dynamically allocated (heap) instances of a struct.

```c
/*
 * Allocate and initialize a new X struct on the heap.
 * Equivalent to:
 *   X* x_new() {
 *       X* x = romano_malloc(sizeof(X));
 *       x_init(x);
 *       return x;
 *   }
 */
X* x_new();

/*
 * Release and free a heap-allocated X struct.
 * Equivalent to:
 *   void x_free(X* x) {
 *       x_release(x);
 *       romano_free(x);
 *   }
 */
void x_free(X*);

/* Example */

X* x = x_new();
/* ... */
x_free(x);
```

### Allocator

libromano allocates with [mimalloc](https://github.com/microsoft/mimalloc) (MIT, bundled in `ext/mimalloc` and compiled into the library) through `romano_malloc`, `romano_calloc`, `romano_realloc`, `romano_free`, `romano_strndup` and `romano_aligned_alloc` / `romano_aligned_free` (`libromano/memory.h`). Memory returned by libromano, such as `fs_get_cwd`, `base64_encode` or `json_dumps`, is released with `romano_free`, never with `free`.

Sanitizer builds (`--addrsan`, `--leaksan`, `--threadsan`) use the C runtime instead, so that ASan and valgrind see every allocation. It can also be turned off with `-DROMANO_MIMALLOC=OFF` (CMake) or `targets(cc, common, mimalloc=false)` / `bob build --no-mimalloc`.

## Command line parsing

```c
CLIParser cli;
cli_parser_init(&cli);
cli_parser_set_program_info(&cli, "tool", "What the tool does");
cli_parser_add_arg(&cli, "input", 0, CLI_NO_SHORT_NAME, CLIArgMode_Positional, CLIArgType_Str, CLIArgAction_Store, "Input file");
cli_parser_add_arg(&cli, "output", 0, 'o', CLIArgMode_Optional, CLIArgType_Str, CLIArgAction_Store, "Output file");

/* -h/--help anywhere on the command line prints the help and exits with 0 */
cli_parser_autodetect_help(&cli);

if(!cli_parser_parse(&cli, argc, argv))
    return 1;

const char* input = cli_parser_arg_get_str(&cli, "input", 0, NULL);
```

Without `cli_parser_autodetect_help`, `cli_parser_parse` prints the help and returns false when it reaches `-h`/`--help`.

## Tests

```bash
./build.sh --tests                               # or cmake -DRUN_TESTS=1 then ctest
ctest --test-dir build -LE network               # skip the tests using sockets
build/tests/test_json -v fuzz                    # verbose, only the cases whose name contains "fuzz"
```

Every test uses the harness in `tests/test.h` and the fuzzing module `libromano/fuzz.h`. Fuzzing is deterministic by default, and can be controlled with environment variables:

| Variable | Effect |
| --- | --- |
| `ROMANO_FUZZ_SEED=<n\|random>` | base seed |
| `ROMANO_FUZZ_SCALE=<n>` | multiplies the iterations |
| `ROMANO_FUZZ_ITERATIONS=<n>` | iterations per run |
| `ROMANO_FUZZ_SECONDS=<n>` | time budget per run |
| `ROMANO_FUZZ_REPLAY=<seed>` | replays the failing iteration printed on failure |

## Benchmarks

Benchmarks are built with `-DBUILD_BENCHMARKS=ON`, or with `--benchmark` in the build scripts, which also runs the matrix multiplication benchmark (with result verification) and writes `build/benchmarks/bench_matmul.csv`:

```bash
./build.sh --benchmark                                            # default suite, all kernels, 1 thread and all threads
./build.sh "--benchmark-args:--suite full --threads 1,2,4,8,max"  # forwards options to bench_matmul
build.bat --benchmark "--benchmark-args:--case square --modes avx2,avx512"
build/benchmarks/bench_matmul --help                              # all the options (suite, case filter, kernels, threads, csv...)
```

`bench_matmul` runs `matrixf_mul` over squares, odd sizes, shallow and deep products, rectangular and matrix-vector shapes, for every vectorization mode the cpu supports and each requested thread count, then prints the thread scaling of the fastest kernel. Build in Release for meaningful numbers.
