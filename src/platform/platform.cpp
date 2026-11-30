/*
 * Windows platform layer
 * Include this file once in the program's translation unit.
 */

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <windowsx.h>
#include <process.h>

namespace platform
{

enum class EventType : u8
{
  key_ctrl_press, key_ctrl_release,
  key_shift_press, key_shift_release,
  key_esc_press, key_esc_release,
  key_one_press, key_one_release,
  key_two_press, key_two_release,
  key_three_press, key_three_release,
  key_p_press, key_p_release,
  key_enter_press, key_enter_release,
  key_left_press, key_left_release,
  key_right_press, key_right_release,
  key_up_press, key_up_release,
  key_down_press, key_down_release,
  key_space_press, key_space_release,
  key_f_press, key_f_release,
  key_t_press, key_t_release,
  key_r_press, key_r_release,
  key_s_press, key_s_release,
  key_m_press, key_m_release,
  key_a_press, key_a_release,
  mouse_left_press, mouse_left_release,
  mouse_right_press, mouse_right_release,
  mouse_move
};

struct Event
{
  EventType type;
  s32 x, y;
};

struct Resolution
{
  s32 width, height;
};

struct State
{
  ds::arena::Arena arena{};
  void* internal_state = nullptr;
  bool running = false;
};

struct MappedFile
{
  void* data = nullptr;
  u64 size = 0;
  HANDLE file = INVALID_HANDLE_VALUE;
  HANDLE mapping = nullptr;
};

using ThreadFn = void (*)(void*);

struct Thread
{
  uintptr_t handle = 0;
  ThreadFn fn = nullptr;
  void* arg = nullptr;
};

struct Mutex
{
  SRWLOCK native = SRWLOCK_INIT;
};

struct Condition
{
  CONDITION_VARIABLE native = CONDITION_VARIABLE_INIT;
};

auto close_mapped_file(MappedFile& file) -> void;

constexpr u32 event_capacity = 4096;
constexpr u64 state_arena_capacity = 128 * 1024;

namespace internal
{

struct State
{
  HWND window;
  HDC device_context;
  s32 buffer_width;
  s32 buffer_height;
  u32* pixels;
  BITMAPINFO bitmap_info;
  bool fullscreen;
  DWORD windowed_style;
  WINDOWPLACEMENT windowed_placement;
  Event* events;
  u32 event_read;
  u32 event_write;
  u32 event_count;
};

global LARGE_INTEGER performance_frequency{};
global bool performance_frequency_initialized = false;

local auto
initialize_performance_frequency() -> void
{
  if (!performance_frequency_initialized) {
    BOOL ok = QueryPerformanceFrequency(&performance_frequency);
    assert(ok != 0);
    performance_frequency_initialized = true;
  }
}

local auto
enable_dpi_awareness() -> void
{
  HMODULE user32 = GetModuleHandleA("user32.dll");
  if (user32 == nullptr)
    return;

  using SetDpiContextFn = BOOL (WINAPI*)(DPI_AWARENESS_CONTEXT);
  auto set_context = (SetDpiContextFn)(void*)GetProcAddress(
    user32, "SetProcessDpiAwarenessContext");
  if (set_context != nullptr) {
    set_context(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    return;
  }

  using SetDpiAwareFn = BOOL (WINAPI*)();
  auto set_aware = (SetDpiAwareFn)(void*)GetProcAddress(user32, "SetProcessDPIAware");
  if (set_aware != nullptr)
    set_aware();
}

local auto
state_from_window(HWND window) -> platform::State*
{
  return (platform::State*)GetWindowLongPtrA(window, GWLP_USERDATA);
}

local auto
internal_state(platform::State* state) -> internal::State*
{
  return state != nullptr ? (internal::State*)state->internal_state : nullptr;
}

local auto
push_event(platform::State* state, EventType type, s32 x = 0, s32 y = 0) -> void
{
  internal::State* native = internal_state(state);
  if (native == nullptr)
    return;

  if (native->event_count == event_capacity) {
    if (type == EventType::mouse_move && native->event_count != 0) {
      u32 last = (native->event_write + event_capacity - 1) % event_capacity;
      if (native->events[last].type == EventType::mouse_move) {
        native->events[last] = { type, x, y };
        return;
      }
    }
    return;
  }

  native->events[native->event_write] = { type, x, y };
  native->event_write = (native->event_write + 1) % event_capacity;
  ++native->event_count;
}

// We'll expand this latter
local auto
map_key(WPARAM key, bool pressed, EventType* event) -> bool
{
  switch (key) {
    case VK_CONTROL: *event = pressed ? EventType::key_ctrl_press : EventType::key_ctrl_release; return true;
    case VK_SHIFT: *event = pressed ? EventType::key_shift_press : EventType::key_shift_release; return true;
    case VK_ESCAPE: *event = pressed ? EventType::key_esc_press : EventType::key_esc_release; return true;
    case '1': *event = pressed ? EventType::key_one_press : EventType::key_one_release; return true;
    case '2': *event = pressed ? EventType::key_two_press : EventType::key_two_release; return true;
    case '3': *event = pressed ? EventType::key_three_press : EventType::key_three_release; return true;
    case 'P': *event = pressed ? EventType::key_p_press : EventType::key_p_release; return true;
    case VK_RETURN: *event = pressed ? EventType::key_enter_press : EventType::key_enter_release; return true;
    case VK_LEFT: *event = pressed ? EventType::key_left_press : EventType::key_left_release; return true;
    case VK_RIGHT: *event = pressed ? EventType::key_right_press : EventType::key_right_release; return true;
    case VK_UP: *event = pressed ? EventType::key_up_press : EventType::key_up_release; return true;
    case VK_DOWN: *event = pressed ? EventType::key_down_press : EventType::key_down_release; return true;
    case VK_SPACE: *event = pressed ? EventType::key_space_press : EventType::key_space_release; return true;
    case 'F': *event = pressed ? EventType::key_f_press : EventType::key_f_release; return true;
    case 'T': *event = pressed ? EventType::key_t_press : EventType::key_t_release; return true;
    case 'R': *event = pressed ? EventType::key_r_press : EventType::key_r_release; return true;
    case 'S': *event = pressed ? EventType::key_s_press : EventType::key_s_release; return true;
    case 'M': *event = pressed ? EventType::key_m_press : EventType::key_m_release; return true;
    case 'A': *event = pressed ? EventType::key_a_press : EventType::key_a_release; return true;
    default: return false;
  }
}

local auto
buffer_mouse_position(HWND window, LPARAM position, platform::State* state, s32* x, s32* y) -> void
{
  *x = 0;
  *y = 0;
  State* native = internal_state(state);
  if (native == nullptr)
    return;

  RECT client{};
  GetClientRect(window, &client);
  s32 client_width = client.right - client.left;
  s32 client_height = client.bottom - client.top;
  if (client_width <= 0 || client_height <= 0)
    return;

  s32 mouse_x = GET_X_LPARAM(position);
  s32 mouse_y = GET_Y_LPARAM(position);
  *x = (s32)(((s64)mouse_x * native->buffer_width) / client_width);
  *y = (s32)(((s64)mouse_y * native->buffer_height) / client_height);
}

local LRESULT CALLBACK
window_proc(HWND window, UINT message, WPARAM w_param, LPARAM l_param)
{
  platform::State* state = nullptr;
  if (message == WM_NCCREATE) {
    auto* create = (CREATESTRUCTA*)l_param;
    state = (platform::State*)create->lpCreateParams;
    SetWindowLongPtrA(window, GWLP_USERDATA, (LONG_PTR)state);
  } else {
    state = state_from_window(window);
  }

  switch (message) {
    case WM_CLOSE:
      if (state != nullptr) state->running = false;
      return 0;
    case WM_DESTROY:
      if (state != nullptr) state->running = false;
      return 0;
    case WM_ERASEBKGND:
      return 1;
    case WM_PAINT: {
      PAINTSTRUCT paint{};
      HDC dc = BeginPaint(window, &paint);
      State* native = internal_state(state);
      if (native != nullptr && native->pixels != nullptr) {
        RECT client{};
        GetClientRect(window, &client);
        StretchDIBits(dc, 0, 0, client.right, client.bottom,
          0, 0, native->buffer_width, native->buffer_height, native->pixels,
          &native->bitmap_info, DIB_RGB_COLORS, SRCCOPY);
      }
      EndPaint(window, &paint);
      return 0;
    }
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP: {
      bool pressed = message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
      bool was_down = (l_param & (1LL << 30)) != 0;
      if (pressed && was_down)
        return 0;

      EventType event{};
      bool mapped = map_key(w_param, pressed, &event);
      if (mapped)
        push_event(state, event);

      if (message == WM_SYSKEYDOWN || message == WM_SYSKEYUP) {
        if ((w_param == VK_F4 && (l_param & (1LL << 29))) || !mapped)
          return DefWindowProcA(window, message, w_param, l_param);
      }
      return 0;
    }
    case WM_MOUSEMOVE: {
      s32 x, y;
      buffer_mouse_position(window, l_param, state, &x, &y);
      push_event(state, EventType::mouse_move, x, y);
      return 0;
    }
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP: {
      s32 x, y;
      buffer_mouse_position(window, l_param, state, &x, &y);
      if (message == WM_LBUTTONDOWN) {
        SetCapture(window);
        push_event(state, EventType::mouse_left_press, x, y);
      } else if (message == WM_LBUTTONUP) {
        ReleaseCapture();
        push_event(state, EventType::mouse_left_release, x, y);
      } else if (message == WM_RBUTTONDOWN) {
        push_event(state, EventType::mouse_right_press, x, y);
      } else {
        push_event(state, EventType::mouse_right_release, x, y);
      }
      return 0;
    }
    case WM_KILLFOCUS:
      ReleaseCapture();
      push_event(state, EventType::key_ctrl_release);
      push_event(state, EventType::key_shift_release);
      push_event(state, EventType::key_esc_release);
      push_event(state, EventType::key_one_release);
      push_event(state, EventType::key_two_release);
      push_event(state, EventType::key_three_release);
      push_event(state, EventType::key_p_release);
      push_event(state, EventType::key_enter_release);
      push_event(state, EventType::key_left_release);
      push_event(state, EventType::key_right_release);
      push_event(state, EventType::key_up_release);
      push_event(state, EventType::key_down_release);
      push_event(state, EventType::key_space_release);
      push_event(state, EventType::key_f_release);
      push_event(state, EventType::key_t_release);
      push_event(state, EventType::key_r_release);
      push_event(state, EventType::key_s_release);
      push_event(state, EventType::key_m_release);
      push_event(state, EventType::key_a_release);
      push_event(state, EventType::mouse_left_release);
      push_event(state, EventType::mouse_right_release);
      return 0;
    default:
      return DefWindowProcA(window, message, w_param, l_param);
  }
}

local unsigned __stdcall
thread_entry(void* data)
{
  auto* thread = (platform::Thread*)data;
  thread->fn(thread->arg);
  return 0;
}

}

// Creates one window and reserves its state and fixed-capacity event queue in
// a single arena allocation. The pixel buffer remains owned by the caller
auto
create_window(State& state, const char* title, s32 x, s32 y,
              s32 width, s32 height, u32* pixels) -> bool
{
  assert(state.internal_state == nullptr && state.arena.memory == nullptr);
  if (width <= 0 || height <= 0 || pixels == nullptr)
    return false;

  state.arena = ds::arena::init(state_arena_capacity);
  auto* native = (internal::State*)ds::arena::alloc(
    state.arena, sizeof(internal::State), alignof(internal::State));
  *native = {};
  native->events = (Event*)ds::arena::alloc(
    state.arena, sizeof(Event) * event_capacity, alignof(Event));
  state.internal_state = native;
  native->buffer_width = width;
  native->buffer_height = height;
  native->pixels = pixels;
  native->windowed_placement.length = sizeof(WINDOWPLACEMENT);

  internal::initialize_performance_frequency();
  internal::enable_dpi_awareness();

  HINSTANCE instance = GetModuleHandleA(nullptr);
  constexpr const char* class_name = "GaemExprWindowClass";
  WNDCLASSEXA window_class{};
  window_class.cbSize = sizeof(window_class);
  window_class.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
  window_class.lpfnWndProc = internal::window_proc;
  window_class.hInstance = instance;
  window_class.hCursor = LoadCursorA(nullptr, IDC_ARROW);
  window_class.lpszClassName = class_name;
  if (!RegisterClassExA(&window_class) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
    ds::arena::release(state.arena);
    state.internal_state = nullptr;
    return false;
  }

  DWORD style = WS_OVERLAPPEDWINDOW;
  RECT window_rect{ 0, 0, width, height };
  if (!AdjustWindowRectEx(&window_rect, style, FALSE, 0)) {
    ds::arena::release(state.arena);
    state.internal_state = nullptr;
    return false;
  }
  s32 window_width = window_rect.right - window_rect.left;
  s32 window_height = window_rect.bottom - window_rect.top;
  if (x == CW_USEDEFAULT) x = (GetSystemMetrics(SM_CXSCREEN) - window_width) / 2;
  if (y == CW_USEDEFAULT) y = (GetSystemMetrics(SM_CYSCREEN) - window_height) / 2;

  native->window = CreateWindowExA(0, class_name,
    title != nullptr ? title : "Gaem-expr", style, x, y,
    window_width, window_height, nullptr, nullptr, instance, &state);
  if (native->window == nullptr) {
    ds::arena::release(state.arena);
    state.internal_state = nullptr;
    return false;
  }

  native->device_context = GetDC(native->window);
  if (native->device_context == nullptr) {
    DestroyWindow(native->window);
    ds::arena::release(state.arena);
    state.internal_state = nullptr;
    return false;
  }
  SetStretchBltMode(native->device_context, COLORONCOLOR);
  native->windowed_style = style;
  GetWindowPlacement(native->window, &native->windowed_placement);
  native->bitmap_info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  native->bitmap_info.bmiHeader.biWidth = width;
  native->bitmap_info.bmiHeader.biHeight = -height;
  native->bitmap_info.bmiHeader.biPlanes = 1;
  native->bitmap_info.bmiHeader.biBitCount = 32;
  native->bitmap_info.bmiHeader.biCompression = BI_RGB;

  state.running = true;
  ShowWindow(native->window, SW_SHOW);
  UpdateWindow(native->window);
  return true;
}

auto
shutdown(State& state) -> void
{
  auto* native = internal::internal_state(&state);
  if (native != nullptr) {
    if (native->device_context != nullptr && native->window != nullptr)
      ReleaseDC(native->window, native->device_context);
    if (native->window != nullptr) {
      SetWindowLongPtrA(native->window, GWLP_USERDATA, 0);
      DestroyWindow(native->window);
    }
  }
  if (state.arena.memory != nullptr)
    ds::arena::release(state.arena);
  state.internal_state = nullptr;
  state.running = false;
}

auto
update(State& state) -> bool
{
  if (!state.running || state.internal_state == nullptr)
    return false;
  MSG message{};
  while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
    if (message.message == WM_QUIT)
      state.running = false;
    TranslateMessage(&message);
    DispatchMessageA(&message);
  }
  return state.running;
}

// Pops one event. Native events are generated by update() on the window thread.
auto
poll_event(State& state, Event* event) -> bool
{
  assert(event != nullptr);
  auto* native = internal::internal_state(&state);
  if (native == nullptr || native->event_count == 0)
    return false;
  *event = native->events[native->event_read];
  native->event_read = (native->event_read + 1) % event_capacity;
  --native->event_count;
  return true;
}

auto
present(State& state) -> void
{
  auto* native = internal::internal_state(&state);
  if (!state.running || native == nullptr || native->device_context == nullptr)
    return;
  RECT client{};
  GetClientRect(native->window, &client);
  s32 width = client.right - client.left;
  s32 height = client.bottom - client.top;
  if (width > 0 && height > 0)
    StretchDIBits(native->device_context, 0, 0, width, height,
      0, 0, native->buffer_width, native->buffer_height, native->pixels,
      &native->bitmap_info, DIB_RGB_COLORS, SRCCOPY);
}

auto
set_fullscreen(State& state, bool fullscreen) -> void
{
  auto* native = internal::internal_state(&state);
  if (native == nullptr || native->fullscreen == fullscreen)
    return;
  if (fullscreen) {
    native->windowed_placement.length = sizeof(WINDOWPLACEMENT);
    GetWindowPlacement(native->window, &native->windowed_placement);
    native->windowed_style = (DWORD)GetWindowLongPtrA(native->window, GWL_STYLE);
    HMONITOR monitor = MonitorFromWindow(native->window, MONITOR_DEFAULTTONEAREST);
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoA(monitor, &info))
      return;
    SetWindowLongPtrA(native->window, GWL_STYLE,
      (native->windowed_style & ~WS_OVERLAPPEDWINDOW) | WS_POPUP);
    SetWindowPos(native->window, HWND_TOP, info.rcMonitor.left, info.rcMonitor.top,
      info.rcMonitor.right - info.rcMonitor.left,
      info.rcMonitor.bottom - info.rcMonitor.top, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
  } else {
    SetWindowLongPtrA(native->window, GWL_STYLE, native->windowed_style);
    SetWindowPlacement(native->window, &native->windowed_placement);
    SetWindowPos(native->window, nullptr, 0, 0, 0, 0,
      SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
  }
  native->fullscreen = fullscreen;
}

auto
screen_resolution() -> Resolution
{
  return { GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN) };
}

auto
time_ms() -> f64
{
  internal::initialize_performance_frequency();
  LARGE_INTEGER counter{};
  QueryPerformanceCounter(&counter);
  return (f64)counter.QuadPart * 1000.0 / (f64)internal::performance_frequency.QuadPart;
}

auto
sleep_ms(f64 milliseconds) -> void
{
  if (milliseconds <= 0.0)
    return;
  f64 max_sleep = (f64)std::numeric_limits<DWORD>::max();
  DWORD duration = (DWORD)(milliseconds >= max_sleep ? max_sleep : milliseconds);
  Sleep(duration);
}

enum class FileStatus : u8 { accessible, missing, inaccessible };

auto
file_exists(const char* path) -> FileStatus
{
  if (path == nullptr || path[0] == '\0')
    return FileStatus::missing;
  DWORD attributes = GetFileAttributesA(path);
  if (attributes == INVALID_FILE_ATTRIBUTES) {
    DWORD error = GetLastError();
    if (error == ERROR_ACCESS_DENIED || error == ERROR_SHARING_VIOLATION)
      return FileStatus::inaccessible;
    return FileStatus::missing;
  }
  if (attributes & FILE_ATTRIBUTE_DIRECTORY)
    return FileStatus::accessible;
  HANDLE file = CreateFileA(path, GENERIC_READ,
    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) {
    DWORD error = GetLastError();
    if (error == ERROR_ACCESS_DENIED || error == ERROR_SHARING_VIOLATION)
      return FileStatus::inaccessible;
    if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)
      return FileStatus::missing;
    return FileStatus::inaccessible;
  }
  CloseHandle(file);
  return FileStatus::accessible;
}

