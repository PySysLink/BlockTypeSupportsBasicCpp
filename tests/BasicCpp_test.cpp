#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "BlockFactoryCpp.h"
#include "TestBlocks.h"

using namespace PySysLinkBase;
using BlockTypeSupports::BasicCppSupport::BlockFactoryCpp;

namespace
{
    using Types = std::vector<std::string>;
    using Block = std::shared_ptr<ISimulationBlock>;

    class BasicCpp : public testing::Test
    {
        protected:
            static Configuration GetConfiguration(const std::string& blockClass, const Types& inputTypes, const Types& outputTypes)
            {
                return {
                    {"Id", std::string("block")}, {"Name", std::string("block")}, {"BlockClass", blockClass},
                    {"InputPortNumber", static_cast<int>(inputTypes.size())}, {"OutputPortNumber", static_cast<int>(outputTypes.size())},
                    {"InputPortTypes", inputTypes}, {"OutputPortTypes", outputTypes}};
            }

            static Block CreateFromLibrary(const std::string& blockClass, const Types& inputTypes, const Types& outputTypes, const std::string& directory = TEST_PLUGINS_DIR)
            {
                // The library of the blocks is not unloaded, so they can outlive the factory
                BlockFactoryCpp factory({{"BasicCppSupport/libraryPluginPath", directory}});
                return factory.CreateBlock(GetConfiguration(blockClass, inputTypes, outputTypes), nullptr);
            }

            template <typename T>
            static void SetInput(const ISimulationBlock& block, int index, const T& value)
            {
                block.GetInputPorts()[index]->SetValue(std::make_shared<SignalValue<T>>(value));
            }

            static double GetOutput(const ISimulationBlock& block, int index = 0)
            {
                return block.GetOutputPorts()[index]->GetValue()->TryCastToTyped<double>()->GetPayload();
            }

            static void ExpectError(const std::string& message, const std::function<void()>& function)
            {
                try
                {
                    function();
                    ADD_FAILURE() << "There was no error, expected: " << message;
                }
                catch (const std::exception& e)
                {
                    EXPECT_NE(std::string(e.what()).find(message), std::string::npos) << e.what();
                }
            }

            static constexpr const char* DOUBLE = "FullySupportedSignalValue.double";
            static constexpr const char* INT = "FullySupportedSignalValue.int";
    };
}

TEST_F(BasicCpp, OutputsAndStates)
{
    AccumulatorBlock<double> block(this->GetConfiguration("", {DOUBLE, DOUBLE}, {DOUBLE, DOUBLE}), nullptr, 2, 2);
    this->SetInput(block, 0, 1.5);
    this->SetInput(block, 1, 2.0);
    // The outputs can be computed several times, only UpdateStates changes the memory
    block.ComputeOutputsOfBlock(block.GetSampleTime(), 1.0);
    block.ComputeOutputsOfBlock(block.GetSampleTime(), 1.0);
    EXPECT_EQ(this->GetOutput(block), 3.5);
    block.UpdateStates(block.GetSampleTime(), 1.0);
    EXPECT_EQ(this->GetOutput(block), 3.5);
    block.ComputeOutputsOfBlock(block.GetSampleTime(), 2.0);
    EXPECT_EQ(this->GetOutput(block), 7.0);
    EXPECT_EQ(this->GetOutput(block, 1), 7.0);
}

TEST_F(BasicCpp, PortsHaveDefaultValues)
{
    AccumulatorBlock<int, double> block(this->GetConfiguration("", {INT}, {DOUBLE}), nullptr, 1, 1);
    ASSERT_EQ(block.GetInputPorts().size(), 1);
    ASSERT_EQ(block.GetOutputPorts().size(), 1);
    EXPECT_EQ(block.GetInputPorts()[0]->GetValue()->TryCastToTyped<int>()->GetPayload(), 0);
    EXPECT_EQ(this->GetOutput(block), 0.0);
}

