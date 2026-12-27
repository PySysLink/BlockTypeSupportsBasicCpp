#include <PySysLinkBase/IBlockFactory.h>
#include "BlockFactoryCpp.h"
#include "spdlog/spdlog.h"
#include "LoggerInstance.h"

extern "C" void RegisterBlockFactories(std::map<std::string, std::shared_ptr<PySysLinkBase::IBlockFactory>>& registry, std::map<std::string, PySysLinkBase::ConfigurationValue> pluginConfiguration) {
    registry["BasicCpp"] = std::make_shared<BlockTypeSupports::BasicCppSupport::BlockFactoryCpp>(pluginConfiguration);
}

extern "C" void RegisterSpdlogLogger(std::shared_ptr<spdlog::logger> logger) {
    BlockTypeSupports::BasicCppSupport::LoggerInstance::SetLogger(logger);
    BlockTypeSupports::BasicCppSupport::LoggerInstance::GetLogger()->debug("Logger from plugin BlockTypeSupportsBasicCpp!");
}
