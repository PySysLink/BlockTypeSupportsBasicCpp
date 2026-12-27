#ifndef SRC_SIMULATION_BLOCK_CPP
#define SRC_SIMULATION_BLOCK_CPP

#include <string>
#include <vector>
#include <memory>
#include <PySysLinkBase/PortsAndSignalValues/InputPort.h>
#include <PySysLinkBase/PortsAndSignalValues/OutputPort.h>
#include <PySysLinkBase/PortsAndSignalValues/SignalValue.h>
#include <PySysLinkBase/SampleTime.h>
#include <PySysLinkBase/ISimulationBlock.h>
#include <PySysLinkBase/IBlockEventsHandler.h>
#include <spdlog/spdlog.h>

#include "LoggerInstance.h"


namespace BlockTypeSupports::BasicCppSupport
{
    template <typename I, typename O = I>
    class SimulationBlockCpp : public PySysLinkBase::ISimulationBlock {
        protected:
            std::vector<std::shared_ptr<PySysLinkBase::InputPort>> inputPorts;
            std::vector<std::shared_ptr<PySysLinkBase::OutputPort>> outputPorts;

            std::shared_ptr<PySysLinkBase::SampleTime> sampleTime;
            
            std::vector<I> GetInputValues() const
            {
                std::vector<I> inputValues;
                inputValues.reserve(this->inputPorts.size());
                for (const auto& inputPort : this->inputPorts)
                {
                    inputValues.push_back(dynamic_cast<const PySysLinkBase::SignalValue<I>&>(inputPort->GetValueReference()).GetPayload());
                }
                return inputValues;
            }

            void SetOutputValues(const std::vector<O>& outputValues)
            {
                for (std::size_t i = 0; i < this->outputPorts.size(); i++)
                {
                    this->outputPorts[i]->SetValue(std::make_shared<PySysLinkBase::SignalValue<O>>(outputValues.at(i)));
                }
            }

        public:
            SimulationBlockCpp(std::map<std::string, PySysLinkBase::ConfigurationValue> blockConfiguration, 
                                std::shared_ptr<PySysLinkBase::IBlockEventsHandler> blockEventsHandler,
                                int inputPortNumber, int outputPortNumber, bool inputsHasDirectFeedthrough) 
                                : SimulationBlockCpp(blockConfiguration, blockEventsHandler, inputPortNumber, outputPortNumber, std::vector<bool>(inputPortNumber, inputsHasDirectFeedthrough)) {}

            // One direct feedthrough value for each input
            SimulationBlockCpp(std::map<std::string, PySysLinkBase::ConfigurationValue> blockConfiguration, 
                                std::shared_ptr<PySysLinkBase::IBlockEventsHandler> blockEventsHandler,
                                int inputPortNumber, int outputPortNumber, const std::vector<bool>& inputsHasDirectFeedthrough) 
                                : ISimulationBlock(blockConfiguration, blockEventsHandler) 
            {
                LoggerInstance::GetLogger()->debug("Creating basic simulation block cpp...");
                LoggerInstance::GetLogger()->debug("Input ports: {}, Output ports: {}", inputPortNumber, outputPortNumber);

           
                for (int i = 0; i < inputPortNumber; i++)
                {
                    std::shared_ptr<PySysLinkBase::UnknownTypeSignalValue> signalValue = std::make_shared<PySysLinkBase::SignalValue<I>>(PySysLinkBase::SignalValue<I>(I{}));
                    auto inputPort = std::make_shared<PySysLinkBase::InputPort>(PySysLinkBase::InputPort(inputsHasDirectFeedthrough.at(i), signalValue));
                    this->inputPorts.push_back(inputPort);
                }
                for (int i = 0; i < outputPortNumber; i++)
                {
                    std::shared_ptr<PySysLinkBase::UnknownTypeSignalValue> signalValue = std::make_shared<PySysLinkBase::SignalValue<O>>(PySysLinkBase::SignalValue<O>(O{}));
                    auto outputPort = std::make_shared<PySysLinkBase::OutputPort>(PySysLinkBase::OutputPort(signalValue));
                    this->outputPorts.push_back(outputPort);
                }

                LoggerInstance::GetLogger()->debug("Ports configured...");               
                LoggerInstance::GetLogger()->debug("Basic simulation block cpp created");
            }

            const virtual std::shared_ptr<PySysLinkBase::SampleTime> GetSampleTime() const { return this->sampleTime; }
            virtual void SetSampleTime(std::shared_ptr<PySysLinkBase::SampleTime> sampleTime) { this->sampleTime = sampleTime; }


            std::vector<std::shared_ptr<PySysLinkBase::InputPort>> GetInputPorts() const
            {
                return this->inputPorts;
            }
                    
            const std::vector<std::shared_ptr<PySysLinkBase::OutputPort>> GetOutputPorts() const
            {
                return this->outputPorts;
            }

            const std::vector<std::shared_ptr<PySysLinkBase::OutputPort>> _ComputeOutputsOfBlock(const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double currentTime, bool isMinorStep=false)
            {
                std::vector<I> inputValues = this->GetInputValues();

                std::vector<O> outputValues = this->ComputeOutputsOfCppBlock(inputValues, sampleTime, currentTime, isMinorStep);
                this->SetOutputValues(outputValues);
                
                return this->GetOutputPorts();
            }

            virtual std::vector<O> ComputeOutputsOfCppBlock(const std::vector<I> inputs, const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double currentTime, bool isMinorStep=false) = 0;

            void UpdateStates(const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double currentTime) override
            {
                this->UpdateStatesOfCppBlock(this->GetInputValues(), sampleTime, currentTime);
            }

            // Called once for each time hit, when the outputs of all the blocks are known. The memory of the block has to
            // be updated here, as ComputeOutputsOfCppBlock can be called with inputs that are not the final ones.
            virtual void UpdateStatesOfCppBlock(const std::vector<I> inputs, const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double currentTime) {}



            virtual bool _TryUpdateConfigurationValue(std::string keyName, PySysLinkBase::ConfigurationValue value) {return false;}

            const std::vector<std::pair<double, double>> GetEvents(const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double eventTime, std::vector<double> eventTimeStates, bool includeKnownEvents=false) const override
            {
                return this->GetEvents(this->GetInputValues(), sampleTime, eventTime, eventTimeStates, includeKnownEvents);
            }

            // The first value of each event is a function of the inputs and states. The solver makes a step at the
            // times when it changes sign.
            virtual const std::vector<std::pair<double, double>> GetEvents(const std::vector<I> inputs, const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double eventTime, std::vector<double> eventTimeStates, bool includeKnownEvents=false) const
            {
                return {};
            }

            virtual const std::vector<double> GetKnownEvents(const std::shared_ptr<PySysLinkBase::SampleTime> resolvedSampleTime, double simulationStartTime, double simulationEndTime) const override
            {
                return {};
            }
    };
}

#endif /* SRC_SIMULATION_BLOCK_CPP */
