#ifndef SRC_SIMULATION_BLOCK_CPP_WITH_CONTINUOUS_STATES
#define SRC_SIMULATION_BLOCK_CPP_WITH_CONTINUOUS_STATES

#include <PySysLinkBase/Logging.h>
#include <PySysLinkBase/ContinuousAndOde/ISimulationBlockWithContinuousStates.h>
#include "SimulationBlockCpp.h"

namespace BlockTypeSupports::BasicCppSupport
{
    template <typename T>
    class SimulationBlockCppWithContinuousStates : public PySysLinkBase::ISimulationBlockWithContinuousStates
    {
        protected:
            std::vector<std::shared_ptr<PySysLinkBase::InputPort>> inputPorts;
            std::vector<std::shared_ptr<PySysLinkBase::OutputPort>> outputPorts;
        
            std::shared_ptr<PySysLinkBase::SampleTime> sampleTime;

            std::vector<T> GetInputValues() const
            {
                std::vector<T> inputValues;
                inputValues.reserve(this->inputPorts.size());
                for (const auto& inputPort : this->inputPorts)
                {
                    inputValues.push_back(dynamic_cast<const PySysLinkBase::SignalValue<T>&>(inputPort->GetValueReference()).GetPayload());
                }
                return inputValues;
            }

            void SetOutputValues(const std::vector<T>& outputValues)
            {
                for (std::size_t i = 0; i < this->outputPorts.size(); i++)
                {
                    this->outputPorts[i]->SetValue(std::make_shared<PySysLinkBase::SignalValue<T>>(outputValues.at(i)));
                }
            }

        public:

            SimulationBlockCppWithContinuousStates(std::map<std::string, PySysLinkBase::ConfigurationValue> blockConfiguration, 
                                                    std::shared_ptr<PySysLinkBase::IBlockEventsHandler> blockEventsHandler,
                                                    int inputPortNumber, int outputPortNumber, bool inputsHasDirectFeedthrough) 
                        : SimulationBlockCppWithContinuousStates(blockConfiguration, blockEventsHandler, inputPortNumber, outputPortNumber, std::vector<bool>(inputPortNumber, inputsHasDirectFeedthrough)) {}

            // One direct feedthrough value for each input
            SimulationBlockCppWithContinuousStates(std::map<std::string, PySysLinkBase::ConfigurationValue> blockConfiguration, 
                                                    std::shared_ptr<PySysLinkBase::IBlockEventsHandler> blockEventsHandler,
                                                    int inputPortNumber, int outputPortNumber, const std::vector<bool>& inputsHasDirectFeedthrough) 
                        : PySysLinkBase::ISimulationBlockWithContinuousStates(blockConfiguration, blockEventsHandler)
            {
                PSL_LOG_DEBUG("plugin/cpp", "Creating basic simulation block cpp with continuous states...");

                for (int i = 0; i < inputPortNumber; i++)
                {
                    std::shared_ptr<PySysLinkBase::UnknownTypeSignalValue> signalValue = std::make_shared<PySysLinkBase::SignalValue<T>>(PySysLinkBase::SignalValue<T>(T{}));
                    auto inputPort = std::make_shared<PySysLinkBase::InputPort>(PySysLinkBase::InputPort(inputsHasDirectFeedthrough.at(i), signalValue));
                    this->inputPorts.push_back(inputPort);
                }
                for (int i = 0; i < outputPortNumber; i++)
                {
                    std::shared_ptr<PySysLinkBase::UnknownTypeSignalValue> signalValue = std::make_shared<PySysLinkBase::SignalValue<T>>(PySysLinkBase::SignalValue<T>(T{}));
                    auto outputPort = std::make_shared<PySysLinkBase::OutputPort>(PySysLinkBase::OutputPort(signalValue));
                    this->outputPorts.push_back(outputPort);
                }

                PSL_LOG_DEBUG("plugin/cpp", "Ports configured...");               
                PSL_LOG_DEBUG("plugin/cpp", "Basic simulation block cpp created");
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
                std::vector<T> inputValues = this->GetInputValues();

                std::vector<T> outputValues = this->ComputeOutputsOfCppBlock(inputValues, sampleTime, currentTime, isMinorStep);
                this->SetOutputValues(outputValues);
                
                return this->GetOutputPorts();
            }

            virtual std::vector<T> ComputeOutputsOfCppBlock(const std::vector<T> inputs, const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double currentTime, bool isMinorStep=false) = 0;

            void UpdateStates(const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double currentTime) override
            {
                this->UpdateStatesOfCppBlock(this->GetInputValues(), sampleTime, currentTime);
            }

            // Called once for each time hit, when the outputs of all the blocks are known. The memory of the block has to
            // be updated here, as ComputeOutputsOfCppBlock can be called with inputs that are not the final ones.
            virtual void UpdateStatesOfCppBlock(const std::vector<T> inputs, const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double currentTime) {}


            bool _TryUpdateConfigurationValue(std::string keyName, PySysLinkBase::ConfigurationValue value) {return false;}


            const std::vector<std::pair<double, double>> GetEvents(const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double eventTime, std::vector<double> eventTimeStates, bool includeKnownEvents=false) const override
            {
                return this->GetEvents(this->GetInputValues(), sampleTime, eventTime, eventTimeStates, includeKnownEvents);
            }

            // The first value of each event is a function of the inputs and states. The solver makes a step at the
            // times when it changes sign.
            virtual const std::vector<std::pair<double, double>> GetEvents(const std::vector<T> inputs, const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double eventTime, std::vector<double> eventTimeStates, bool includeKnownEvents=false) const
            {
                return {};
            }

            virtual const std::vector<double> GetKnownEvents(const std::shared_ptr<PySysLinkBase::SampleTime> resolvedSampleTime, double simulationStartTime, double simulationEndTime) const override
            {
                return {};
            }
            

            virtual const std::vector<double> GetContinuousStates() const = 0;
            

            virtual void SetContinuousStates(std::vector<double> newStates) = 0;


            const std::vector<double> GetContinuousStateDerivatives(const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double currentTime) const
            {
                std::vector<T> inputValues = this->GetInputValues();
                return this->GetContinuousStateDerivativesOfCppBlock(inputValues, sampleTime, currentTime);
            }

            virtual const std::vector<double> GetContinuousStateDerivativesOfCppBlock(const std::vector<T> inputs, const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double currentTime) const = 0;

            const std::vector<std::vector<double>> GetContinuousStateJacobians(const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double currentTime) const
            {
                std::vector<T> inputValues = this->GetInputValues();
                return this->GetContinuousStateJacobiansOfCppBlock(inputValues, sampleTime, currentTime);
            }

            virtual const std::vector<std::vector<double>> GetContinuousStateJacobiansOfCppBlock(const std::vector<T> inputs, const std::shared_ptr<PySysLinkBase::SampleTime> sampleTime, double currentTime) const
            {
                throw std::logic_error("Jacobian not implemented in this BasicCpp block. This is the default behaviour.");
            }
    };
}

#endif /* SRC_SIMULATION_BLOCK_CPP_WITH_CONTINUOUS_STATES */
