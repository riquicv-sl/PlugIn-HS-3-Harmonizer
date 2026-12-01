#pragma once
#include "PluginProcessor.h"
#include "Filmstrip.h"

class HS3Editor : public juce::AudioProcessorEditor
{
public:
    explicit HS3Editor (HS3Processor&);
    ~HS3Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct EstiloHS3 : juce::LookAndFeel_V4
    {
        EstiloHS3();
    };

    HS3Processor& procesador;
    EstiloHS3 estilo;

    juce::Image fondo;
    HojaCuadros hojaPerilla, hojaSelector, hojaToggle, hojaLampara, hojaLed, hojaAguja;

    PerillaFilmstrip nivelOriginal, nivelVozA, nivelVozB, salida;
    SelectorFilmstrip intervaloA, intervaloB;
    ToggleFilmstrip activaOriginal, activaVozA, activaVozB, bypass;
    IndicadorFilmstrip lampara, ledClip, aguja;

    juce::ParameterAttachment enlaceLampara;
    juce::TooltipWindow tooltip { this, 300 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HS3Editor)
};
