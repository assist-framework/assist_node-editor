#include <assist/core/helper/PluginRepository.h>
#include <assist/CppParser.h>

namespace assist::visual::imgui {


std::map<std::string, CppParser::NamespaceInfo> & getMap() {
    static std::map<std::string, CppParser::NamespaceInfo> g_namespaces;
    return g_namespaces;
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {

    std::ifstream file("compiled_sources.txt");
    if (!file.is_open()) {
        std::cerr << "[DOCGen] Cannot find compiled_sources.txt file\n";
        return;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        auto start = line.find_first_not_of(" \t");
        auto end   = line.find_last_not_of(" \t");
        if (start == std::string::npos) continue;
        std::string trimmed = line.substr(start, end - start + 1);

        if (trimmed.rfind("SOURCE_DIR=", 0) == 0) {
            std::string dir = trimmed.substr(strlen("SOURCE_DIR="));
            std::string file = dir + "/doc/cpp_parser.json";
            CppParser::read_cpp_map(file,getMap());
        }
    }
}

} // namespace assist::visual::imgui
