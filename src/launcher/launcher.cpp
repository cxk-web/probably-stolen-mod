// ProbablyStolenMod launcher: single-file one-click delivery for Probably Stolen.
// Appended payload layout: [stub.exe][PROBABLYSTOLENMOD_PAYLOAD_v1][u64 size][dll].
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char kMarker[] = "PROBABLYSTOLENMOD_PAYLOAD_v1";
static const wchar_t kGameExe[] = L"Probably Stolen.exe";
static const wchar_t kGameClass[] = L"UnityWndClass";
static const wchar_t kOverlayClass[] = L"ProbablyStolenModOverlay";
static const wchar_t kAliveMutex[] = L"Local\\ProbablyStolenMod_Alive";
static const wchar_t kUnloadEvent[] = L"Local\\ProbablyStolenMod_Unload";

static void Say(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char buf[2048];
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    printf("%s\n", buf);
    fflush(stdout);
}

static DWORD FindGamePid(const wchar_t* exeName) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    DWORD pid = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exeName) == 0) {
                pid = pe.th32ProcessID;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

static bool HasExistingOverlay() {
    if (FindWindowW(kOverlayClass, nullptr) != nullptr) return true;
    HANDLE hm = OpenMutexW(SYNCHRONIZE, FALSE, kAliveMutex);
    if (hm) {
        CloseHandle(hm);
        return true;
    }
    return false;
}

static void SignalUnload() {
    HANDLE he = OpenEventW(EVENT_MODIFY_STATE, FALSE, kUnloadEvent);
    if (he) {
        SetEvent(he);
        CloseHandle(he);
    }
}

static bool IsElevated() {
    HANDLE tok = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) return false;
    TOKEN_ELEVATION el{};
    DWORD cb = 0;
    BOOL ok = GetTokenInformation(tok, TokenElevation, &el, sizeof(el), &cb);
    CloseHandle(tok);
    return ok && el.TokenIsElevated != 0;
}

static void EnsureTempDir(wchar_t* outDir, size_t cap) {
    wchar_t tmp[MAX_PATH]{};
    GetTempPathW(MAX_PATH, tmp);
    swprintf(outDir, cap, L"%lsshenkong", tmp);
    CreateDirectoryW(outDir, nullptr);
}

static bool IsRunningFromTempDir() {
    wchar_t self[MAX_PATH]{}, dir[MAX_PATH]{};
    if (!GetModuleFileNameW(nullptr, self, MAX_PATH)) return false;
    EnsureTempDir(dir, MAX_PATH);
    size_t n = wcslen(dir);
    return n > 0 && _wcsnicmp(self, dir, n) == 0 && (self[n] == L'\\' || self[n] == L'/');
}

static int LoadModIntoProcess(DWORD pid, const wchar_t* dllPath, DWORD* outErr) {
    wchar_t absPath[MAX_PATH]{};
    if (GetFullPathNameW(dllPath, MAX_PATH, absPath, nullptr) == 0) {
        wcsncpy(absPath, dllPath, MAX_PATH - 1);
        absPath[MAX_PATH - 1] = 0;
    }
    HANDLE hp = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!hp) {
        DWORD access = PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
                       PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ;
        hp = OpenProcess(access, FALSE, pid);
    }
    if (!hp) {
        DWORD err = GetLastError();
        if (outErr) *outErr = err;
        if (err == ERROR_ACCESS_DENIED) return -1;
        Say("[!] OpenProcess failed, err=%lu", err);
        return 0;
    }
    size_t cb = (wcslen(absPath) + 1) * sizeof(wchar_t);
    void* remote = VirtualAllocEx(hp, nullptr, cb, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) {
        DWORD err = GetLastError();
        if (outErr) *outErr = err;
        CloseHandle(hp);
        if (err == ERROR_ACCESS_DENIED) return -1;
        Say("[!] VirtualAllocEx failed, err=%lu", err);
        return 0;
    }
    if (!WriteProcessMemory(hp, remote, absPath, cb, nullptr)) {
        DWORD err = GetLastError();
        if (outErr) *outErr = err;
        VirtualFreeEx(hp, remote, 0, MEM_RELEASE);
        CloseHandle(hp);
        if (err == ERROR_ACCESS_DENIED) return -1;
        Say("[!] WriteProcessMemory failed, err=%lu", err);
        return 0;
    }
    HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
    auto loadLib = (LPTHREAD_START_ROUTINE)(void*)GetProcAddress(k32, "LoadLibraryW");
    HANDLE th = CreateRemoteThread(hp, nullptr, 0, loadLib, remote, 0, nullptr);
    if (!th) {
        DWORD err = GetLastError();
        if (outErr) *outErr = err;
        VirtualFreeEx(hp, remote, 0, MEM_RELEASE);
        CloseHandle(hp);
        if (err == ERROR_ACCESS_DENIED) return -1;
        Say("[!] CreateRemoteThread failed, err=%lu", err);
        return 0;
    }
    WaitForSingleObject(th, 15000);
    DWORD code = 0;
    GetExitCodeThread(th, &code);
    VirtualFreeEx(hp, remote, 0, MEM_RELEASE);
    CloseHandle(th);
    CloseHandle(hp);
    if (code == 0) {
        Say("[!] LoadLibraryW returned 0 (dll=%ls)", absPath);
        return 0;
    }
    Say("[+] DLL loaded! pid=%lu hmod=0x%lx", pid, code);
    return 1;
}

