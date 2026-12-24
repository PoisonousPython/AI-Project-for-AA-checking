#include "aacheck.hpp"

#include <windows.h>
#include <tlhelp32.h>

#include <system_error>

namespace aacheck {
namespace {

ProcessInfo read_modules(const PROCESSENTRY32W& entry) {
    ProcessInfo info;
    info.pid = entry.th32ProcessID;
    info.name = entry.szExeFile;
    const HANDLE snapshot = CreateToolhelp32Snapshot(
        TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, info.pid);
    if (snapshot == INVALID_HANDLE_VALUE) {
        info.error = L"CreateToolhelp32Snapshot(modules) failed: " +
            std::to_wstring(GetLastError());
        return info;
    }
    MODULEENTRY32W module{};
    module.dwSize = sizeof(module);
    if (!Module32FirstW(snapshot, &module)) {
        info.error = L"Module32FirstW failed: " + std::to_wstring(GetLastError());
        CloseHandle(snapshot);
        return info;
    }
    do {
        info.modules.push_back(module.szExePath);
    } while (Module32NextW(snapshot, &module));
    const auto error = GetLastError();
    if (error != ERROR_NO_MORE_FILES) {
        info.error = L"Module32NextW failed: " + std::to_wstring(error);
    }
    CloseHandle(snapshot);
    return info;
}

void close_process_snapshot(HANDLE snapshot) {
    const auto error = GetLastError();
    CloseHandle(snapshot);
    if (error != ERROR_NO_MORE_FILES) {
        throw std::system_error(
            static_cast<int>(error), std::system_category(), "Process32NextW");
    }
}

}

std::vector<ProcessInfo> enumerate_processes() {
    const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        throw std::system_error(
            static_cast<int>(GetLastError()), std::system_category(), "CreateToolhelp32Snapshot");
    }
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (!Process32FirstW(snapshot, &entry)) {
        const auto error = GetLastError();
        CloseHandle(snapshot);
        throw std::system_error(
            static_cast<int>(error), std::system_category(), "Process32FirstW");
    }
    std::vector<ProcessInfo> result;
    do {
        if (entry.th32ProcessID != GetCurrentProcessId()) {
            result.push_back(read_modules(entry));
        }
    } while (Process32NextW(snapshot, &entry));
    close_process_snapshot(snapshot);
    return result;
}

}
