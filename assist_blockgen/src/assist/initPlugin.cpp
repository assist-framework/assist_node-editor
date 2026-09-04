#include <assist/core/helper/PluginRepository.h>
#include <assist/CppParser.h>
#include <assist/core/helper/FileRepository.h>

namespace assist::visual::imgui {


std::map<std::string, cppparser::CppParser::NamespaceInfo> & getMap() {
    static std::map<std::string, cppparser::CppParser::NamespaceInfo> g_namespaces;
    return g_namespaces;
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {

    std::ifstream file(core::helper::FileRepository::getFullPath("compiled_sources.txt"));
    if (!file.is_open()) {
        std::cerr << "[Block Generator] Cannot load component metadata: compiled_sources.txt was not found.\n";
        return;
    }

    std::vector<std::string> jsonFiles;
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        auto start = line.find_first_not_of(" \t");
        auto end   = line.find_last_not_of(" \t");
        if (start == std::string::npos) continue;
        std::string trimmed = line.substr(start, end - start + 1);

        if (trimmed.rfind("SOURCE_DIR=", 0) == 0) {
            std::string dir = trimmed.substr(strlen("SOURCE_DIR="));
            std::string jsonFile = dir + "/.cpp_parser.json";
            jsonFiles.push_back(jsonFile);
        }
    }

    // Construire la map avec la nouvelle fonction
    getMap() = cppparser::CppParser::create_cpp_map(jsonFiles);
}

} // namespace assist::visual::imgui