static bool ExtractPayload(const wchar_t* outPath) {
    wchar_t self[MAX_PATH];
    if (!GetModuleFileNameW(nullptr, self, MAX_PATH)) return false;
    HANDLE f = CreateFileW(self, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz{};
    GetFileSizeEx(f, &sz);
    const DWORD markLen = (DWORD)strlen(kMarker);
    char* buf = (char*)malloc((size_t)sz.QuadPart);
    DWORD got = 0;
    if (!buf || !ReadFile(f, buf, (DWORD)sz.QuadPart, &got, nullptr)) {
        CloseHandle(f);
        free(buf);
        return false;
    }
    CloseHandle(f);
    long long at = -1;
    for (long long i = (long long)got - (long long)markLen - 8; i >= 0; --i) {
        if (!memcmp(buf + i, kMarker, markLen)) {
            at = i;
            break;
        }
    }
    if (at < 0) {
        Say("[!] Embedded payload not found (stub mode; pass --dll <path>)");
        free(buf);
        return false;
    }
    unsigned long long dllSize = *(unsigned long long*)(buf + at + markLen);
    long long dllOff = at + markLen + 8;
    if (dllSize == 0 || dllOff + (long long)dllSize > got) {
        free(buf);
        return false;
    }
    HANDLE o = CreateFileW(outPath, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (o == INVALID_HANDLE_VALUE) {
        free(buf);
        return false;
    }
    DWORD wrote = 0;
    bool ok = WriteFile(o, buf + dllOff, (DWORD)dllSize, &wrote, nullptr) && wrote == dllSize;
    CloseHandle(o);
    free(buf);
    if (ok) Say("[+] Extracted mod DLL: %ls (%llu B)", outPath, dllSize);
    return ok;
}

static int Finish(int rc, bool noPause) {
    if (!noPause) {
        if (rc == 0) Sleep(2000);
        else {
            Say("\nPress Enter to exit...");
            getchar();
        }
    }
    return rc;
}

static bool ReexecFromTemp(const wchar_t* extDll, const wchar_t* launchPath, bool noPause, DWORD* outExit) {
    wchar_t self[MAX_PATH], dir[MAX_PATH], runner[MAX_PATH];
    if (!GetModuleFileNameW(nullptr, self, MAX_PATH)) return false;
    EnsureTempDir(dir, MAX_PATH);
    swprintf(runner, MAX_PATH, L"%ls\\ProbablyStolenMod_runner_%lu.exe", dir, GetCurrentProcessId());
    if (!CopyFileW(self, runner, FALSE)) return false;

    wchar_t cmd[2048];
    int n = swprintf(cmd, 2048, L"\"%ls\" --reexec", runner);
    if (noPause && n > 0) n += swprintf(cmd + n, 2048 - n, L" --no-pause");
    if (extDll && n > 0) n += swprintf(cmd + n, 2048 - n, L" --dll \"%ls\"", extDll);
    if (launchPath && n > 0) n += swprintf(cmd + n, 2048 - n, L" --launch \"%ls\"", launchPath);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(runner, cmd, nullptr, nullptr, FALSE, 0, nullptr, dir, &si, &pi)) return false;
    WaitForSingleObject(pi.hProcess, 120000);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    if (outExit) *outExit = code;
    return true;
}

static bool ElevateSelf(const wchar_t* extDll, const wchar_t* launchPath, bool noPause, DWORD* outExit) {
    wchar_t self[MAX_PATH];
    if (!GetModuleFileNameW(nullptr, self, MAX_PATH)) return false;
    wchar_t params[2048];
    int n = swprintf(params, 2048, L"--reexec --elevated");
    if (noPause && n > 0) n += swprintf(params + n, 2048 - n, L" --no-pause");
    if (extDll && n > 0) n += swprintf(params + n, 2048 - n, L" --dll \"%ls\"", extDll);
    if (launchPath && n > 0) n += swprintf(params + n, 2048 - n, L" --launch \"%ls\"", launchPath);

    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = L"runas";
    sei.lpFile = self;
    sei.lpParameters = params;
    sei.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&sei)) return false;
    if (sei.hProcess) {
        WaitForSingleObject(sei.hProcess, 120000);
        DWORD code = 1;
        GetExitCodeProcess(sei.hProcess, &code);
        CloseHandle(sei.hProcess);
        if (outExit) *outExit = code;
    }
    return true;
}

