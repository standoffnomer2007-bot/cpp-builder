#include <windows.h>

extern "C" void DummyExport() {}

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH)
        OutputDebugStringW(L"emptydll attached\n");
    return TRUE;
}
