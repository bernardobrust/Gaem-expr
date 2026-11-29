#!/bin/bash

# Main entry point
g++ --std=c++26 -O0 -ggdb -fcontracts -fconcepts src/main.cpp -o build/game
