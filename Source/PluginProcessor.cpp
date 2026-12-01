#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

AudioProcessorValueTreeState::ParameterLayout HS3Processor::crearParametros()
{
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto fader = [] (const char* id, const char* nombre)
    {
        return std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, nombre, NormalisableRange<float> (0.0f, 1.0f), 0.75f,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int) { return hs3::posicionATexto (v); })
                .withValueFromStringFunction ([] (const String& s) { return hs3::textoAPosicion (s); }));
    };

    layout.add (fader (hs3::ids::nivelOriginal, "Nivel original"));
    layout.add (fader (hs3::ids::nivelVozA, "Nivel voz A"));
    layout.add (fader (hs3::ids::nivelVozB, "Nivel voz B"));

    const StringArray intervalos { "-12 st", "-7 st", "+7 st", "+12 st" };
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { hs3::ids::intervaloA, 1 }, "Intervalo voz A", intervalos, 3));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { hs3::ids::intervaloB, 1 }, "Intervalo voz B", intervalos, 1));

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { hs3::ids::activaOrig, 1 }, "Original activa", true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { hs3::ids::activaA, 1 }, "Voz A activa", true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { hs3::ids::activaB, 1 }, "Voz B activa", true));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { hs3::ids::salida, 1 }, "Salida", NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { hs3::ids::bypass, 1 }, "Bypass", false));

    return layout;
}

HS3Processor::HS3Processor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  AudioChannelSet::stereo(), true)
                          .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "HS3", crearParametros())
{
    bypassParam = dynamic_cast<AudioParameterBool*> (apvts.getParameter (hs3::ids::bypass));
    pNivelOrig  = apvts.getRawParameterValue (hs3::ids::nivelOriginal);
    pActivaOrig = apvts.getRawParameterValue (hs3::ids::activaOrig);
    pSalida     = apvts.getRawParameterValue (hs3::ids::salida);
}

bool HS3Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return (out == AudioChannelSet::stereo() || out == AudioChannelSet::mono())
           && layouts.getMainInputChannelSet() == out;
}

float HS3Processor::gananciaOriginalObjetivo() const
{
    if (bypassParam->get())
        return 1.0f;
    return pActivaOrig->load() > 0.5f ? hs3::posicionAGanancia (pNivelOrig->load()) : 0.0f;
}

float HS3Processor::gananciaSalidaObjetivo() const
{
    return bypassParam->get() ? 1.0f : Decibels::decibelsToGain (pSalida->load());
}

void HS3Processor::prepareToPlay (double sampleRate, int)
{
    gOriginal.reset (sampleRate, 0.02);   // rampas de 20 ms para evitar clics
    gSalida.reset (sampleRate, 0.02);
    gOriginal.setCurrentAndTargetValue (gananciaOriginalObjetivo());
    gSalida.setCurrentAndTargetValue (gananciaSalidaObjetivo());
}

void HS3Processor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;

    const auto numCanales = getTotalNumInputChannels();
    const auto numMuestras = buffer.getNumSamples();
    for (auto c = numCanales; c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, numMuestras);

    gOriginal.setTargetValue (gananciaOriginalObjetivo());
    gSalida.setTargetValue (gananciaSalidaObjetivo());

    auto* const* datos = buffer.getArrayOfWritePointers();
    for (int s = 0; s < numMuestras; ++s)
    {
        const auto g = gOriginal.getNextValue() * gSalida.getNextValue();
        for (int c = 0; c < numCanales; ++c)
            datos[c][s] *= g;
    }
}

AudioProcessorEditor* HS3Processor::createEditor()
{
    return new HS3Editor (*this);
}

void HS3Processor::getStateInformation (MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void HS3Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HS3Processor();
}
