#ifndef TESTS_TEST_BLOCKS
#define TESTS_TEST_BLOCKS

#include "SimulationBlockCpp.h"
#include "SimulationBlockCppWithContinuousStates.h"

using Configuration = std::map<std::string, PySysLinkBase::ConfigurationValue>;
using EventsHandler = std::shared_ptr<PySysLinkBase::IBlockEventsHandler>;
using SampleTimePointer = std::shared_ptr<PySysLinkBase::SampleTime>;

// Sum of the inputs since the beginning. Its second output is the last sum, multiplied by the time.
template <typename I, typename O = I>
class AccumulatorBlock : public BlockTypeSupports::BasicCppSupport::SimulationBlockCpp<I, O>
{
    private:
        O total = O{};

        static O Sum(const std::vector<I>& inputs)
        {
            O sum = O{};
            for (const I& input : inputs)
            {
                sum += static_cast<O>(input);
            }
            return sum;
        }

    public:
        AccumulatorBlock(Configuration configuration, EventsHandler eventsHandler, int inputs, int outputs)
            : BlockTypeSupports::BasicCppSupport::SimulationBlockCpp<I, O>(configuration, eventsHandler, inputs, outputs, true)
        {
            this->sampleTime = std::make_shared<PySysLinkBase::SampleTime>(PySysLinkBase::SampleTimeType::discrete, 1.0);
        }

        std::vector<O> ComputeOutputsOfCppBlock(const std::vector<I> inputs, const SampleTimePointer sampleTime, double currentTime, bool isMinorStep) override
        {
            return {this->total + Sum(inputs), this->total * static_cast<O>(currentTime)};
        }

        void UpdateStatesOfCppBlock(const std::vector<I> inputs, const SampleTimePointer sampleTime, double currentTime) override
        {
            this->total += Sum(inputs);
        }

        const std::vector<std::pair<double, double>> GetEvents(const std::vector<I> inputs, const SampleTimePointer sampleTime, double eventTime, std::vector<double> eventTimeStates, bool includeKnownEvents) const override
        {
            return {{static_cast<double>(Sum(inputs)) - 1.0, eventTime}};
        }
};

// x' = u0 - x, y = x + u1
class FilterBlock : public BlockTypeSupports::BasicCppSupport::SimulationBlockCppWithContinuousStates<double>
{
    private:
        double state = 0.5;

    public:
        FilterBlock(Configuration configuration, EventsHandler eventsHandler)
            : SimulationBlockCppWithContinuousStates<double>(configuration, eventsHandler, 2, 1, std::vector<bool>{false, true})
        {
            this->sampleTime = std::make_shared<PySysLinkBase::SampleTime>(PySysLinkBase::SampleTimeType::continuous, 0);
        }

        std::vector<double> ComputeOutputsOfCppBlock(const std::vector<double> inputs, const SampleTimePointer sampleTime, double currentTime, bool isMinorStep) override
        {
            return {this->state + inputs[1]};
        }

        const std::vector<double> GetContinuousStates() const override { return {this->state}; }
        void SetContinuousStates(std::vector<double> newStates) override { this->state = newStates.at(0); }

        const std::vector<double> GetContinuousStateDerivativesOfCppBlock(const std::vector<double> inputs, const SampleTimePointer sampleTime, double currentTime) const override
        {
            return {inputs[0] - this->state};
        }
};

#endif /* TESTS_TEST_BLOCKS */
