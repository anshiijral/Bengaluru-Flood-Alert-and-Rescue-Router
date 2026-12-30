#!/bin/sh
# Compiles everything and starts the website.
# sh run.sh menu  -> Terminal menu    sh run.sh bench -> speed comparison    sh run.sh test -> tests
cd "$(dirname "$0")" || exit 1

if ! clang --version >/dev/null 2>&1; then
    echo "Apple's C compiler is missing. Run this first, then try again:"
    echo "    xcode-select --install"
    exit 1
fi

if [ "$1" = "test" ]; then
    clang -Wall -Iheader tests/test_structures.c src/segtree.c src/graph.c src/minheap.c src/maxheap.c \
        src/hashtable.c src/history.c src/queue.c src/stack.c -o run_tests && ./run_tests
    exit $?
fi

echo "Compiling..."
clang -Wall -Iheader src/*.c -o flood || exit 1
./flood "$@"
