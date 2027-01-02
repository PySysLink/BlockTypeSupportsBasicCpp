#ifndef SRC_IBASIC_CPP_BLOCK_FACTORY
#define SRC_IBASIC_CPP_BLOCK_FACTORY

#include <memory>
#include <PySysLinkBase/ISimulationBlock.h>
#include <map>
#include <PySysLinkBase/ConfigurationValue.h>
#include <PySysLinkBase/IBlockEventsHandler.h>
#include <PySysLinkBase/Logging.h>
#include <string>
#include <vector>

namespace BlockTypeSupports::BasicCppSupport
{
   class IBasicCppBlockFactory {
      public:
         virtual std::vector<std::string> GetSupportedBlockClasses() const = 0;
         virtual std::unique_ptr<PySysLinkBase::ISimulationBlock> CreateBlock(std::string blockClass, std::map<std::string, PySysLinkBase::ConfigurationValue> blockConfiguration,
                                                                              std::shared_ptr<PySysLinkBase::IBlockEventsHandler> blockEventsHandler,
                                                                              std::string inputDataType, std::string outputDataType, int inputPortNumber, int outputPortNumber) = 0;
   };
}

#ifndef PYSYSLINK_LOGGING_DISABLED
// The loader gives the logger to each library with this function. In Windows it is needed, as each DLL has its own copy of the
// variables of the headers. It is here so that the libraries do not have to define it.
extern "C" [[gnu::used]] inline void RegisterBasicCppLogger(const PslLogger* logger)
{
   PySysLinkBase::Logging::SetLogger(logger);
}
#endif

#endif /* SRC_IBASIC_CPP_BLOCK_FACTORY */