auto
create_mapped_file(MappedFile& file, const char* path, u64 size) -> bool
{
  assert(file.file == INVALID_HANDLE_VALUE && file.mapping == nullptr);
  if (path == nullptr || size > (u64)SIZE_MAX || size > (u64)INT64_MAX)
    return false;
  HANDLE output = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, nullptr,
    CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (output == INVALID_HANDLE_VALUE)
    return false;
  if (size == 0) {
    file.file = output;
    return true;
  }
  LARGE_INTEGER length{};
  length.QuadPart = (LONGLONG)size;
  if (!SetFilePointerEx(output, length, nullptr, FILE_BEGIN) || !SetEndOfFile(output)) {
    CloseHandle(output);
    return false;
  }
  HANDLE mapping = CreateFileMappingA(output, nullptr, PAGE_READWRITE,
    (DWORD)(size >> 32), (DWORD)size, nullptr);
  if (mapping == nullptr) {
    CloseHandle(output);
    return false;
  }
  void* data = MapViewOfFile(mapping, FILE_MAP_WRITE, 0, 0, (SIZE_T)size);
  if (data == nullptr) {
    CloseHandle(mapping);
    CloseHandle(output);
    return false;
  }
  file.data = data;
  file.size = size;
  file.file = output;
  file.mapping = mapping;
  return true;
}

