#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parametros.h"
#include "PitchShifter.h"

// ETAPA 2: señal original (retrasada para quedar alineada) + voces A y B con
// cambio de tono, mezcla con rampas sin clics, mutes, bypass y latencia
// reportada al DAW. El VU y el LED de clip se conectan en la etapa 3.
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
    float objetivoVoz (std::atomic<float>* nivel, std::atomic<float>* activa, bool esOriginal) const;
    static double factorIntervalo (std::atomic<float>* intervalo);

    static constexpr int maxCanales = 2;

    juce::AudioParameterBool* bypassParam = nullptr;
    std::atomic<float>* pNivelOrig = nullptr;
    std::atomic<float>* pNivelA = nullptr;
    std::atomic<float>* pNivelB = nullptr;
    std::atomic<float>* pActivaOrig = nullptr;
    std::atomic<float>* pActivaA = nullptr;
    std::atomic<float>* pActivaB = nullptr;
    std::atomic<float>* pIntervaloA = nullptr;
    std::atomic<float>* pIntervaloB = nullptr;
    std::atomic<float>* pSalida = nullptr;

    PitchShifter vozA[maxCanales], vozB[maxCanales];

    // Línea de retardo de la señal original, igual a la latencia del pitch shifter
    std::vector<float> retardo[maxCanales];
    int posRetardo = 0;
    int latencia = 0;

    juce::SmoothedValue<float> gOriginal, gVozA, gVozB, gSalida;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HS3Processor)
};
