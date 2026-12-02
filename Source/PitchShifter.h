#pragma once
#include <cmath>
#include <vector>
#include <algorithm>

// Desplazador de tono por vocoder de fase con bloqueo de fase (un canal).
// Analiza la señal con ventanas Hann superpuestas (factor 8), estima la
// frecuencia real de cada pico del espectro y lo desplaza por el factor
// pedido junto con sus bins vecinos, conservando su forma y su nivel.
// La duración del audio no cambia.
// Latencia fija = tamaño de la FFT (≈ 43 ms a cualquier frecuencia de muestreo).
class PitchShifter
{
public:
    void prepare (double sampleRate)
    {
        // Mantener la resolución en frecuencia aunque suba la frecuencia de muestreo
        n = sampleRate <= 50000.0 ? 2048 : (sampleRate <= 100000.0 ? 4096 : 8192);
        mitad = n / 2;
        salto = n / sobremuestreo;
        latencia = n - salto;
        hzPorBin = sampleRate / (double) n;
        esperado = 2.0 * pi * (double) salto / (double) n;

        fifoEntrada.assign ((size_t) n, 0.0f);
        fifoSalida.assign ((size_t) n, 0.0f);
        acumulado.assign ((size_t) (2 * n), 0.0f);
        reales.assign ((size_t) n, 0.0);
        imags.assign ((size_t) n, 0.0);
        ventana.resize ((size_t) n);
        for (int k = 0; k < n; ++k)
            ventana[(size_t) k] = 0.5 - 0.5 * std::cos (2.0 * pi * k / n);

        faseAnterior.assign ((size_t) mitad + 1, 0.0);
        faseSalida.assign ((size_t) mitad + 1, 0.0);
        magAna.assign ((size_t) mitad + 1, 0.0);
        faseAna.assign ((size_t) mitad + 1, 0.0);
        frecAna.assign ((size_t) mitad + 1, 0.0);
        acumRe.assign ((size_t) mitad + 1, 0.0);
        acumIm.assign ((size_t) mitad + 1, 0.0);
        picos.assign ((size_t) mitad + 1, 0);

        prepararFFT();
        posicion = latencia;
    }

    void setFactor (double f) { factor = f; }
    int getLatencia() const { return n; }   // retardo real de entrada a salida

    float procesar (float x)
    {
        fifoEntrada[(size_t) posicion] = x;
        const float y = fifoSalida[(size_t) (posicion - latencia)];

        if (++posicion >= n)
        {
            posicion = latencia;
            procesarCuadro();
        }
        return y;
    }

private:
    static constexpr double pi = 3.14159265358979323846;
    static constexpr int sobremuestreo = 8;

    void procesarCuadro()
    {
        // Análisis
        for (int k = 0; k < n; ++k)
        {
            reales[(size_t) k] = fifoEntrada[(size_t) k] * ventana[(size_t) k];
            imags[(size_t) k] = 0.0;
        }
        fft (false);

        double magMax = 0.0;
        for (int k = 0; k <= mitad; ++k)
        {
            const double re = reales[(size_t) k], im = imags[(size_t) k];
            const double mag = 2.0 * std::sqrt (re * re + im * im);
            const double fase = std::atan2 (im, re);

            // Frecuencia real del bin a partir del avance de fase entre cuadros
            double d = fase - faseAnterior[(size_t) k];
            faseAnterior[(size_t) k] = fase;
            d -= (double) k * esperado;
            d = envolver (d);
            d = (double) sobremuestreo * d / (2.0 * pi);

            magAna[(size_t) k] = mag;
            faseAna[(size_t) k] = fase;
            frecAna[(size_t) k] = ((double) k + d) * hzPorBin;
            magMax = std::max (magMax, mag);
        }

        // Picos del espectro (máximos locales sobre ±2 bins, a menos de 100 dB del máximo)
        int numPicos = 0;
        const double umbral = magMax * 1.0e-5;
        for (int k = 2; k <= mitad - 2; ++k)
        {
            const double m = magAna[(size_t) k];
            if (m > umbral && m > magAna[(size_t) k - 1] && m >= magAna[(size_t) k + 1]
                && m > magAna[(size_t) k - 2] && m >= magAna[(size_t) k + 2])
                picos[(size_t) numPicos++] = k;
        }

        // Cada pico se desplaza junto con su zona de influencia (hasta la mitad
        // del camino al pico vecino), conservando la relación de fase entre los
        // bins de la zona (bloqueo de fase). Se acumula en forma compleja.
        std::fill (acumRe.begin(), acumRe.end(), 0.0);
        std::fill (acumIm.begin(), acumIm.end(), 0.0);
        for (int i = 0; i < numPicos; ++i)
        {
            const int p = picos[(size_t) i];
            const int desde = i == 0 ? 0 : (picos[(size_t) i - 1] + p) / 2 + 1;
            const int hasta = i == numPicos - 1 ? mitad : (p + picos[(size_t) i + 1]) / 2;

            const double frecDestino = frecAna[(size_t) p] * factor;
            const int pDestino = (int) std::lround (frecDestino / hzPorBin);
            if (pDestino < 0 || pDestino > mitad)
                continue;
            const int desplazamiento = pDestino - p;

            // Fase de salida del pico: continúa la del cuadro anterior en ese bin
            const double fasePico = faseSalida[(size_t) pDestino]
                                    + 2.0 * pi * (double) salto * frecDestino / (hzPorBin * (double) n);

            for (int k = desde; k <= hasta; ++k)
            {
                const int destino = k + desplazamiento;
                if (destino < 0 || destino > mitad)
                    continue;
                const double fase = fasePico + faseAna[(size_t) k] - faseAna[(size_t) p];
                acumRe[(size_t) destino] += magAna[(size_t) k] * std::cos (fase);
                acumIm[(size_t) destino] += magAna[(size_t) k] * std::sin (fase);
            }
        }

        // Síntesis
        for (int k = 0; k <= mitad; ++k)
        {
            const double re = acumRe[(size_t) k], im = acumIm[(size_t) k];
            if (re * re + im * im > 1.0e-30)
                faseSalida[(size_t) k] = std::atan2 (im, re);
            reales[(size_t) k] = re;
            imags[(size_t) k] = im;
        }
        for (int k = mitad + 1; k < n; ++k)
            reales[(size_t) k] = imags[(size_t) k] = 0.0;

        fft (true);

        // Ventana de síntesis y suma con solapamiento
        const double escala = 2.0 / ((double) mitad * (double) sobremuestreo) * correccionNivel;
        for (int k = 0; k < n; ++k)
            acumulado[(size_t) k] += (float) (ventana[(size_t) k] * reales[(size_t) k] * escala);

        std::copy (acumulado.begin(), acumulado.begin() + salto, fifoSalida.begin());
        std::copy (acumulado.begin() + salto, acumulado.end(), acumulado.begin());
        std::fill (acumulado.end() - salto, acumulado.end(), 0.0f);
        std::copy (fifoEntrada.begin() + salto, fifoEntrada.end(), fifoEntrada.begin());
    }

