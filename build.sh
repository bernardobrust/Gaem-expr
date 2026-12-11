#!/bin/bash

set -e

# Main entry point
mkdir -p build/
g++ --std=c++26 -fcontracts -fconcepts -O0 -ggdb -Wall -Wextra -Wpedantic -ftrapv -Isrc src/main.cpp -o build/game -luser32 -lgdi32
