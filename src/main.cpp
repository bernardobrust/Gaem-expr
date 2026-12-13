#include <print>
#include <type_traits>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <stdint.h>
#include <cstdlib>
#include <cstring>
#include <limits>

#include "utility/concepts.hpp"
#include "utility/macros.hpp"
#include "utility/basic_math.cpp"
#include "ds/dyn_arr.cpp"
#include "ds/arena.cpp"
#include "platform/platform.cpp"
#include "platform/vulkan.cpp"

#define WIDTH 1920
#define HEIGHT 1080
#define MAX_ITERATIONS 100

global u32 image_buffer[WIDTH * HEIGHT]{};

auto
main
() -> s32
{
  if (!platform::vulkan::print_gpu())
    return 1;

  platform::State state{};
  if (!platform::create_window(
        state, "Gaem-expr", CW_USEDEFAULT, CW_USEDEFAULT,
        WIDTH, HEIGHT, image_buffer))
    return 1;

  platform::Event event{};
  while (platform::update(state)) {
    bool escape_pressed = false;

    while (platform::poll_event(state, &event)) {
      switch (event.type) {
        case platform::EventType::key_left_press:
          std::print("Left arrow pressed\n");
          break;
        case platform::EventType::key_right_press:
          std::print("Right arrow pressed\n");
          break;
        case platform::EventType::key_up_press:
          std::print("Up arrow pressed\n");
          break;
        case platform::EventType::key_down_press:
          std::print("Down arrow pressed\n");
          break;
        case platform::EventType::key_esc_press:
          escape_pressed = true;
          break;
        default:
          break;
      }

      if (escape_pressed)
        break;
    }

    f32 scale = 4.0f / WIDTH;

    for (s32 y{0}; y < HEIGHT; ++y) {
      s32 offset = y * WIDTH;

      for (s32 x{0}; x < WIDTH; ++x) {
        f32 cx = (x - WIDTH / 2.0f) * scale - 0.5f,
            cy = (y - HEIGHT / 2.0f) * scale;

        f32 zx = 0.0f, zy = 0.0f;

        s32 iterations = 0;

        while (zx * zx + zy * zy <= 4.0f &&
              iterations < MAX_ITERATIONS) {
          f32 new_zx = zx * zx - zy * zy + cx;
          zy = 2.0f * zx * zy + cy, zx = new_zx;

          ++iterations;
        }

        if (iterations == MAX_ITERATIONS)
          image_buffer[offset + x] = 0x000000FF;
        else {
          u32 color = (iterations * 255) / MAX_ITERATIONS;

          image_buffer[offset + x] =
              (color << 24) | (color << 16) | (color << 8) | 0xFF;
        }
      }
    }

    if (escape_pressed) {
      platform::stop(state);
      break;
    }

    platform::present(state);
    platform::sleep_ms(1.0);
  }

  return 0;
}
