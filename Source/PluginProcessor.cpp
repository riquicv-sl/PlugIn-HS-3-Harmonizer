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

    StringArray intervalos;
    for (auto st : hs3::semitonos)
        intervalos.add ((st > 0 ? "+" : "") + String (st) + " st");
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { hs3::ids::intervaloA, 1 }, "Intervalo voz A", intervalos, 9));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { hs3::ids::intervaloB, 1 }, "Intervalo voz B", intervalos, 8));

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
    pNivelA     = apvts.getRawParameterValue (hs3::ids::nivelVozA);
    pNivelB     = apvts.getRawParameterValue (hs3::ids::nivelVozB);
    pActivaOrig = apvts.getRawParameterValue (hs3::ids::activaOrig);
    pActivaA    = apvts.getRawParameterValue (hs3::ids::activaA);
    pActivaB    = apvts.getRawParameterValue (hs3::ids::activaB);
    pIntervaloA = apvts.getRawParameterValue (hs3::ids::intervaloA);
    pIntervaloB = apvts.getRawParameterValue (hs3::ids::intervaloB);
    pSalida     = apvts.getRawParameterValue (hs3::ids::salida);
}

bool HS3Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return (out == AudioChannelSet::stereo() || out == AudioChannelSet::mono())
           && layouts.getMainInputChannelSet() == out;
}

// Ganancia objetivo de una voz. En bypass solo suena la original a 0 dB
// (retrasada, para que el DAW mantenga la compensación de latencia).
float HS3Processor::objetivoVoz (std::atomic<float>* nivel, std::atomic<float>* activa, bool esOriginal) const
{
    if (bypassParam->get())
        return esOriginal ? 1.0f : 0.0f;
    return activa->load() > 0.5f ? hs3::posicionAGanancia (nivel->load()) : 0.0f;
}

double HS3Processor::factorIntervalo (std::atomic<float>* intervalo)
{
    const auto i = jlimit (0, hs3::numIntervalos - 1, roundToInt (intervalo->load()));
    return std::pow (2.0, hs3::semitonos[i] / 12.0);
}

void HS3Processor::prepareToPlay (double sampleRate, int)
{
    for (int c = 0; c < maxCanales; ++c)
    {
        vozA[c].prepare (sampleRate);
        vozB[c].prepare (sampleRate);
    }
    latencia = vozA[0].getLatencia();
    setLatencySamples (latencia);

    for (auto& r : retardo)
        r.assign ((size_t) latencia, 0.0f);
    posRetardo = 0;

    // Rampas de 20 ms para evitar clics al mover controles, mutes y bypass
    for (auto* g : { &gOriginal, &gVozA, &gVozB, &gSalida })
        g->reset (sampleRate, 0.02);
    gOriginal.setCurrentAndTargetValue (objetivoVoz (pNivelOrig, pActivaOrig, true));
    gVozA.setCurrentAndTargetValue (objetivoVoz (pNivelA, pActivaA, false));
    gVozB.setCurrentAndTargetValue (objetivoVoz (pNivelB, pActivaB, false));
    gSalida.setCurrentAndTargetValue (bypassParam->get() ? 1.0f : Decibels::decibelsToGain (pSalida->load()));
}

void HS3Processor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;

    const auto numCanales = jmin (getTotalNumInputChannels(), maxCanales);
    const auto numMuestras = buffer.getNumSamples();
    for (auto c = numCanales; c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, numMuestras);

    gOriginal.setTargetValue (objetivoVoz (pNivelOrig, pActivaOrig, true));
    gVozA.setTargetValue (objetivoVoz (pNivelA, pActivaA, false));
    gVozB.setTargetValue (objetivoVoz (pNivelB, pActivaB, false));
    gSalida.setTargetValue (bypassParam->get() ? 1.0f : Decibels::decibelsToGain (pSalida->load()));

    const auto factorA = factorIntervalo (pIntervaloA);
    const auto factorB = factorIntervalo (pIntervaloB);
    for (int c = 0; c < numCanales; ++c)
    {
        vozA[c].setFactor (factorA);
        vozB[c].setFactor (factorB);
    }

    auto* const* datos = buffer.getArrayOfWritePointers();
    for (int s = 0; s < numMuestras; ++s)
    {
        const auto go = gOriginal.getNextValue();
        const auto ga = gVozA.getNextValue();
        const auto gb = gVozB.getNextValue();
        const auto gs = gSalida.getNextValue();

        for (int c = 0; c < numCanales; ++c)
        {
            const auto x = datos[c][s];

            // Las voces se procesan siempre, aunque estén en mute, para que al
            // activarlas no haya un hueco mientras se llena el análisis.
            const auto a = vozA[c].procesar (x);
            const auto b = vozB[c].procesar (x);

            auto& linea = retardo[c];
            const auto original = linea[(size_t) posRetardo];
            linea[(size_t) posRetardo] = x;

            datos[c][s] = (original * go + a * ga + b * gb) * gs;
        }
        if (++posRetardo >= latencia)
            posRetardo = 0;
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
