#!/bin/bash

set -euo pipefail

# Resolve the LunarG SDK path for MSYS2/MinGW, VK_SDK_PATH is a native Windows
# path, while VULKAN_SDK may already be in MSYS form
sdk_root="${VK_SDK_PATH:-${VULKAN_SDK:-}}"
if [[ -z "$sdk_root" ]]; then
  echo "Vulkan SDK not found. Install LunarG Vulkan SDK or set VK_SDK_PATH." >&2
  exit 1
fi
if command -v cygpath >/dev/null 2>&1; then
  sdk_root="$(cygpath -u "$sdk_root")"
fi
vulkan_import="$(g++ -print-file-name=libvulkan-1.dll.a)"
if [[ ! -f "$sdk_root/Include/vulkan/vulkan.h" || ! -f "$vulkan_import" ]]; then
  echo "Vulkan headers or MinGW loader library not found (SDK: $sdk_root)." >&2
  exit 1
fi

mkdir -p build
g++ --std=c++26 -fcontracts -fconcepts -O0 -ggdb -Wall -Wextra -Wpedantic -ftrapv \
  -Isrc -I"$sdk_root/Include" src/main.cpp -o build/game \
  -lvulkan-1 -luser32 -lgdi32
