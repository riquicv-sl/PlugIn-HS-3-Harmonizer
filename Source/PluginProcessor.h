#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parametros.h"

// ETAPA 1: parámetros completos; el audio original pasa con su nivel, su mute
// y la salida. Las voces A y B (pitch shifting) se agregan en la etapa 2.
class HS3Processor : public juce::AudioProcessor
{
public:
    HS3Processor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout crearParametros();
    float gananciaOriginalObjetivo() const;
    float gananciaSalidaObjetivo() const;

    juce::AudioParameterBool* bypassParam = nullptr;
    std::atomic<float>* pNivelOrig = nullptr;
    std::atomic<float>* pActivaOrig = nullptr;
    std::atomic<float>* pSalida = nullptr;

    juce::SmoothedValue<float> gOriginal, gSalida;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HS3Processor)
};