int wmain(int argc, wchar_t** argv) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleTitleW(L"ProbablyStolenMod Launcher");

    const wchar_t* launchPath = nullptr;
    const wchar_t* externalDll = nullptr;
    bool unload = false, noPause = false, reexec = false, elevatedFlag = false;

    for (int i = 1; i < argc; ++i) {
        if (!_wcsicmp(argv[i], L"--launch") && i + 1 < argc) launchPath = argv[++i];
        else if (!_wcsicmp(argv[i], L"--dll") && i + 1 < argc) externalDll = argv[++i];
        else if (!_wcsicmp(argv[i], L"--unload") || !_wcsicmp(argv[i], L"--eject")) unload = true;
        else if (!_wcsicmp(argv[i], L"--no-pause")) noPause = true;
        else if (!_wcsicmp(argv[i], L"--reexec")) reexec = true;
        else if (!_wcsicmp(argv[i], L"--elevated")) elevatedFlag = true;
        else if (!_wcsicmp(argv[i], L"--help")) {
            Say("ProbablyStolenMod [--launch <game.exe>] [--dll <path>] [--unload] [--no-pause]");
            return 0;
        }
    }
    if (unload) {
        SignalUnload();
        Say("[*] Unload event signaled (%ls)", kUnloadEvent);
        for (int i = 0; i < 30 && HasExistingOverlay(); ++i) Sleep(100);
        Say("[*] Overlay alive after wait: %s", HasExistingOverlay() ? "YES" : "NO");
        return Finish(0, noPause);
    }

    wchar_t absExternal[MAX_PATH]{};
    if (externalDll) {
        if (GetFullPathNameW(externalDll, MAX_PATH, absExternal, nullptr) > 0) {
            externalDll = absExternal;
        }
    }

    if (!reexec && !externalDll && !IsRunningFromTempDir()) {
        DWORD subRc = 1;
        if (ReexecFromTemp(externalDll, launchPath, noPause, &subRc)) return (int)subRc;
    }

    Say("==============================================");
    Say("  ProbablyStolenMod Launcher (Probably Stolen)");
    Say("==============================================");

    DWORD pid = FindGamePid(kGameExe);
    if (!pid && launchPath) {
        Say("[*] Launching game: %ls", launchPath);
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        wchar_t cmd[1024];
        swprintf(cmd, 1024, L"\"%ls\"", launchPath);
        if (CreateProcessW(launchPath, cmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            for (int i = 0; i < 120 && !pid; ++i) { Sleep(500); pid = FindGamePid(kGameExe); }
            for (int i = 0; i < 60 && !FindWindowW(kGameClass, nullptr); ++i) Sleep(250);
            Sleep(2500);
        }
    } else if (!pid) {
        Say("[*] Waiting for %ls (up to 60s)...", kGameExe);
        for (int i = 0; i < 120 && !pid; ++i) { Sleep(500); pid = FindGamePid(kGameExe); }
        if (pid) {
            for (int i = 0; i < 60 && !FindWindowW(kGameClass, nullptr); ++i) Sleep(250);
            Sleep(2000);
        }
    }

    if (!pid) {
        Say("[!] %ls not found. Please start the game first.", kGameExe);
        return Finish(1, noPause);
    }
    Say("[*] Found %ls (PID=%lu)", kGameExe, pid);

    if (!externalDll && HasExistingOverlay()) {
        Say("[*] Existing ProbablyStolenMod detected, unloading old instance...");
        SignalUnload();
        for (int i = 0; i < 40 && HasExistingOverlay(); ++i) Sleep(100);
        Sleep(250);
    }

    wchar_t dllPath[MAX_PATH];
    if (externalDll) {
        wcsncpy(dllPath, externalDll, MAX_PATH - 1);
        dllPath[MAX_PATH - 1] = 0;
    } else {
        wchar_t dir[MAX_PATH];
        EnsureTempDir(dir, MAX_PATH);
        swprintf(dllPath, MAX_PATH, L"%ls\\ProbablyStolenMod_%lu.dll", dir, GetTickCount());
        if (!ExtractPayload(dllPath)) return Finish(1, noPause);
    }

    DWORD injErr = 0;
    int st = LoadModIntoProcess(pid, dllPath, &injErr);
    if (st < 0) {
        if (!elevatedFlag && !IsElevated()) {
            Say("[*] Access denied (err=%lu), retrying elevated...", injErr);
            DWORD elevRc = 1;
            if (ElevateSelf(externalDll, launchPath, noPause, &elevRc)) return (int)elevRc;
        }
        Say("[!] Permission denied (err=%lu). Please run as Administrator.", injErr);
        return Finish(1, noPause);
    }
    if (st == 0) return Finish(1, noPause);

    Say("[+] Done! Press INSERT in-game to toggle menu, END to safely unload.");
    return Finish(0, noPause);
}
