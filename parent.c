#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include <fcntl.h>
#include <io.h>

static int error(const char *name)
{
    DWORD code = GetLastError();
    fprintf(stderr, "%s failed (Windows error %lu)\n", name, code);
    return 1;
}

static int print_results(HANDLE pipe)
{
    char buffer[4096];
    DWORD count;
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);

    for (;;) {
        if (!ReadFile(pipe, buffer, sizeof(buffer), &count, NULL)) {
            if (GetLastError() == ERROR_BROKEN_PIPE)
                return 0;
            return error("ReadFile");
        }
        if (count == 0)
            return 0;

        DWORD offset = 0;
        while (offset < count) {
            DWORD written;
            if (!WriteFile(output, buffer + offset, count - offset,
                           &written, NULL))
                return error("WriteFile");
            if (!written) {
                fprintf(stderr, "Cannot write output\n");
                return 1;
            }
            offset += written;
        }
    }
}

int main(void)
{
    wchar_t filename[4096], app[MAX_PATH];
    fprintf(stderr, "Enter filename: ");
    if (_isatty(_fileno(stdin)))
        _setmode(_fileno(stdin), _O_U16TEXT);
    if (!fgetws(filename, 4096, stdin)) {
        fprintf(stderr, "Cannot read filename\n");
        return 1;
    }
    filename[wcscspn(filename, L"\r\n")] = 0;
    if (!filename[0] || wcslen(filename) == 4095) {
        fprintf(stderr, "Invalid filename\n");
        return 1;
    }

    DWORD size = GetModuleFileNameW(NULL, app, MAX_PATH);
    if (!size || size >= MAX_PATH)
        return error("GetModuleFileNameW");
    wchar_t *name = wcsrchr(app, L'\\');
    if (!name || name - app + 11 > MAX_PATH) {
        fprintf(stderr, "Invalid program path\n");
        return 1;
    }
    wcscpy_s(name + 1, MAX_PATH - (name + 1 - app), L"child.exe");

    SECURITY_ATTRIBUTES sa = {sizeof(sa), NULL, TRUE};
    HANDLE file = CreateFileW(filename, GENERIC_READ, FILE_SHARE_READ,
                              &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return error("CreateFileW");

    HANDLE reader = NULL, writer = NULL;
    int result = 1;
    if (!CreatePipe(&reader, &writer, &sa, 0)) {
        error("CreatePipe");
        CloseHandle(file);
        return 1;
    }
    if (!SetHandleInformation(reader, HANDLE_FLAG_INHERIT, 0)) {
        error("SetHandleInformation");
        goto cleanup;
    }

    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi = {0};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = file;
    si.hStdOutput = writer;
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);

    if (!CreateProcessW(app, NULL, NULL, NULL, TRUE, 0, NULL, NULL,
                        &si, &pi)) {
        error("CreateProcessW");
        goto cleanup;
    }
    CloseHandle(pi.hThread);
    CloseHandle(file);
    CloseHandle(writer);
    result = print_results(reader);
    CloseHandle(reader);

    DWORD code;
    if (WaitForSingleObject(pi.hProcess, INFINITE) != WAIT_OBJECT_0)
        result = error("WaitForSingleObject");
    else if (!GetExitCodeProcess(pi.hProcess, &code))
        result = error("GetExitCodeProcess");
    else if (code != 0) {
        fprintf(stderr, "Child failed (code %lu)\n", code);
        result = 1;
    }
    CloseHandle(pi.hProcess);
    return result;

cleanup:
    CloseHandle(file);
    CloseHandle(reader);
    CloseHandle(writer);
    return 1;
}
