#include <windows.h>
#include <cstdio>
#include <cwchar>
#include <string>

int wmain(int argc, wchar_t** argv) {
    if (argc != 2 || !argv[1][0]) {
        std::fwprintf(stderr, L"Usage: pluginhost.exe <path-to-dll>\n");
        return 1;
    }
    DWORD n = GetFullPathNameW(argv[1], 0, nullptr, nullptr);
    if (!n) {
        std::fwprintf(stderr, L"GetFullPathNameW failed: %lu\n", static_cast<unsigned long>(GetLastError()));
        return 1;
    }
    std::wstring path(n, L'\0');
    DWORD written = GetFullPathNameW(argv[1], n, path.data(), nullptr);
    if (!written || written >= n) {
        std::fwprintf(stderr, L"GetFullPathNameW failed or path changed\n");
        return 1;
    }
    path.resize(written);
    std::wprintf(L"Path: %ls\n", path.c_str());
    HMODULE module = LoadLibraryW(path.c_str());
    if (!module) {
        std::fwprintf(stderr, L"LoadLibraryW failed: %lu\n", static_cast<unsigned long>(GetLastError()));
        return 1;
    }
    std::wprintf(L"HMODULE: %p\n", static_cast<void*>(module));
    FARPROC proc = GetProcAddress(module, "DummyExport");
    if (!proc) {
        DWORD error = GetLastError();
        FreeLibrary(module);
        std::fwprintf(stderr, L"GetProcAddress failed: %lu\n", static_cast<unsigned long>(error));
        return 2;
    }
    std::wprintf(L"Export address: %p\n", reinterpret_cast<void*>(proc));
    using Export = void (*)();
    reinterpret_cast<Export>(proc)();
    std::wprintf(L"DummyExport called\n");
    if (!FreeLibrary(module)) {
        std::fwprintf(stderr, L"FreeLibrary failed: %lu\n", static_cast<unsigned long>(GetLastError()));
        return 3;
    }
    std::wprintf(L"Status: OK\n");
    return 0;
}
