#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parametros.h"
#include "PitchShifter.h"

// HS-3: señal original (retrasada para quedar alineada) + voces A y B con
// cambio de tono y afinación fina, mezcla con paneo y rampas sin clics, mutes, bypass, latencia
// reportada al DAW, medidor VU de salida e indicador de clip.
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

    // Medición para la interfaz (se leen desde el hilo gráfico)
    float getLecturaVU() const { return lecturaVU.load(); }   // 1.0 = 0 VU (−18 dBFS)
    bool tomarClip() { return hayClip.exchange (false); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout crearParametros();
    float objetivoVoz (std::atomic<float>* nivel, std::atomic<float>* activa, bool esOriginal) const;
    static double factorIntervalo (std::atomic<float>* intervalo, std::atomic<float>* cents);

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
    std::atomic<float>* pPaneoOrig = nullptr;
    std::atomic<float>* pPaneoA = nullptr;
    std::atomic<float>* pPaneoB = nullptr;
    std::atomic<float>* pAfinacionA = nullptr;
    std::atomic<float>* pAfinacionB = nullptr;

    PitchShifter vozA[maxCanales], vozB[maxCanales];

    // Línea de retardo de la señal original, igual a la latencia del pitch shifter
    std::vector<float> retardo[maxCanales];
    int posRetardo = 0;
    int latencia = 0;

    juce::SmoothedValue<float> gOriginal, gVozA, gVozB, gSalida;
    juce::SmoothedValue<float> panOrig, panA, panB;

    // Balística VU: segundo orden críticamente amortiguado, 99 % en 300 ms
    static constexpr double referenciaVU = 0.125893;          // −18 dBFS de pico = 0 VU
    static constexpr double omegaVU = 6.6384 / 0.3;
    double vuPosicion = 0.0, vuVelocidad = 0.0, dt = 1.0 / 48000.0;
    std::atomic<float> lecturaVU { 0.0f };
    std::atomic<bool> hayClip { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HS3Processor)
};