auto
open_mapped_file_readonly(MappedFile& file, const char* path) -> bool
{
  assert(file.file == INVALID_HANDLE_VALUE && file.mapping == nullptr);
  if (path == nullptr)
    return false;
  HANDLE input = CreateFileA(path, GENERIC_READ,
    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (input == INVALID_HANDLE_VALUE)
    return false;
  LARGE_INTEGER length{};
  if (!GetFileSizeEx(input, &length) || length.QuadPart < 0 ||
      (u64)length.QuadPart > (u64)SIZE_MAX) {
    CloseHandle(input);
    return false;
  }
  file.file = input;
  file.size = (u64)length.QuadPart;
  if (file.size == 0)
    return true;
  HANDLE mapping = CreateFileMappingA(input, nullptr, PAGE_READONLY, 0, 0, nullptr);
  if (mapping == nullptr) {
    close_mapped_file(file);
    return false;
  }
  void* data = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
  if (data == nullptr) {
    CloseHandle(mapping);
    close_mapped_file(file);
    return false;
  }
  file.data = data;
  file.mapping = mapping;
  return true;
}

auto
close_mapped_file(MappedFile& file) -> void
{
  if (file.data != nullptr)
    UnmapViewOfFile(file.data);
  if (file.mapping != nullptr)
    CloseHandle(file.mapping);
  if (file.file != INVALID_HANDLE_VALUE)
    CloseHandle(file.file);
  file = {};
  file.file = INVALID_HANDLE_VALUE;
}

auto
available_memory() -> u64
{
  MEMORYSTATUSEX memory{};
  memory.dwLength = sizeof(memory);
  return GlobalMemoryStatusEx(&memory) ? memory.ullAvailPhys : 0;
}

auto
stop(State& state) -> void
{
  state.running = false;
}

// Thread objects must remain at a stable address until join() completes.
auto
thread_start(Thread& thread, ThreadFn fn, void* arg) -> void
{
  assert(thread.handle == 0 && fn != nullptr);
  thread.fn = fn;
  thread.arg = arg;
  thread.handle = _beginthreadex(nullptr, 0, internal::thread_entry, &thread, 0, nullptr);
  assert(thread.handle != 0);
}

auto
thread_join(Thread& thread) -> void
{
  assert(thread.handle != 0);
  HANDLE handle = (HANDLE)thread.handle;
  DWORD result = WaitForSingleObject(handle, INFINITE);
  assert(result == WAIT_OBJECT_0);
  CloseHandle(handle);
  thread = {};
}

auto mutex_init(Mutex& mutex) -> void { mutex.native = SRWLOCK_INIT; }
auto mutex_destroy(Mutex&) -> void {}
auto mutex_lock(Mutex& mutex) -> void { AcquireSRWLockExclusive(&mutex.native); }
auto mutex_unlock(Mutex& mutex) -> void { ReleaseSRWLockExclusive(&mutex.native); }
auto condition_init(Condition& condition) -> void { condition.native = CONDITION_VARIABLE_INIT; }
auto condition_destroy(Condition&) -> void {}
auto condition_wait(Condition& condition, Mutex& mutex) -> void
{
  BOOL ok = SleepConditionVariableSRW(&condition.native, &mutex.native, INFINITE, 0);
  assert(ok != 0);
}
auto condition_signal(Condition& condition) -> void { WakeConditionVariable(&condition.native); }
auto condition_broadcast(Condition& condition) -> void { WakeAllConditionVariable(&condition.native); }

auto
logical_core_count() -> s32
{
  SYSTEM_INFO info{};
  GetSystemInfo(&info);
  return info.dwNumberOfProcessors > 0 ? (s32)info.dwNumberOfProcessors : 1;
}

}
