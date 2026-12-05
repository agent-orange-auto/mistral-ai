# mistral-ai

A C project targeting Linux, built with gcc.

## Layout

```
include/     public headers
src/         application sources (entry point in src/main.c)
tests/       unit tests and a minimal test framework
```

## Build and test

```sh
make            # build bin into build/app
make test       # build and run unit tests
make clean      # remove build artifacts
```

Run the app:

```sh
./build/app [name]
```

## Adding code

- Add public declarations in `include/`, implementations in `src/`.
- Add tests in `tests/`: write `static int test_<name>(void)` functions
  returning `0` on success, register them in `main` with `RUN_TEST`.
- Assertions available: `TEST_ASSERT(cond)` and `TEST_ASSERT_STR_EQ(a, b)`.
