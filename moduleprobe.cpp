#include <windows.h>
#include <tlhelp32.h>
#include <cstdio>
#include <cwchar>

int main() {
    // This diagnostic only examines its own process. No external PID is accepted.
    const DWORD pid = GetCurrentProcessId();
    HANDLE snapshot = INVALID_HANDLE_VALUE;
    for (int attempt = 0; attempt < 4; ++attempt) {
        snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, pid);
        if (snapshot != INVALID_HANDLE_VALUE) break;
        DWORD error = GetLastError();
        if (error != ERROR_BAD_LENGTH || attempt == 3) {
            std::fwprintf(stderr, L"CreateToolhelp32Snapshot failed: %lu\n", static_cast<unsigned long>(error));
            return 1;
        }
    }
    MODULEENTRY32W entry = {};
    entry.dwSize = sizeof(entry);
    if (!Module32FirstW(snapshot, &entry)) {
        DWORD error = GetLastError();
        CloseHandle(snapshot);
        std::fwprintf(stderr, L"Module32FirstW failed: %lu\n", static_cast<unsigned long>(error));
        return 1;
    }
    std::wprintf(L"Own PID: %lu\n", static_cast<unsigned long>(pid));
    std::wprintf(L"Base | Size | Signature | Module\n");
    unsigned count = 0;
    bool allValid = true;
    do {
        unsigned char bytes[2] = {};
        SIZE_T read = 0;
        BOOL ok = ReadProcessMemory(GetCurrentProcess(), entry.modBaseAddr, bytes, sizeof(bytes), &read);
        DWORD error = ok ? ERROR_PARTIAL_COPY : GetLastError();
        bool mz = ok && read == sizeof(bytes) && bytes[0] == 'M' && bytes[1] == 'Z';
        if (!mz) allValid = false;
        std::wprintf(L"%p | %lu | %02X %02X (%ls) | %ls\n",
                     static_cast<void*>(entry.modBaseAddr), static_cast<unsigned long>(entry.modBaseSize),
                     static_cast<unsigned>(bytes[0]), static_cast<unsigned>(bytes[1]),
                     mz ? L"MZ" : L"INVALID", entry.szModule);
        if (!ok || read != sizeof(bytes))
            std::fwprintf(stderr, L"ReadProcessMemory(self) failed: %lu\n", static_cast<unsigned long>(error));
        ++count;
    } while (Module32NextW(snapshot, &entry));
    DWORD endError = GetLastError();
    CloseHandle(snapshot);
    if (endError != ERROR_NO_MORE_FILES) {
        std::fwprintf(stderr, L"Module32NextW failed: %lu\n", static_cast<unsigned long>(endError));
        return 1;
    }
    std::wprintf(L"Modules: %u\nStatus: %ls\n", count, allValid ? L"OK" : L"FAILED");
    return allValid && count > 0 ? 0 : 1;
}
