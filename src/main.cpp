#include <filesystem>
#include <string>
#include <vector>

#include "menu.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

namespace fs = std::filesystem;

fs::path executableDirectory() {
#ifdef _WIN32
    wchar_t buffer[MAX_PATH];
    const DWORD size = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (size > 0 && size < MAX_PATH) {
        return fs::path(std::wstring(buffer, size)).parent_path();
    }
#endif
    return fs::current_path();
}

std::string findCollectionsRoot() {
    const fs::path exeDirectory = executableDirectory();
    const std::vector<fs::path> candidates = {
        fs::path("data/collections"),
        exeDirectory / "data/collections",
        exeDirectory / "../data/collections",
        exeDirectory / "../../data/collections",
    };
    for (const fs::path& candidate : candidates) {
        std::error_code error;
        if (fs::exists(candidate, error) && fs::is_directory(candidate, error)) {
            return candidate.lexically_normal().generic_u8string();
        }
    }
    return "data/collections";
}

}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    Menu menu(findCollectionsRoot());
    menu.run();
    return 0;
}
