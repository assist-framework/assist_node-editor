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

    const std::filesystem::path compiledSources =
        core::helper::FileRepository::getFullPath("compiled_sources.txt");

    if (!std::filesystem::is_regular_file(compiledSources)) {
        std::cerr << "[Block Generator] Cannot load component metadata: compiled_sources.txt was not found.\n";
        return;
    }

    const std::filesystem::path runtimeDir = compiledSources.parent_path();
    const std::filesystem::path cppParserDir = runtimeDir / "cpp_parser";
    const auto jsonFiles = cppparser::CppParser::discover_cpp_parser_files(cppParserDir);

    if (jsonFiles.empty()) {
        std::cerr << "[Block Generator] No component metadata found in "
                  << cppParserDir << ".\n";
    }

    getMap() = cppparser::CppParser::create_cpp_map(jsonFiles);
}

} // namespace assist::visual::imgui
