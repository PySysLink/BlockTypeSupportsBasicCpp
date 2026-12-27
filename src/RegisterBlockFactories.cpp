#include <PySysLinkBase/IBlockFactory.h>
#include "BlockFactoryCpp.h"
#include <PySysLinkBase/Logging.h>

extern "C" void RegisterBlockFactories(std::map<std::string, std::shared_ptr<PySysLinkBase::IBlockFactory>>& registry, std::map<std::string, PySysLinkBase::ConfigurationValue> pluginConfiguration) {
    registry["BasicCpp"] = std::make_shared<BlockTypeSupports::BasicCppSupport::BlockFactoryCpp>(pluginConfiguration);
}

PSL_DEFINE_PLUGIN_LOGGER("plugin/cpp");
