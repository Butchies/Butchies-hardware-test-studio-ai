// Winziger Starter ohne Qt: entpackt die Oberfläche des Installers (Ordner "ui" im angehängten ZIP)
// in den Temp-Ordner, startet sie und räumt danach auf. So ist die Setup-Datei eine einzige EXE.
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>

static bool run(const std::wstring &cmd, bool hidden, DWORD *code)
{
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    if (hidden) { si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE; }
    PROCESS_INFORMATION pi{};
    std::wstring c = cmd;
    if (!CreateProcessW(nullptr, c.data(), nullptr, nullptr, FALSE, hidden ? CREATE_NO_WINDOW : 0, nullptr, nullptr, &si, &pi))
        return false;
    WaitForSingleObject(pi.hProcess, INFINITE);
    if (code) GetExitCodeProcess(pi.hProcess, code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return true;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    wchar_t self[MAX_PATH];
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    HANDLE f = CreateFileW(self, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return 1;
    LARGE_INTEGER total{};
    GetFileSizeEx(f, &total);
    unsigned char tail[16]{};
    LARGE_INTEGER pos; pos.QuadPart = total.QuadPart - 16;
    DWORD rd = 0;
    SetFilePointerEx(f, pos, nullptr, FILE_BEGIN);
    ReadFile(f, tail, 16, &rd, nullptr);
    unsigned long long size = 0;
    memcpy(&size, tail, 8);
    if (rd != 16 || memcmp(tail + 8, "HTSPAYL1", 8) != 0 || (long long)size <= 0 || (long long)size > total.QuadPart - 16) {
        MessageBoxW(nullptr, L"Die Programmdaten fehlen in dieser Setup-Datei. Bitte lade den Installer erneut herunter.",
                    L"Butchies Hardware Test Studio AI", MB_ICONERROR);
        return 2;
    }
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    std::wstring base = std::wstring(tmp) + L"hts_setup_" + std::to_wstring(GetTickCount64());
    std::wstring zip = base + L".zip";
    CreateDirectoryW(base.c_str(), nullptr);

    // ZIP-Teil in eine Datei kopieren
    HANDLE o = CreateFileW(zip.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, nullptr);
    if (o == INVALID_HANDLE_VALUE) return 3;
    pos.QuadPart = total.QuadPart - 16 - (long long)size;
    SetFilePointerEx(f, pos, nullptr, FILE_BEGIN);
    static unsigned char buf[1 << 20];
    unsigned long long left = size;
    while (left > 0) {
        DWORD want = left > sizeof(buf) ? (DWORD)sizeof(buf) : (DWORD)left, got = 0, wr = 0;
        if (!ReadFile(f, buf, want, &got, nullptr) || got == 0) break;
        WriteFile(o, buf, got, &wr, nullptr);
        left -= got;
    }
    CloseHandle(o);
    CloseHandle(f);
    if (left != 0) return 4;

    // nur die Oberfläche ("ui/") entpacken
    std::wstring ps =
        L"powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -Command \""
        L"Add-Type -AssemblyName System.IO.Compression.FileSystem; "
        L"$z=[IO.Compression.ZipFile]::OpenRead('" + zip + L"'); "
        L"foreach($e in $z.Entries){ if($e.FullName -like 'ui/*' -and -not $e.FullName.EndsWith('/')){ "
        L"$t=Join-Path '" + base + L"' $e.FullName.Substring(3); "
        L"New-Item -ItemType Directory -Force (Split-Path $t) | Out-Null; "
        L"[IO.Compression.ZipFileExtensions]::ExtractToFile($e,$t,$true) } }; $z.Dispose()\"";
    DWORD code = 1;
    run(ps, true, &code);
    DeleteFileW(zip.c_str());

    std::wstring ui = base + L"\\HtsSetup.exe";
    if (GetFileAttributesW(ui.c_str()) == INVALID_FILE_ATTRIBUTES) {
        MessageBoxW(nullptr, L"Die Oberfläche des Installers konnte nicht entpackt werden.",
                    L"Butchies Hardware Test Studio AI", MB_ICONERROR);
        return 5;
    }
    std::wstring cmd = L"\"" + ui + L"\" --source \"" + self + L"\"";
    run(cmd, false, &code);

    // aufräumen (nach dem Beenden)
    std::wstring clean = L"cmd.exe /c ping 127.0.0.1 -n 3 >nul & rmdir /s /q \"" + base + L"\"";
    STARTUPINFOW si{}; si.cb = sizeof(si); PROCESS_INFORMATION pi{};
    if (CreateProcessW(nullptr, clean.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | DETACHED_PROCESS, nullptr, nullptr, &si, &pi)) {
        CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    }
    return (int)code;
}
