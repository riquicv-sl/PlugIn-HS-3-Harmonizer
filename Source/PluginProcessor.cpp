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

    auto paneo = [] (const char* id, const char* nombre)
    {
        return std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, nombre, NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int) { return hs3::paneoATexto (v); })
                .withValueFromStringFunction ([] (const String& s) { return hs3::textoAPaneo (s); }));
    };
    layout.add (paneo (hs3::ids::paneoOrig, "Paneo original"));
    layout.add (paneo (hs3::ids::paneoA, "Paneo voz A"));
    layout.add (paneo (hs3::ids::paneoB, "Paneo voz B"));

    auto afinacion = [] (const char* id, const char* nombre)
    {
        return std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, nombre, NormalisableRange<float> (-50.0f, 50.0f, 1.0f), 0.0f,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int)
                                              { return (v > 0.0f ? "+" : "") + String (roundToInt (v)) + " cents"; }));
    };
    layout.add (afinacion (hs3::ids::afinacionA, "Afinación voz A"));
    layout.add (afinacion (hs3::ids::afinacionB, "Afinación voz B"));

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
    pPaneoOrig  = apvts.getRawParameterValue (hs3::ids::paneoOrig);
    pPaneoA     = apvts.getRawParameterValue (hs3::ids::paneoA);
    pPaneoB     = apvts.getRawParameterValue (hs3::ids::paneoB);
    pAfinacionA = apvts.getRawParameterValue (hs3::ids::afinacionA);
    pAfinacionB = apvts.getRawParameterValue (hs3::ids::afinacionB);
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

double HS3Processor::factorIntervalo (std::atomic<float>* intervalo, std::atomic<float>* cents)
{
    const auto i = jlimit (0, hs3::numIntervalos - 1, roundToInt (intervalo->load()));
    return std::pow (2.0, (hs3::semitonos[i] + cents->load() / 100.0) / 12.0);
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

    dt = 1.0 / sampleRate;
    vuPosicion = vuVelocidad = 0.0;
    lecturaVU = 0.0f;

    // Rampas de 20 ms para evitar clics al mover controles, mutes y bypass
    for (auto* g : { &gOriginal, &gVozA, &gVozB, &gSalida, &panOrig, &panA, &panB })
        g->reset (sampleRate, 0.02);
    panOrig.setCurrentAndTargetValue (pPaneoOrig->load());
    panA.setCurrentAndTargetValue (pPaneoA->load());
    panB.setCurrentAndTargetValue (pPaneoB->load());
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

    // En bypass el paneo vuelve al centro (señal original intacta)
    const auto enBypass = bypassParam->get();
    panOrig.setTargetValue (enBypass ? 0.0f : pPaneoOrig->load());
    panA.setTargetValue (pPaneoA->load());
    panB.setTargetValue (pPaneoB->load());
    const bool estereo = numCanales == 2;

    const auto factorA = factorIntervalo (pIntervaloA, pAfinacionA);
    const auto factorB = factorIntervalo (pIntervaloB, pAfinacionB);
    for (int c = 0; c < numCanales; ++c)
    {
        vozA[c].setFactor (factorA);
        vozB[c].setFactor (factorB);
    }

    auto* const* datos = buffer.getArrayOfWritePointers();
    bool clipEnBloque = false;
    for (int s = 0; s < numMuestras; ++s)
    {
        const auto go = gOriginal.getNextValue();
        const auto ga = gVozA.getNextValue();
        const auto gb = gVozB.getNextValue();
        const auto gs = gSalida.getNextValue();
        const auto po = panOrig.getNextValue();
        const auto pa = panA.getNextValue();
        const auto pb = panB.getNextValue();

        float picoMuestra = 0.0f;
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

            float ko = go, ka = ga, kb = gb;
            if (estereo)
            {
                const bool izquierdo = c == 0;
                ko *= izquierdo ? hs3::gananciaIzquierda (po) : hs3::gananciaDerecha (po);
                ka *= izquierdo ? hs3::gananciaIzquierda (pa) : hs3::gananciaDerecha (pa);
                kb *= izquierdo ? hs3::gananciaIzquierda (pb) : hs3::gananciaDerecha (pb);
            }
            const auto y = (original * ko + a * ka + b * kb) * gs;
            datos[c][s] = y;
            picoMuestra = jmax (picoMuestra, std::abs (y));
        }

        // VU: señal rectificada (calibrada al pico de un seno) por el filtro
        // de segundo orden; LED de clip al llegar a 0 dBFS
        const auto u = (double) picoMuestra * MathConstants<double>::halfPi;
        vuVelocidad += (omegaVU * omegaVU * (u - vuPosicion) - 2.0 * omegaVU * vuVelocidad) * dt;
        vuPosicion += vuVelocidad * dt;
        if (picoMuestra >= 1.0f)
            clipEnBloque = true;
        if (++posRetardo >= latencia)
            posRetardo = 0;
    }

    lecturaVU = (float) jmax (0.0, vuPosicion / referenciaVU);
    if (clipEnBloque)
        hayClip = true;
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
