#include "icon_bootstrap.h"

#include <filesystem>
#include <string>

#include "../managers/path_manager.h"

namespace mtcad {
namespace runtime {

std::string ResolveIconPath(const char* icon_name) {
    if (icon_name == nullptr || icon_name[0] == '\0') {
        return std::string();
    }

    const std::filesystem::path icon_path = get_app_data_directory() / "icons" / (std::string(icon_name) + ".png");
    if (std::filesystem::exists(icon_path)) {
        return icon_path.string();
    }
    return std::string();
}

} // namespace runtime
} // namespace mtcad
