#!/bin/bash

# Main entry point
g++ --std=c++26 -fcontracts -fconcepts -O0 -ggdb -Wall -Wextra -Isrc src/main.cpp -o build/game
