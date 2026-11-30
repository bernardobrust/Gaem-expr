#!/bin/bash

set -e

# Testing binary
mkdir -p build
g++ --std=c++26 -fcontracts -fconcepts -O0 -ggdb -Wall -Wextra -Isrc src/main.test.cpp -o build/tests
./build/tests
