#pragma once
#include "PluginProcessor.h"
#include "Filmstrip.h"

class HS3Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HS3Editor (HS3Processor&);
    ~HS3Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    juce::uint32 clipHasta = 0;

    struct EstiloHS3 : juce::LookAndFeel_V4
    {
        EstiloHS3();
    };

    HS3Processor& procesador;
    EstiloHS3 estilo;

    juce::Image fondo;
    HojaCuadros hojaPerilla, hojaChica, hojaSelector, hojaToggle, hojaLampara, hojaLed, hojaAguja;

    PerillaFilmstrip nivelOriginal, nivelVozA, nivelVozB, salida;
    PerillaFilmstrip paneoOriginal, afinacionA, paneoA, afinacionB, paneoB;
    SelectorFilmstrip intervaloA, intervaloB;
    ToggleFilmstrip activaOriginal, activaVozA, activaVozB, bypass;
    IndicadorFilmstrip lampara, ledClip, aguja;

    juce::ParameterAttachment enlaceLampara;
    juce::TooltipWindow tooltip { this, 300 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HS3Editor)
};
