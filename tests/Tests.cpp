// Pruebas del motor de audio y de la interfaz. Salida != 0 si algo falla.
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <new>

static thread_local bool countAllocations = false; // solo el hilo que llama a processBlock
static std::atomic<int> allocations { 0 };
void* operator new (std::size_t n)
{
    if (countAllocations) ++allocations;
    if (auto* p = std::malloc (n != 0 ? n : 1)) return p;
    throw std::bad_alloc();
}
void operator delete (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }

static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8());
    if (! ok) ++failures;
}

using Processor = LaPautaHarmoniEQAudioProcessor;

static void set (Processor& p, const juce::String& id, float value)
{
    auto* param = p.parameters.getParameter (id);
    jassert (param != nullptr);
    param->setValueNotifyingHost (param->convertTo0to1 (value));
}

// Procesa un seno por bloques y devuelve el canal izquierdo completo.
static std::vector<float> runSine (Processor& p, double sr, double hz, float amp, int block, int total)
{
    std::vector<float> out;
    juce::MidiBuffer midi;
    for (int pos = 0; pos < total; pos += block)
    {
        juce::AudioBuffer<float> b (2, block);
        for (int i = 0; i < block; ++i)
        {
            const float v = amp * (float) std::sin (juce::MathConstants<double>::twoPi * hz * (pos + i) / sr);
            b.setSample (0, i, v);
            b.setSample (1, i, v);
        }
        p.processBlock (b, midi);
        for (int i = 0; i < block; ++i) out.push_back (b.getSample (0, i));
    }
    return out;
}

// Amplitud de una frecuencia en el ultimo segundo (Goertzel)
static double amplitude (const std::vector<float>& x, double sr, double hz)
{
    const int n = (int) sr;
    const auto start = x.size() - (size_t) n;
    double re = 0, im = 0;
    for (int i = 0; i < n; ++i)
    {
        const double a = juce::MathConstants<double>::twoPi * hz * i / sr;
        re += x[start + (size_t) i] * std::cos (a);
        im += x[start + (size_t) i] * std::sin (a);
    }
    return 2.0 * std::sqrt (re * re + im * im) / n;
}

