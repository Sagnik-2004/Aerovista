#include "core/Log.hpp"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>

namespace av::log {
namespace { std::ofstream file; std::mutex guard; }
void open(const std::filesystem::path& path) {
    std::lock_guard<std::mutex> lock(guard);
    std::error_code ec;
    if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path(), ec);
    file.open(path, std::ios::out | std::ios::trunc);
    if (!file) std::cerr << "[WARN] Cannot write log " << path << "; console logging remains available\n";
}
void write(const char* level, const std::string& message) {
    std::lock_guard<std::mutex> lock(guard);
    const auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm stamp{};
#ifdef _WIN32
    localtime_s(&stamp, &now);
#else
    localtime_r(&now, &stamp);
#endif
    std::cerr << '[' << std::put_time(&stamp, "%H:%M:%S") << "] [" << level << "] " << message << '\n';
    if (file) { file << '[' << std::put_time(&stamp, "%H:%M:%S") << "] [" << level << "] " << message << '\n'; file.flush(); }
}
}
