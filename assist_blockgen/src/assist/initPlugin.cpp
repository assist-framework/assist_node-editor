#include <assist/core/helper/PluginRepository.h>
#include <assist/CppParser.h>

namespace assist::visual::imgui {


std::map<std::string, CppParser::NamespaceInfo> & getMap() {
    static std::map<std::string, CppParser::NamespaceInfo> g_namespaces;
    return g_namespaces;
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    std::string file = assist::core::helper::PluginRepository::getBinaryDir() + "/assist_cpp_parser.json";
    CppParser::read_cpp_map(file,getMap());
}

} // namespace assist::visual::imgui
