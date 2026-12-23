// Stand-in for SLE3D.dll: slemain reports the SLE_SOLVER value it sees, read the
// way the Fortran solver reads it (the Win32 process environment).
#include <windows.h>

#include <string>

namespace {
void (*messageCallback)(const char*) = nullptr;
}

extern "C" __declspec(dllexport) void sle_set_message_callback(void (*callback)(const char*)) {
  messageCallback = callback;
}

extern "C" __declspec(dllexport) void slemain(const long long*, const long long*) {
  char value[64];
  const DWORD length = GetEnvironmentVariableA("SLE_SOLVER", value, sizeof value);
  const std::string line = "SLE_SOLVER=" + (length ? std::string(value, length) : std::string("<unset>"));
  if (messageCallback) messageCallback(line.c_str());
}
