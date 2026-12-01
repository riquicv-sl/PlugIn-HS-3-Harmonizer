#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

// Hoja de cuadros en cuadrícula (imagen @2x). El cuadro n está en la
// columna n % columnas y la fila n / columnas.
struct HojaCuadros
{
    HojaCuadros (const void* datos, int tamano, int numCuadros, int columnas)
        : imagen (juce::ImageCache::getFromMemory (datos, tamano)), cuadros (numCuadros), cols (columnas)
    {
        const int filas = (cuadros + cols - 1) / cols;
        ancho = imagen.getWidth() / cols;
        alto  = imagen.getHeight() / filas;
    }

    void dibujar (juce::Graphics& g, int cuadro, juce::Rectangle<int> destino) const
    {
        cuadro = juce::jlimit (0, cuadros - 1, cuadro);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (imagen, destino.getX(), destino.getY(), destino.getWidth(), destino.getHeight(),
                     (cuadro % cols) * ancho, (cuadro / cols) * alto, ancho, alto);
    }

    juce::Image imagen;
    int cuadros = 1, cols = 1, ancho = 0, alto = 0;
};

// Perilla: arrastre vertical (200 px = recorrido completo), Shift = ajuste fino,
// doble clic = valor por defecto, rueda del ratón = pasos de 2 %.
class PerillaFilmstrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    PerillaFilmstrip (const HojaCuadros& h, juce::RangedAudioParameter& p)
        : hoja (h), param (p), enlace (p, [this] (float) { actualizar(); }, nullptr)
    {
        enlace.sendInitialUpdate();
    }

    void paint (juce::Graphics& g) override
    {
        hoja.dibujar (g, juce::roundToInt (param.getValue() * (float) (hoja.cuadros - 1)), getLocalBounds());
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        ultimoY = e.position.y;
        valor = param.getValue();
        enlace.beginGesture();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        const auto sensibilidad = e.mods.isShiftDown() ? 1000.0f : 200.0f;
        valor = juce::jlimit (0.0f, 1.0f, valor - (e.position.y - ultimoY) / sensibilidad);
        ultimoY = e.position.y;
        enlace.setValueAsPartOfGesture (param.convertFrom0to1 (valor));
    }

    void mouseUp (const juce::MouseEvent&) override { enlace.endGesture(); }

    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        enlace.setValueAsPartOfGesture (param.convertFrom0to1 (param.getDefaultValue()));
    }

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        const auto v = juce::jlimit (0.0f, 1.0f, param.getValue() + (w.deltaY > 0 ? 0.02f : -0.02f));
        enlace.setValueAsCompleteGesture (param.convertFrom0to1 (v));
    }

private:
    void actualizar()
    {
        setTooltip (param.getName (64) + ": " + param.getCurrentValueAsText());
        repaint();
    }

    const HojaCuadros& hoja;
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment enlace;
    float ultimoY = 0.0f, valor = 0.0f;
};

// Selector de pasos: clic en la mitad izquierda baja un paso y en la derecha
// sube uno; arrastre vertical (25 px por paso) o rueda del ratón.
class SelectorFilmstrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    SelectorFilmstrip (const HojaCuadros& h, juce::RangedAudioParameter& p)
        : hoja (h), param (p), enlace (p, [this] (float) { actualizar(); }, nullptr)
    {
        enlace.sendInitialUpdate();
    }

    void paint (juce::Graphics& g) override { hoja.dibujar (g, indice(), getLocalBounds()); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        inicioY = e.position.y;
        indiceInicial = indice();
        movido = false;
        enlace.beginGesture();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        const int pasos = juce::roundToInt ((inicioY - e.position.y) / 25.0f);
        if (pasos != 0)
            movido = true;
        enlace.setValueAsPartOfGesture ((float) limitar (indiceInicial + pasos));
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! movido && getLocalBounds().contains (e.getPosition()))
            enlace.setValueAsPartOfGesture ((float) limitar (indice() + (e.position.x < (float) getWidth() * 0.5f ? -1 : 1)));
        enlace.endGesture();
    }

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        enlace.setValueAsCompleteGesture ((float) limitar (indice() + (w.deltaY > 0 ? 1 : -1)));
    }

private:
    int indice() const { return juce::roundToInt (param.convertFrom0to1 (param.getValue())); }
    int limitar (int i) const { return juce::jlimit (0, hoja.cuadros - 1, i); }

    void actualizar()
    {
        setTooltip (param.getName (64) + ": " + param.getCurrentValueAsText());
        repaint();
    }

    const HojaCuadros& hoja;
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment enlace;
    float inicioY = 0.0f;
    int indiceInicial = 0;
    bool movido = false;
};

// Interruptor de palanca de dos posiciones. cuadro0EsVerdadero indica si la
// palanca arriba (cuadro 0) corresponde al valor "verdadero" del parámetro.
class ToggleFilmstrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    ToggleFilmstrip (const HojaCuadros& h, juce::RangedAudioParameter& p, bool cuadro0EsVerdadero)
        : hoja (h), param (p), arribaEsVerdadero (cuadro0EsVerdadero),
          enlace (p, [this] (float) { actualizar(); }, nullptr)
    {
        enlace.sendInitialUpdate();
    }

    void paint (juce::Graphics& g) override
    {
        hoja.dibujar (g, valor() == arribaEsVerdadero ? 0 : 1, getLocalBounds());
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (getLocalBounds().contains (e.getPosition()))
            enlace.setValueAsCompleteGesture (valor() ? 0.0f : 1.0f);
    }

private:
    bool valor() const { return param.getValue() >= 0.5f; }

    void actualizar()
    {
        setTooltip (param.getName (64) + ": " + param.getCurrentValueAsText());
        repaint();
    }

    const HojaCuadros& hoja;
    juce::RangedAudioParameter& param;
    bool arribaEsVerdadero;
    juce::ParameterAttachment enlace;
};

// Indicador sin interacción (luz, LED, aguja del VU).
class IndicadorFilmstrip : public juce::Component
{
public:
    explicit IndicadorFilmstrip (const HojaCuadros& h) : hoja (h)
    {
        setInterceptsMouseClicks (false, false);
    }

    void setCuadro (int c)
    {
        if (c != cuadro)
        {
            cuadro = c;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override { hoja.dibujar (g, cuadro, getLocalBounds()); }

private:
    const HojaCuadros& hoja;
    int cuadro = 0;
};
