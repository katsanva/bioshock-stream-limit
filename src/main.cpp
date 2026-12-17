// Loaded by Ultimate ASI Loader as an early plugin (plugin.rc), so DllMain runs before the game's entry point and
// long before the engine allocates its streaming buffer. Only memory patching and file writes happen here: this runs
// under the loader lock.
#include "patch.h"

#include <windows.h>

#include <cstdio>
#include <cstring>

namespace {

bool write(uint8_t* at, uint32_t value) {
    DWORD old = 0;
    if (!VirtualProtect(at, sizeof value, PAGE_EXECUTE_READWRITE, &old)) return false;
    std::memcpy(at, &value, sizeof value);
    VirtualProtect(at, sizeof value, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, sizeof value);
    return true;
}

bsl::Image hostImage() {
    auto* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
    return {base, nt->FileHeader.TimeDateStamp, nt->OptionalHeader.SizeOfImage};
}

// One line in BioshockStreamLimit.log beside the plugin, rewritten on every start.
void log(HMODULE self, const char* text) {
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(self, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return;
    wchar_t* dot = wcsrchr(path, L'.');
    if (!dot || MAX_PATH - (dot - path) < 5) return;
    wcscpy_s(dot, MAX_PATH - (dot - path), L".log");

    const HANDLE file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    char line[256];
    const int n = std::snprintf(line, sizeof line, "BioshockStreamLimit %s: %s\r\n", BSL_VERSION, text);
    DWORD written = 0;
    if (n > 0) WriteFile(file, line, static_cast<DWORD>(n), &written, nullptr);
    CloseHandle(file);
}

} // namespace

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(instance);
        log(instance, bsl::describe(bsl::apply(hostImage(), write)));
    }
    return TRUE;
}
