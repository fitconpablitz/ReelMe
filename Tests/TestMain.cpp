#include "../Source/PluginProcessor.h"
#include <cmath>
#include <cstdio>

namespace
{
int failures = 0;
void check (bool ok, const juce::String& msg)
{
    std::printf ("%s %s\n", ok ? "[OK]  " : "[FAIL]", msg.toRawUTF8());
    if (! ok) ++failures;
}
void setParam (HBNReelMeAudioProcessor& p, const char* id, float v)
{
    auto* param = p.apvts.getParameter (id);
    param->setValueNotifyingHost (param->convertTo0to1 (v));
}
float getParam (HBNReelMeAudioProcessor& p, const char* id)
{
    return p.apvts.getRawParameterValue (id)->load();
}
struct Result { float peak = 0.0f; bool finite = true; };
Result render (HBNReelMeAudioProcessor& p, double seconds, float freq = 220.0f,
               float amp = 0.5f)
{
    const int block = 512;
    const int total = (int) (seconds * 48000.0);
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    Result r;
    int done = 0;
    while (done < total)
    {
        const int n = juce::jmin (block, total - done);
        buf.setSize (2, n, false, false, true);
        for (int i = 0; i < n; ++i)
        {
            const float v = amp * std::sin (2.0f * juce::MathConstants<float>::pi
                                            * freq * (float) (done + i) / 48000.0f);
            buf.setSample (0, i, v);
            buf.setSample (1, i, v * 0.9f);
        }
        p.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < n; ++i)
            {
                const float v = buf.getSample (ch, i);
                if (! std::isfinite (v)) r.finite = false;
                r.peak = juce::jmax (r.peak, std::abs (v));
            }
        done += n;
    }
    return r;
}

int runTests()
{
    {
        HBNReelMeAudioProcessor p;
        check ((int) getParam (p, "format") == 1
                   && std::abs (getParam (p, "possession") - 35.0f) < 0.01f
                   && std::abs (getParam (p, "jumpBars") - 4.0f) < 0.01f,
               "defaults: Cassette, Possession 35%, Jump Back 4 compases");
        check (p.getNumPrograms() == 6, "6 presets de fabrica");
    }

    for (int format = 0; format < 5; ++format)
    {
        HBNReelMeAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        setParam (p, "format", (float) format);
        setParam (p, "possession", 100.0f);
        setParam (p, "drive", 100.0f);
        setParam (p, "wow", 100.0f);
        setParam (p, "flutter", 100.0f);
        setParam (p, "wobble", 100.0f);
        setParam (p, "dropouts", 100.0f);
        setParam (p, "pitch", -12.0f);
        setParam (p, "echoFeedback", 95.0f);
        setParam (p, "echoMix", 80.0f);
        auto r = render (p, 1.5, 180.0f, 0.9f);
        std::printf ("       formato %d extremo: pico %.4f lag %.2fs\n",
                     format, r.peak, p.lagSeconds.load());
        check (r.finite && r.peak <= 1.0f,
               "formato " + juce::String (format) + " extremo finito y <= 0 dBFS");
    }

    {
        HBNReelMeAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        render (p, 2.0);
        const float lagBefore = p.lagSeconds.load();
        setParam (p, "transport", 2.0f); // Rewind
        render (p, 0.6);
        std::printf ("       rewind: lag %.2fs -> %.2fs, speed %.2fx\n",
                     lagBefore, p.lagSeconds.load(), p.currentSpeedUi.load());
        check (p.lagSeconds.load() > lagBefore + 1.0f,
               "rewind aleja la cabeza del borde en vivo");
    }

    {
        HBNReelMeAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        render (p, 2.0);
        setParam (p, "transport", 3.0f); // Fast Forward
        render (p, 2.0);
        std::printf ("       fast-forward: saltos %d, lag %.2fs\n",
                     p.jumpCount.load(), p.lagSeconds.load());
        check (p.jumpCount.load() > 0,
               "fast-forward salta hacia atras al alcanzar el vivo");
    }

    {
        HBNReelMeAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        render (p, 1.0);
        setParam (p, "transport", 4.0f); // Reverse
        auto r = render (p, 0.9);
        check (r.finite && p.currentSpeedUi.load() < -0.5f,
               "reverse reproduce hacia atras");
        p.returnLiveRequested.store (true);
        setParam (p, "transport", 0.0f);
        render (p, 0.25);
        check (p.lagSeconds.load() < 0.5f, "return live regresa al borde en vivo");
    }

    {
        HBNReelMeAudioProcessor p;
        setParam (p, "format", 3.0f);
        setParam (p, "possession", 87.0f);
        setParam (p, "pitch", -7.0f);
        setParam (p, "jumpBars", 8.0f);
        juce::MemoryBlock state;
        p.getStateInformation (state);
        HBNReelMeAudioProcessor q;
        q.setStateInformation (state.getData(), (int) state.getSize());
        check ((int) getParam (q, "format") == 3
                   && std::abs (getParam (q, "possession") - 87.0f) < 0.01f
                   && std::abs (getParam (q, "pitch") + 7.0f) < 0.01f
                   && std::abs (getParam (q, "jumpBars") - 8.0f) < 0.01f,
               "estado guarda/restaura formato, possession, pitch y jump back");
    }

    std::printf ("%s (%d fallos)\n",
                 failures == 0 ? "TODAS LAS PRUEBAS OK" : "HUBO FALLOS", failures);
    return failures == 0 ? 0 : 1;
}

int screenshot (const juce::String& path, float possession)
{
    HBNReelMeAudioProcessor p;
    p.prepareToPlay (48000.0, 512);
    setParam (p, "possession", possession);
    render (p, 0.5);
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    editor->setSize (1180, 700);
    auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
    juce::File out (path);
    out.getParentDirectory().createDirectory();
    juce::FileOutputStream stream (out);
    if (! stream.openedOk()) return 1;
    juce::PNGImageFormat png;
    if (! png.writeImageToStream (image, stream)) return 1;
    std::printf ("screenshot: %s (%dx%d)\n", path.toRawUTF8(),
                 image.getWidth(), image.getHeight());
    return 0;
}
} // namespace

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc >= 3 && juce::String (argv[1]) == "--screenshot")
        return screenshot (juce::String (argv[2]),
                           argc >= 4 ? juce::String (argv[3]).getFloatValue()
                                     : 35.0f);
    return runTests();
}
