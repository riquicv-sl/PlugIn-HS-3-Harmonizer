#include "PluginEditor.h"
#include "BinaryData.h"

using namespace juce;

HS3Editor::EstiloHS3::EstiloHS3()
{
    setColour (TooltipWindow::backgroundColourId, Colour (0xffe8e0c8));
    setColour (TooltipWindow::textColourId, Colour (0xff1c1a16));
    setColour (TooltipWindow::outlineColourId, Colour (0xff56707a));
}

static RangedAudioParameter& parametro (HS3Processor& p, const char* id)
{
    auto* param = p.apvts.getParameter (id);
    jassert (param != nullptr);
    return *param;
}

HS3Editor::HS3Editor (HS3Processor& p)
    : AudioProcessorEditor (&p),
      procesador (p),
      fondo (ImageCache::getFromMemory (BinaryData::fondo_2x_png, BinaryData::fondo_2x_pngSize)),
      hojaPerilla  (BinaryData::perilla_2x_png,  BinaryData::perilla_2x_pngSize,  101, 10),
      hojaChica    (BinaryData::perilla_chica_2x_png, BinaryData::perilla_chica_2x_pngSize, 101, 10),
      hojaSelector (BinaryData::selector_2x_png, BinaryData::selector_2x_pngSize, hs3::numIntervalos, 5),
      hojaToggle   (BinaryData::toggle_2x_png,   BinaryData::toggle_2x_pngSize,   2, 2),
      hojaLampara  (BinaryData::lampara_2x_png,  BinaryData::lampara_2x_pngSize,  2, 2),
      hojaLed      (BinaryData::led_clip_2x_png, BinaryData::led_clip_2x_pngSize, 2, 2),
      hojaAguja    (BinaryData::vu_aguja_2x_png, BinaryData::vu_aguja_2x_pngSize, 101, 10),
      nivelOriginal  (hojaPerilla, parametro (p, hs3::ids::nivelOriginal)),
      nivelVozA      (hojaPerilla, parametro (p, hs3::ids::nivelVozA)),
      nivelVozB      (hojaPerilla, parametro (p, hs3::ids::nivelVozB)),
      salida         (hojaPerilla, parametro (p, hs3::ids::salida)),
      paneoOriginal  (hojaChica, parametro (p, hs3::ids::paneoOrig)),
      afinacionA     (hojaChica, parametro (p, hs3::ids::afinacionA)),
      paneoA         (hojaChica, parametro (p, hs3::ids::paneoA)),
      afinacionB     (hojaChica, parametro (p, hs3::ids::afinacionB)),
      paneoB         (hojaChica, parametro (p, hs3::ids::paneoB)),
      intervaloA     (hojaSelector, parametro (p, hs3::ids::intervaloA)),
      intervaloB     (hojaSelector, parametro (p, hs3::ids::intervaloB)),
      activaOriginal (hojaToggle, parametro (p, hs3::ids::activaOrig), true),
      activaVozA     (hojaToggle, parametro (p, hs3::ids::activaA), true),
      activaVozB     (hojaToggle, parametro (p, hs3::ids::activaB), true),
      bypass         (hojaToggle, parametro (p, hs3::ids::bypass), false),
      lampara (hojaLampara),
      ledClip (hojaLed),
      aguja   (hojaAguja),
      enlaceLampara (parametro (p, hs3::ids::bypass),
                     [this] (float v) { lampara.setCuadro (v > 0.5f ? 0 : 1); }, nullptr)
{
    setLookAndFeel (&estilo);

    // Orden de capas: perillas y selectores, toggles, luces y, al final, la aguja del VU
    for (auto* c : std::initializer_list<Component*> { &nivelOriginal, &nivelVozA, &nivelVozB, &salida,
                                                       &paneoOriginal, &afinacionA, &paneoA, &afinacionB, &paneoB,
                                                       &intervaloA, &intervaloB,
                                                       &activaOriginal, &activaVozA, &activaVozB, &bypass,
                                                       &lampara, &ledClip, &aguja })
        addAndMakeVisible (c);

    enlaceLampara.sendInitialUpdate();
    setSize (960, 480);
    startTimerHz (60);
}

HS3Editor::~HS3Editor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void HS3Editor::paint (Graphics& g)
{
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (fondo, getLocalBounds().toFloat());
}

void HS3Editor::resized()
{
    // Posiciones (esquina superior izquierda, px a 1x) tomadas de layout.json
    nivelOriginal.setBounds (104, 200, 104, 104);
    nivelVozA    .setBounds (328, 200, 104, 104);
    nivelVozB    .setBounds (552, 200, 104, 104);
    salida       .setBounds (764, 200, 104, 104);

    intervaloA.setBounds (336, 94, 88, 88);
    intervaloB.setBounds (560, 94, 88, 88);

    paneoOriginal.setBounds (120, 316, 72, 72);
    afinacionA   .setBounds (294, 316, 72, 72);
    paneoA       .setBounds (394, 316, 72, 72);
    afinacionB   .setBounds (518, 316, 72, 72);
    paneoB       .setBounds (618, 316, 72, 72);

    activaOriginal.setBounds (120, 412, 72, 72);
    activaVozA    .setBounds (344, 412, 72, 72);
    activaVozB    .setBounds (568, 412, 72, 72);
    bypass        .setBounds (780, 412, 72, 72);

    lampara.setBounds (784, 320, 64, 64);
    ledClip.setBounds (868, 179, 32, 32);
    aguja  .setBounds (740, 80, 152, 96);
}

void HS3Editor::timerCallback()
{
    // Aguja: la escala va de 0 a 141,3 % de 0 VU (+3 VU) en 101 cuadros
    const auto lectura = procesador.getLecturaVU();
    aguja.setCuadro (jlimit (0, 100, roundToInt (lectura * 100.0f / 1.413f)));

    // LED de clip: se mantiene encendido 1 s después del último clip
    const auto ahora = Time::getMillisecondCounter();
    if (procesador.tomarClip())
        clipHasta = ahora + 1000;
    ledClip.setCuadro (ahora < clipHasta ? 1 : 0);
}
