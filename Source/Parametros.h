#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Identificadores de parámetros y curva de las perillas tipo fader (−∞ a +6 dB).
namespace hs3
{
namespace ids
{
    inline constexpr const char* nivelOriginal = "nivel_original";
    inline constexpr const char* nivelVozA     = "nivel_voz_a";
    inline constexpr const char* nivelVozB     = "nivel_voz_b";
    inline constexpr const char* salida        = "salida";
    inline constexpr const char* intervaloA    = "intervalo_voz_a";
    inline constexpr const char* intervaloB    = "intervalo_voz_b";
    inline constexpr const char* activaOrig    = "activa_original";
    inline constexpr const char* activaA       = "activa_voz_a";
    inline constexpr const char* activaB       = "activa_voz_b";
    inline constexpr const char* bypass        = "bypass";
    inline constexpr const char* paneoOrig     = "paneo_original";
    inline constexpr const char* paneoA        = "paneo_voz_a";
    inline constexpr const char* paneoB        = "paneo_voz_b";
    inline constexpr const char* afinacionA    = "afinacion_voz_a";
    inline constexpr const char* afinacionB    = "afinacion_voz_b";
}

// Semitonos de cada posición del selector de intervalo
inline constexpr int semitonos[] = { -12, -7, -5, -4, -3, 3, 4, 5, 7, 12 };
inline constexpr int numIntervalos = (int) std::size (semitonos);

// Puntos de la escala impresa: posición de la perilla (0–1) -> dB
struct PuntoFader { float pos; float db; };
inline constexpr PuntoFader tablaFader[] = {
    { 0.15f, -30.0f }, { 0.28f, -20.0f }, { 0.43f, -12.0f }, { 0.58f, -6.0f },
    { 0.67f,  -3.0f }, { 0.75f,   0.0f }, { 0.875f,  3.0f }, { 1.0f,   6.0f }
};

// Posición 0–1 -> ganancia lineal. Entre 0 y 0.15 se interpola en amplitud
// (de silencio a −30 dB); de ahí en adelante, lineal en dB entre puntos.
inline float posicionAGanancia (float p)
{
    p = juce::jlimit (0.0f, 1.0f, p);
    if (p <= 0.0f)
        return 0.0f;
    if (p < tablaFader[0].pos)
        return (p / tablaFader[0].pos) * juce::Decibels::decibelsToGain (tablaFader[0].db);

    for (size_t i = 1; i < std::size (tablaFader); ++i)
    {
        const auto a = tablaFader[i - 1], b = tablaFader[i];
        if (p <= b.pos)
        {
            const auto t = (p - a.pos) / (b.pos - a.pos);
            return juce::Decibels::decibelsToGain (a.db + t * (b.db - a.db));
        }
    }
    return juce::Decibels::decibelsToGain (6.0f);
}

inline juce::String posicionATexto (float p)
{
    const auto g = posicionAGanancia (p);
    if (g <= 0.0f)
        return "-inf dB";
    return juce::String (juce::Decibels::gainToDecibels (g, -120.0f), 1) + " dB";
}

inline float textoAPosicion (const juce::String& texto)
{
    const auto t = texto.trim().toLowerCase();
    if (t.startsWith ("-inf"))
        return 0.0f;

    const auto db = t.getFloatValue();
    if (db >= 6.0f)
        return 1.0f;
    if (db <= tablaFader[0].db)
    {
        const auto g = juce::Decibels::decibelsToGain (db);
        return juce::jlimit (0.0f, tablaFader[0].pos,
                             tablaFader[0].pos * g / juce::Decibels::decibelsToGain (tablaFader[0].db));
    }
    for (size_t i = 1; i < std::size (tablaFader); ++i)
    {
        const auto a = tablaFader[i - 1], b = tablaFader[i];
        if (db <= b.db)
            return a.pos + (db - a.db) / (b.db - a.db) * (b.pos - a.pos);
    }
    return 1.0f;
}
// Paneo (−1 = izquierda, 0 = centro, +1 = derecha) como texto: "L 40", "C", "R 100"
inline juce::String paneoATexto (float v)
{
    const auto n = juce::roundToInt (std::abs (v) * 100.0f);
    if (n == 0)
        return "C";
    return (v < 0.0f ? "L " : "R ") + juce::String (n);
}

inline float textoAPaneo (const juce::String& texto)
{
    const auto t = texto.trim().toUpperCase();
    const auto n = juce::jlimit (0.0f, 100.0f, t.retainCharacters ("0123456789.").getFloatValue()) / 100.0f;
    if (t.startsWith ("L"))
        return -n;
    if (t.startsWith ("R"))
        return n;
    return juce::jlimit (-1.0f, 1.0f, t.getFloatValue() / 100.0f);
}

// Ley de balance: en el centro ambos canales a 0 dB; al girar, se atenúa el opuesto
inline float gananciaIzquierda (float p) { return p > 0.0f ? 1.0f - p : 1.0f; }
inline float gananciaDerecha (float p)   { return p < 0.0f ? 1.0f + p : 1.0f; }

} // namespace hs3
