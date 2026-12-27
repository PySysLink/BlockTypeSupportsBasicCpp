#include <stdexcept>

#include "IBasicCppBlockFactory.h"
#include "TestBlocks.h"

namespace
{
    class TestFactory : public BlockTypeSupports::BasicCppSupport::IBasicCppBlockFactory
    {
        public:
            std::vector<std::string> GetSupportedBlockClasses() const override { return {"Test/Accumulator", "Test/Filter"}; }

            std::unique_ptr<PySysLinkBase::ISimulationBlock> CreateBlock(std::string blockClass, Configuration blockConfiguration, EventsHandler blockEventsHandler,
                                                                         std::string inputDataType, std::string outputDataType, int inputPortNumber, int outputPortNumber) override
            {
                if (blockClass == "Test/Filter")
                {
                    return std::make_unique<FilterBlock>(blockConfiguration, blockEventsHandler);
                }
                const std::string types = inputDataType + " " + outputDataType;
                if (types == "double double")
                {
                    return std::make_unique<AccumulatorBlock<double>>(blockConfiguration, blockEventsHandler, inputPortNumber, outputPortNumber);
                }
                if (types == "int double")
                {
                    return std::make_unique<AccumulatorBlock<int, double>>(blockConfiguration, blockEventsHandler, inputPortNumber, outputPortNumber);
                }
                throw std::invalid_argument("Types not supported: " + types);
            }
    };
}

extern "C" void RegisterBasicCppFactories(std::map<std::string, std::unique_ptr<BlockTypeSupports::BasicCppSupport::IBasicCppBlockFactory>>& registry)
{
    BlockTypeSupports::BasicCppSupport::LoggerInstance::SetLogger(std::make_shared<spdlog::logger>("test"));
    registry["Test"] = std::make_unique<TestFactory>();
}
