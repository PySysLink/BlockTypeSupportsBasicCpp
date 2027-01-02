#ifndef SRC_BLOCK_LIBRARIES_PLUGING_LOADER
#define SRC_BLOCK_LIBRARIES_PLUGING_LOADER

#include <map>
#include <memory>
#include <string>
#include <vector>
#include <PySysLinkBase/DynamicLibrary.h>
#include <PySysLinkBase/Logging.h>
#include <filesystem>
#include <type_traits>
#include <stdexcept>
#include <complex>

#include "IBasicCppBlockFactory.h"

namespace BlockTypeSupports::BasicCppSupport {

    class BlockLibrariesPluginLoader {
        public:
            std::map<std::string, std::unique_ptr<IBasicCppBlockFactory>> LoadPlugins(const std::string& pluginDirectory) 
            {                
                std::map<std::string, std::unique_ptr<IBasicCppBlockFactory>> factoryRegistry;
                
                for (const auto& pluginPath : this->FindSharedLibraries(pluginDirectory)) {
                    PSL_LOG_DEBUG("plugin/cpp", "Trying to load plugin: {}", pluginPath);

                    void* handle = PySysLinkBase::DynamicLibrary::Open(pluginPath, PySysLinkBase::DynamicLibrary::LAZY);
                    if (!handle) {
                        PSL_LOG_WARN("plugin/cpp", "The block library {} could not be loaded, its blocks are not available: {}", pluginPath, PySysLinkBase::DynamicLibrary::GetError());
                        continue;
                    }
                    PSL_LOG_DEBUG("plugin/cpp", "Handle obtained for plugin: {}", pluginPath);

                    auto registerFunc = reinterpret_cast<void(*)(std::map<std::string, std::unique_ptr<IBasicCppBlockFactory>>&)>(PySysLinkBase::DynamicLibrary::FindSymbol(handle, "RegisterBasicCppFactories"));
                    PSL_LOG_DEBUG("plugin/cpp", "registerFunc get from plugin: {}", pluginPath);

                    if (!registerFunc) {
                        PSL_LOG_WARN("plugin/cpp", "The block library {} does not have its entry point, its blocks are not available", pluginPath);
                        PySysLinkBase::DynamicLibrary::Close(handle);
                        continue;
                    }

#ifndef PYSYSLINK_LOGGING_DISABLED
                    if (auto registerLogger = reinterpret_cast<void(*)(const PslLogger*)>(PySysLinkBase::DynamicLibrary::FindSymbol(handle, "RegisterBasicCppLogger"))) {
                        registerLogger(PySysLinkBase::Logging::currentLogger);
                    }
#endif

                    PSL_LOG_DEBUG("plugin/cpp", "Block library plugin loaded: {}", pluginPath);
                    registerFunc(factoryRegistry);
                }
                return factoryRegistry;
            }

        private:
            std::vector<std::string> FindSharedLibraries(const std::string& searchDirectory) {
                std::vector<std::string> sharedLibraries;

                try {
                    // Recursively iterate over the contents of the search directory
                    for (const auto& entry : std::filesystem::recursive_directory_iterator(searchDirectory)) {
                        if (entry.is_regular_file()) {
                            const std::string filename = entry.path().filename().string();
                            if (PySysLinkBase::DynamicLibrary::HasLibraryName(filename, "BlockLibraries") && this->StringContains(filename, "BasicCpp")) {
                                sharedLibraries.push_back(entry.path().string());
                            }
                        }
                    }
                } catch (const std::filesystem::filesystem_error& e) {
                    PSL_LOG_WARN("plugin/cpp", "Error accessing directory: {}", e.what());
                }

                return sharedLibraries;
            }

            bool StringContains(const std::string& str, const std::string& substring) {
                return str.find(substring) != std::string::npos;
            }
    };

} // namespace BlockTypeSupports::BasicCppSupport

#endif /* SRC_BLOCK_LIBRARIES_PLUGING_LOADER */
