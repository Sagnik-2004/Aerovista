#pragma once
#include <filesystem>
#include <string>

namespace av::log {
void open(const std::filesystem::path& path);
void write(const char* level, const std::string& message);
inline void info(const std::string& m) { write("INFO", m); }
inline void warn(const std::string& m) { write("WARN", m); }
inline void error(const std::string& m) { write("ERROR", m); }
}
