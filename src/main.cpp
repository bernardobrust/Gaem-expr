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

global u32 image_buffer[640 * 320]{};

auto
main
() -> s32
{
  platform::State state{};
  if (!platform::create_window(
        state, "Gaem-expr", CW_USEDEFAULT, CW_USEDEFAULT,
        640, 320, image_buffer))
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

    if (escape_pressed) {
      platform::stop(state);
      break;
    }

    platform::present(state);
    platform::sleep_ms(1.0);
  }

  return 0;
}