static double gainDbAt (Processor& p, double sr, double hz)
{
    p.prepareToPlay (sr, 512);
    const float amp = 0.1f;
    auto out = runSine (p, sr, hz, amp, 512, (int) sr * 2);
    return juce::Decibels::gainToDecibels (amplitude (out, sr, hz) / amp);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const double sr = 48000.0;

    {
        Processor p;
        p.setPlayConfigDetails (2, 2, sr, 512);
        check (std::abs (gainDbAt (p, sr, 1000)) < 0.01, "plano por defecto: ganancia 0 dB");

        const double freqs[] = { 80, 250, 700, 1800, 5000, 12000 };
        for (int b = 0; b < hq::numBands; ++b)
        {
            set (p, hq::paramID (b, "GAIN"), 9.0f);
            const double up = gainDbAt (p, sr, freqs[b]);
            set (p, hq::paramID (b, "GAIN"), -9.0f);
            const double down = gainDbAt (p, sr, freqs[b]);
            check (std::abs (up - 9.0) < 0.15 && std::abs (down + 9.0) < 0.15,
                   "banda " + juce::String (b + 1) + ": +9 / -9 dB medidos " + juce::String (up, 2) + " / " + juce::String (down, 2));
            set (p, hq::paramID (b, "BYPASS"), 1.0f);
            check (std::abs (gainDbAt (p, sr, freqs[b])) < 0.01, "banda " + juce::String (b + 1) + ": bypass deja la senal intacta");
            set (p, hq::paramID (b, "BYPASS"), 0.0f);
            set (p, hq::paramID (b, "GAIN"), 0.0f);
        }

        set (p, "B3_GAIN", 12.0f);
        set (p, "B3_Q", 0.5f);
        const double wide = gainDbAt (p, sr, 1400);
        set (p, "B3_Q", 6.0f);
        const double narrow = gainDbAt (p, sr, 1400);
        check (wide > narrow + 4.0, "Q cambia el ancho de banda");
        set (p, "B3_GAIN", 0.0f);
        set (p, "B3_Q", 0.8f);

        set (p, "INPUT", 6.0f);
        set (p, "OUTPUT", -12.0f);
        check (std::abs (gainDbAt (p, sr, 1000) + 6.0) < 0.05, "entrada +6 y salida -12 = -6 dB");
        set (p, "INPUT", 0.0f);
        set (p, "OUTPUT", 0.0f);

        const char* modes[] = { "", "Harmonic", "Exciter", "Saturation" };
        set (p, "B4_FREQ", 1000.0f);
        set (p, "B4_AMOUNT", 80.0f);
        for (int m = 1; m <= 3; ++m)
        {
            set (p, "B4_MODE", (float) m);
            p.prepareToPlay (sr, 512);
            auto out = runSine (p, sr, 1000, 0.5f, 512, (int) sr * 2);
            const double h2 = amplitude (out, sr, 2000), h3 = amplitude (out, sr, 3000), dc = amplitude (out, sr, 0) / 2;
            check (h2 + h3 > 0.005 && dc < 0.001, juce::String (modes[m]) + ": genera armonicos (H2=" + juce::String (h2, 4)
                   + " H3=" + juce::String (h3, 4) + ") sin DC (" + juce::String (dc, 6) + ")");
            set (p, "B4_MIX", 0.0f);
            check (std::abs (gainDbAt (p, sr, 1000)) < 0.01, juce::String (modes[m]) + ": Mix 0 % = sin efecto");
            set (p, "B4_MIX", 100.0f);
        }
    }

    // Todas las frecuencias de muestreo y tamanos de buffer, con todo activo y automatizacion
    {
        bool finite = true;
        int totalAllocations = 0;
        for (double rate : { 22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
            for (int block : { 1, 16, 33, 64, 512, 4096 })
            {
                Processor p;
                p.setPlayConfigDetails (2, 2, rate, block);
                p.prepareToPlay (rate, block);
                p.analyzerActive = true;
                juce::Random rng (1);
                juce::MidiBuffer midi;
                juce::AudioBuffer<float> buffer (2, block);
                for (int i = 0; i < 40; ++i)
                {
                    for (int b = 0; b < hq::numBands; ++b)
                        for (auto* s : { "FREQ", "GAIN", "Q", "MODE", "AMOUNT", "MIX", "BYPASS" })
                            if (rng.nextInt (6) == 0)
                                p.parameters.getParameter (hq::paramID (b, s))->setValueNotifyingHost (rng.nextFloat());
                    for (int ch = 0; ch < 2; ++ch)
                        for (int n = 0; n < block; ++n)
                            buffer.setSample (ch, n, rng.nextFloat() - 0.5f);
                    allocations = 0;
                    countAllocations = true;
                    p.processBlock (buffer, midi);
                    countAllocations = false;
                    totalAllocations += allocations;
                    for (int ch = 0; ch < 2; ++ch)
                        for (int n = 0; n < block; ++n)
                            finite = finite && std::isfinite (buffer.getSample (ch, n));
                }
            }
        check (finite, "salida finita a 22-192 kHz y buffers de 1 a 4096 con automatizacion");
        check (totalAllocations == 0, "processBlock no reserva memoria (" + juce::String (totalAllocations) + ")");
    }

    // Sin clics al hacer bypass / cambiar modo / saltar la ganancia
    {
        Processor p;
        p.setPlayConfigDetails (2, 2, sr, 64);
        set (p, "B3_GAIN", 12.0f);
        set (p, "B3_FREQ", 200.0f);
        p.prepareToPlay (sr, 64);
        std::vector<float> all;
        juce::MidiBuffer midi;
        for (int i = 0; i < 600; ++i)
        {
            if (i == 100) set (p, "B3_BYPASS", 1.0f);
            if (i == 200) set (p, "B3_BYPASS", 0.0f);
            if (i == 300) set (p, "B3_MODE", 3.0f);
            if (i == 400) set (p, "B3_MODE", 1.0f);
            if (i == 500) set (p, "B3_GAIN", -12.0f);
            juce::AudioBuffer<float> b (2, 64);
            for (int n = 0; n < 64; ++n)
            {
                const float v = 0.2f * (float) std::sin (juce::MathConstants<double>::twoPi * 200.0 * (i * 64 + n) / sr);
                b.setSample (0, n, v);
                b.setSample (1, n, v);
            }
            p.processBlock (b, midi);
            for (int n = 0; n < 64; ++n) all.push_back (b.getSample (0, n));
        }
        float jump = 0;
        for (size_t i = 4800; i < all.size(); ++i) jump = juce::jmax (jump, std::abs (all[i] - all[i - 1]));
        check (jump < 0.08f, "sin saltos bruscos en bypass/modo/ganancia (max " + juce::String (jump, 4) + ")");
    }

    // Guardado y carga; un preset de la v1.0 (sin BYPASS ni INPUT) sigue cargando
    {
        Processor a, b;
        set (a, "B2_FREQ", 333.0f);
        set (a, "B5_MODE", 2.0f);
        set (a, "B6_BYPASS", 1.0f);
        juce::MemoryBlock data;
        a.getStateInformation (data);
        b.setStateInformation (data.getData(), (int) data.getSize());
        check (juce::roundToInt (b.parameters.getRawParameterValue ("B2_FREQ")->load()) == 333
               && juce::roundToInt (b.parameters.getRawParameterValue ("B5_MODE")->load()) == 2
               && b.parameters.getRawParameterValue ("B6_BYPASS")->load() > 0.5f, "guardar y cargar estado");

        auto old = a.parameters.copyState();
        for (int i = old.getNumChildren(); --i >= 0;)
        {
            const auto id = old.getChild (i).getProperty ("id").toString();
            if (id == "INPUT" || id.endsWith ("BYPASS")) old.removeChild (i, nullptr);
        }
        juce::MemoryBlock oldData;
        Processor::copyXmlToBinary (*old.createXml(), oldData);
        set (b, "INPUT", 6.0f);
        b.setStateInformation (oldData.getData(), (int) oldData.getSize());
        check (b.parameters.getRawParameterValue ("B6_BYPASS")->load() < 0.5f
               && std::abs (b.parameters.getRawParameterValue ("INPUT")->load()) < 0.01f
               && juce::roundToInt (b.parameters.getRawParameterValue ("B2_FREQ")->load()) == 333, "preset antiguo v1.0 compatible");
    }

    // Consumo de CPU
    {
        const auto measure = [sr] (bool harmonics)
        {
            Processor p;
            p.setPlayConfigDetails (2, 2, sr, 256);
            for (int b = 0; b < hq::numBands; ++b)
            {
                set (p, hq::paramID (b, "GAIN"), 6.0f);
                if (harmonics) set (p, hq::paramID (b, "MODE"), 3.0f);
            }
            p.prepareToPlay (sr, 256);
            const auto t0 = std::chrono::steady_clock::now();
            runSine (p, sr, 997, 0.3f, 256, (int) sr * 30);
            return std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 30.0 * 100.0;
        };
        std::printf ("INFO  CPU de un nucleo, 48 kHz estereo, buffer 256: solo EQ %.2f %%, 6 bandas con armonicos %.2f %%\n",
                     measure (false), measure (true));
    }

    // Interfaz: tamano, redimensionado, puntos, capturas y apertura repetida
    {
        Processor p;
        p.setPlayConfigDetails (2, 2, sr, 512);
        p.prepareToPlay (sr, 512);
        for (int i = 0; i < 100; ++i)
            std::unique_ptr<juce::AudioProcessorEditor> (p.createEditor());
        check (! p.analyzerActive.load(), "abrir y cerrar 100 veces; analizador apagado al cerrar");

        std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
        check (editor->getWidth() == 380 && editor->getHeight() == 380, "tamano inicial compacto 380 x 380");
        check (editor->isResizable(), "ventana redimensionable");

        bool inside = true;
        for (auto size : { juce::Point<int> (340, 340), { 380, 380 }, { 900, 340 }, { 340, 900 }, { 760, 760 }, { 1600, 1200 } })
        {
            editor->setSize (size.x, size.y);
            for (auto* c : editor->getChildren())
                if (c->isVisible() && dynamic_cast<juce::ResizableCornerComponent*> (c) == nullptr)
                    inside = inside && editor->getLocalBounds().contains (c->getBounds()) && ! c->getBounds().isEmpty();
        }
        check (inside, "ningun control queda fuera de la ventana en 6 tamanos");

        editor->setSize (600, 500);
        editor.reset();
        editor.reset (p.createEditor());
        check (editor->getWidth() == 600 && editor->getHeight() == 500, "recuerda el ultimo tamano");

        if (argc > 1)
        {
            const juce::File folder (juce::String::fromUTF8 (argv[1]));
            folder.createDirectory();
            set (p, "B1_GAIN", 5.0f);
            set (p, "B3_GAIN", -6.0f);
            set (p, "B3_Q", 2.0f);
            set (p, "B5_GAIN", 4.0f);
            set (p, "B5_MODE", 2.0f);
            set (p, "B5_AMOUNT", 40.0f);
            auto* e = dynamic_cast<LaPautaHarmoniEQAudioProcessorEditor*> (editor.get());
            e->selectBand (4);
            juce::MidiBuffer midi;
            juce::Random rng (3);
            float low = 0;
            auto* graph = [&]() -> hq::SpectrumGraph*
            {
                for (auto* c : e->getChildren())
                    if (auto* g = dynamic_cast<hq::SpectrumGraph*> (c)) return g;
                return nullptr;
            }();
            for (auto size : { juce::Point<int> (380, 380), { 760, 620 }, { 340, 340 } })
            {
                e->setSize (size.x, size.y);
                for (int frame = 0; frame < 8; ++frame)
                {
                    juce::AudioBuffer<float> b (2, 4096);
                    for (int n = 0; n < 4096; ++n)
                    {
                        low = 0.97f * low + 0.03f * (rng.nextFloat() - 0.5f);
                        const float v = low * 1.6f + (rng.nextFloat() - 0.5f) * 0.03f
                                      + 0.12f * (float) std::sin (juce::MathConstants<double>::twoPi * 1000.0 * n / sr);
                        b.setSample (0, n, v);
                        b.setSample (1, n, v);
                    }
                    p.analyzerActive = true;
                    p.processBlock (b, midi);
                    graph->tick();
                }
                const auto image = e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f);
                juce::File file = folder.getChildFile ("ui-" + juce::String (size.x) + "x" + juce::String (size.y) + ".png");
                file.deleteFile();
                juce::FileOutputStream stream (file);
                juce::PNGImageFormat().writeImageToStream (image, stream);
            }
        }
    }

    std::printf (failures == 0 ? "\nTODO CORRECTO\n" : "\n%d FALLOS\n", failures);
    return failures == 0 ? 0 : 1;
}