    static double envolver (double fase)
    {
        return fase - 2.0 * pi * std::floor ((fase + pi) / (2.0 * pi));
    }

    // FFT compleja radix-2 en el sitio (sin reservar memoria al procesar)
    void prepararFFT()
    {
        bits = 0;
        while ((1 << bits) < n)
            ++bits;
        inversion.resize ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            int r = 0;
            for (int b = 0; b < bits; ++b)
                r |= ((i >> b) & 1) << (bits - 1 - b);
            inversion[(size_t) i] = r;
        }
        cosenos.resize ((size_t) mitad);
        senos.resize ((size_t) mitad);
        for (int i = 0; i < mitad; ++i)
        {
            cosenos[(size_t) i] = std::cos (2.0 * pi * i / n);
            senos[(size_t) i] = std::sin (2.0 * pi * i / n);
        }
    }

    void fft (bool inversa)
    {
        for (int i = 0; i < n; ++i)
        {
            const int j = inversion[(size_t) i];
            if (j > i)
            {
                std::swap (reales[(size_t) i], reales[(size_t) j]);
                std::swap (imags[(size_t) i], imags[(size_t) j]);
            }
        }
        const double signo = inversa ? 1.0 : -1.0;
        for (int largo = 2; largo <= n; largo <<= 1)
        {
            const int medio = largo / 2, paso = n / largo;
            for (int i = 0; i < n; i += largo)
                for (int j = 0; j < medio; ++j)
                {
                    const double wr = cosenos[(size_t) (j * paso)];
                    const double wi = signo * senos[(size_t) (j * paso)];
                    const size_t a = (size_t) (i + j), b = (size_t) (i + j + medio);
                    const double tr = reales[b] * wr - imags[b] * wi;
                    const double ti = reales[b] * wi + imags[b] * wr;
                    reales[b] = reales[a] - tr;
                    imags[b] = imags[a] - ti;
                    reales[a] += tr;
                    imags[a] += ti;
                }
        }
    }

public:
    // Ajuste fino de nivel (se calibra midiendo; 1 = fórmula teórica)
    double correccionNivel = 2.0 / 3.0;   // ventanas Hann con solapamiento x8

private:
    int n = 2048, mitad = 1024, salto = 256, latencia = 1792, posicion = 1792, bits = 11;
    double hzPorBin = 1.0, esperado = 0.0, factor = 1.0;

    std::vector<float> fifoEntrada, fifoSalida, acumulado;
    std::vector<double> reales, imags, ventana;
    std::vector<double> faseAnterior, faseSalida, magAna, faseAna, frecAna, acumRe, acumIm;
    std::vector<int> inversion, picos;
    std::vector<double> cosenos, senos;
};