TEST_F(BasicCpp, EventsUseTheInputs)
{
    AccumulatorBlock<double> block(this->GetConfiguration("", {DOUBLE}, {DOUBLE}), nullptr, 1, 1);
    this->SetInput(block, 0, 3.0);
    const ISimulationBlock& baseBlock = block;
    EXPECT_EQ(baseBlock.GetEvents(block.GetSampleTime(), 4.0, {}), (std::vector<std::pair<double, double>>{{2.0, 4.0}}));
    EXPECT_TRUE(block.GetKnownEvents(block.GetSampleTime(), 0.0, 1.0).empty());
}

TEST_F(BasicCpp, ContinuousStates)
{
    FilterBlock block(this->GetConfiguration("", {DOUBLE, DOUBLE}, {DOUBLE}), nullptr);
    EXPECT_FALSE(block.GetInputPorts()[0]->HasDirectFeedthrough());
    EXPECT_TRUE(block.GetInputPorts()[1]->HasDirectFeedthrough());
    this->SetInput(block, 0, 3.0);
    this->SetInput(block, 1, 10.0);
    block.ComputeOutputsOfBlock(block.GetSampleTime(), 0.0);
    EXPECT_EQ(this->GetOutput(block), 10.5);
    EXPECT_EQ(block.GetContinuousStateDerivatives(block.GetSampleTime(), 0.0), (std::vector<double>{2.5}));
    block.SetContinuousStates({1.0});
    block.ComputeOutputsOfBlock(block.GetSampleTime(), 0.0);
    EXPECT_EQ(this->GetOutput(block), 11.0);
    this->ExpectError("Jacobian not implemented", [&] { block.GetContinuousStateJacobians(block.GetSampleTime(), 0.0); });
}

TEST_F(BasicCpp, BlocksOfALibrary)
{
    const auto block = this->CreateFromLibrary("Test/Accumulator", {INT, INT}, {DOUBLE});
    this->SetInput(*block, 0, 2);
    this->SetInput(*block, 1, 5);
    block->ComputeOutputsOfBlock(block->GetSampleTime(), 0.0);
    EXPECT_EQ(this->GetOutput(*block), 7.0);
}

#ifndef PYSYSLINK_LOGGING_DISABLED
TEST_F(BasicCpp, LogMessagesOfALibrary)
{
    // The ones of the base classes of the blocks, that are compiled in the library
    static std::vector<std::string> messages;
    static const PslLogger logger = {PSL_LEVEL_DEBUG, [](int, const char*) { return 1; },
        [](int, const char*, const char* message) { messages.push_back(message); }, [](const char*) {}};
    PySysLinkBase::Logging::SetLogger(&logger);
    this->CreateFromLibrary("Test/Accumulator", {DOUBLE}, {DOUBLE});
    PySysLinkBase::Logging::SetLogger(nullptr);
    EXPECT_NE(std::find(messages.begin(), messages.end(), "Basic simulation block cpp created"), messages.end());
    // Loading it again replaces its logger, for the other tests
    this->CreateFromLibrary("Test/Accumulator", {DOUBLE}, {DOUBLE});
}
#endif

TEST_F(BasicCpp, TypesOfTheBlock)
{
    // Without inputs or outputs, the type is the one of the other ports
    EXPECT_NO_THROW(this->CreateFromLibrary("Test/Accumulator", {}, {DOUBLE}));
    EXPECT_NO_THROW(this->CreateFromLibrary("Test/Accumulator", {DOUBLE}, {}));
    this->ExpectError("Types not supported: double int", [&] { this->CreateFromLibrary("Test/Accumulator", {DOUBLE}, {INT}); });
    this->ExpectError("Could not resolve signal types for block 'Test/Accumulator'", [&] { this->CreateFromLibrary("Test/Accumulator", {}, {}); });
}

TEST_F(BasicCpp, UnknownBlockClass)
{
    this->ExpectError("Block type 'Test/Missing' not found in module BasicCpp.\nAvailable block classes:\n  - Test/Accumulator\n  - Test/Filter",
        [&] { this->CreateFromLibrary("Test/Missing", {DOUBLE}, {DOUBLE}); });
    this->ExpectError("Available block classes:", [&] { this->CreateFromLibrary("Test/Filter", {DOUBLE}, {DOUBLE}, "/missing/directory"); });
}
