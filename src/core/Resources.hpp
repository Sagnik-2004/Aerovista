#pragma once
#include <filesystem>
namespace av {
std::filesystem::path findResources(const std::filesystem::path& requested,const char* argv0);
}
