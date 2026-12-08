#include <windows.h>
#include <tlhelp32.h>
#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <limits>

static int fail(const char* operation, DWORD error) {
    std::fprintf(stderr, "%s failed: GetLastError=%lu\n", operation,
                 static_cast<unsigned long>(error));
    return 1;
}

int main(int argc, char** argv) {
    if (argc != 2 || !argv[1][0]) {
        std::fprintf(stderr, "Usage: memprobe.exe <PID>\n");
        return 1;
    }
    for (const char* p = argv[1]; *p; ++p) {
        if (*p < '0' || *p > '9') {
            std::fprintf(stderr, "Invalid PID\n");
            return 1;
        }
    }
    errno = 0;
    char* end = nullptr;
    const unsigned long long value = std::strtoull(argv[1], &end, 10);
    if (errno == ERANGE || *end || value == 0 ||
        value > (std::numeric_limits<DWORD>::max)()) {
        std::fprintf(stderr, "Invalid PID\n");
        return 1;
    }
    const DWORD pid = static_cast<DWORD>(value);
    std::printf("PID: %lu\n", static_cast<unsigned long>(pid));
    HANDLE process = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
    if (!process) return fail("OpenProcess", GetLastError());

    HANDLE snapshot = INVALID_HANDLE_VALUE;
    for (int attempt = 0; attempt < 4; ++attempt) {
        snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
        if (snapshot != INVALID_HANDLE_VALUE) break;
        const DWORD error = GetLastError();
        if (error != ERROR_BAD_LENGTH || attempt == 3) {
            CloseHandle(process);
            return fail("CreateToolhelp32Snapshot", error);
        }
    }
    MODULEENTRY32W module = {};
    module.dwSize = sizeof(module);
    if (!Module32FirstW(snapshot, &module)) {
        const DWORD error = GetLastError();
        CloseHandle(snapshot);
        CloseHandle(process);
        return fail("Module32FirstW", error);
    }
    CloseHandle(snapshot);
    std::printf("Base address: %p\n", static_cast<void*>(module.modBaseAddr));

    unsigned char bytes[8] = {};
    SIZE_T read = 0;
    const BOOL ok = ReadProcessMemory(process, module.modBaseAddr, bytes, sizeof(bytes), &read);
    const DWORD error = ok ? ERROR_PARTIAL_COPY : GetLastError();
    CloseHandle(process);
    if (!ok || read != sizeof(bytes)) return fail("ReadProcessMemory", error);

    std::printf("Bytes:");
    for (const auto byte : bytes) std::printf(" %02X", static_cast<unsigned>(byte));
    std::printf("\n");
    return 0;
}
