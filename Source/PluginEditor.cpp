#include "PluginEditor.h"

namespace
{
const juce::Colour ink (0xff07090b), chrome (0xffe4e9ec), silver (0xff98a2a8), steel (0xff454d53);
const juce::Colour green (0xff3ee06a), amber (0xffffb347);
const std::array<juce::Colour, hq::numBands> bandColours {
    juce::Colour (0xffff6b6b), juce::Colour (0xffffa94d), juce::Colour (0xffffe066),
    juce::Colour (0xff69db7c), juce::Colour (0xff4dc4ff), juce::Colour (0xffc599ff) };

juce::Font uiFont (float height, bool bold = true)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}

juce::String hzText (double v)
{
    return v >= 1000.0 ? juce::String (v / 1000.0, v >= 10000.0 ? 1 : 2) + " k" : juce::String (juce::roundToInt (v));
}
}

namespace hq
{
ChromeLookAndFeel::ChromeLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, chrome);
    setColour (juce::Slider::textBoxBackgroundColourId, ink);
    setColour (juce::Slider::textBoxOutlineColourId, steel);
    setColour (juce::Slider::trackColourId, silver);
    setColour (juce::Slider::thumbColourId, chrome);
    setColour (juce::Slider::backgroundColourId, ink);
    setColour (juce::ComboBox::backgroundColourId, ink);
    setColour (juce::ComboBox::textColourId, amber);
    setColour (juce::ComboBox::outlineColourId, steel);
    setColour (juce::ComboBox::arrowColourId, silver);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff15191d));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, steel);
}

juce::Font ChromeLookAndFeel::getComboBoxFont (juce::ComboBox&) { return uiFont (11.0f * scale); }
juce::Font ChromeLookAndFeel::getPopupMenuFont() { return uiFont (13.0f * scale); }

void ChromeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                          float start, float end, juce::Slider& s)
{
    auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (1.0f);
    const float size = juce::jmin (area.getWidth(), area.getHeight());
    const auto centre = area.getCentre();
    const float radius = size * 0.5f;
    const float angle = start + pos * (end - start);
    const float thick = juce::jmax (2.0f, radius * 0.14f);
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);

    juce::Path track, value;
    track.addCentredArc (centre.x, centre.y, radius - thick, radius - thick, 0, start, end, true);
    value.addCentredArc (centre.x, centre.y, radius - thick, radius - thick, 0, start, angle, true);
    g.setColour (ink);
    g.strokePath (track, juce::PathStrokeType (thick));
    g.setColour (s.isEnabled() ? accent : steel);
    g.strokePath (value, juce::PathStrokeType (thick));

    const float cap = radius - thick * 2.2f;
    if (cap < 2.0f) return;
    auto knob = juce::Rectangle<float> (cap * 2, cap * 2).withCentre (centre);
    g.setGradientFill (juce::ColourGradient (chrome, knob.getX(), knob.getY(),
                                             juce::Colour (0xff20262a), knob.getRight(), knob.getBottom(), false));
    g.fillEllipse (knob);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a4146), centre.x, knob.getY(),
                                             juce::Colour (0xff101316), centre.x, knob.getBottom(), false));
    g.fillEllipse (knob.reduced (cap * 0.18f));
    g.setColour (chrome);
    g.drawLine ({ centre.getPointOnCircumference (cap * 0.25f, angle),
                  centre.getPointOnCircumference (cap * 0.85f, angle) }, juce::jmax (1.5f, cap * 0.13f));
}

void ChromeLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                              bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    auto top = on ? juce::Colour (0xffd5dbdf) : juce::Colour (0xff353c42);
    auto bottom = on ? juce::Colour (0xff6d767d) : juce::Colour (0xff101316);
    if (over || down) { top = top.brighter (0.15f); bottom = bottom.brighter (0.15f); }
    g.setGradientFill (juce::ColourGradient (top, 0, r.getY(), bottom, 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (steel);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
}

void ChromeLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (uiFont (10.5f * scale));
    g.setColour (b.findColour (b.getToggleState() ? juce::TextButton::textColourOnId
                                                  : juce::TextButton::textColourOffId));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, false);
}

//==============================================================================
SpectrumGraph::SpectrumGraph (LaPautaHarmoniEQAudioProcessor& p) : processor (p)
{
    setOpaque (true);
}

float SpectrumGraph::xFor (double hz) const { return plot.getX() + plot.getWidth() * (float) (std::log (hz / 20.0) / std::log (1000.0)); }
double SpectrumGraph::hzFor (float x) const { return 20.0 * std::pow (1000.0, juce::jlimit (0.0f, 1.0f, (x - plot.getX()) / plot.getWidth())); }
float SpectrumGraph::yFor (double db) const { return plot.getCentreY() - (float) db / maxDb * plot.getHeight() * 0.5f; }

juce::RangedAudioParameter* SpectrumGraph::param (int band, const char* suffix) const
{
    return processor.parameters.getParameter (paramID (band, suffix));
}

juce::Point<float> SpectrumGraph::pointFor (int band) const
{
    const auto& p = processor.bandParams[(size_t) band];
    return { xFor (p.freq->load()), yFor (p.gain->load()) };
}

void SpectrumGraph::resized()
{
    plot = getLocalBounds().toFloat().withTrimmedLeft (24.0f * uiScale).withTrimmedRight (7.0f)
               .withTrimmedTop (7.0f).withTrimmedBottom (13.0f * uiScale);
    levels.assign ((size_t) juce::jlimit (32, 400, (int) plot.getWidth() / 2), 0.0f);
    spectrumVisible = false;
    rebuildBackground();
}

void SpectrumGraph::rebuildBackground()
{
    if (getWidth() <= 0 || getHeight() <= 0 || plot.isEmpty()) return;
    const float density = juce::jlimit (1.0f, 3.0f, (float) juce::Component::getApproximateScaleFactorForComponent (this));
    background = juce::Image (juce::Image::RGB, juce::roundToInt ((float) getWidth() * density),
                              juce::roundToInt ((float) getHeight() * density), true);
    juce::Graphics g (background);
    g.addTransform (juce::AffineTransform::scale (density));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff171c20), 0, 0, ink, 0, (float) getHeight(), false));
    g.fillAll();
    g.setFont (uiFont (8.5f * uiScale, false));

    for (int db = -18; db <= 18; db += 6)
    {
        const float y = yFor (db);
        g.setColour (chrome.withAlpha (db == 0 ? 0.28f : 0.10f));
        g.drawHorizontalLine (juce::roundToInt (y), plot.getX(), plot.getRight());
        g.setColour (silver);
        g.drawText ((db > 0 ? "+" : "") + juce::String (db), 1, juce::roundToInt (y - 6 * uiScale),
                    juce::roundToInt (plot.getX()) - 4, juce::roundToInt (12 * uiScale), juce::Justification::centredRight, false);
    }
    for (int f : { 20, 30, 40, 50, 60, 70, 80, 90, 100, 200, 300, 400, 500, 600, 700, 800, 900,
                   1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000, 20000 })
    {
        const bool major = f == 20 || f == 50 || f == 100 || f == 200 || f == 500 || f == 1000
                        || f == 2000 || f == 5000 || f == 10000 || f == 20000;
        const float x = xFor (f);
        g.setColour (chrome.withAlpha (major ? 0.14f : 0.05f));
        g.drawVerticalLine (juce::roundToInt (x), plot.getY(), plot.getBottom());
        if (! major) continue;
        const int width = juce::roundToInt (24 * uiScale);
        const int left = juce::jlimit (0, getWidth() - width, juce::roundToInt (x) - width / 2);
        g.setColour (silver);
        g.drawText (f >= 1000 ? juce::String (f / 1000) + "k" : juce::String (f), left,
                    juce::roundToInt (plot.getBottom()) + 1, width, juce::roundToInt (11 * uiScale),
                    juce::Justification::centred, false);
    }
}

bool SpectrumGraph::updateSpectrum()
{
    const auto written = processor.analyzerFifo.written.load (std::memory_order_acquire);
    const bool fresh = written != lastWritten;
    lastWritten = written;
    if (! fresh && ! spectrumVisible) return false;

    bool audible = false;
    if (fresh)
    {
        processor.analyzerFifo.copyLatest (fftData.data(), fftSize);
        float peak = 0.0f;
        for (int i = 0; i < fftSize; ++i) peak = juce::jmax (peak, std::abs (fftData[(size_t) i]));
        audible = peak > 6.0e-5f; // con silencio no se calcula la FFT
    }
    if (audible)
    {
        window.multiplyWithWindowingTable (fftData.data(), (size_t) fftSize);
        std::fill (fftData.begin() + fftSize, fftData.end(), 0.0f);
        fft.performFrequencyOnlyForwardTransform (fftData.data(), true);
    }

    const double sr = processor.getSampleRate() > 0 ? processor.getSampleRate() : 44100.0;
    const double binsPerHz = fftSize / sr;
    const int columns = (int) levels.size();
    bool anything = false;

    for (int c = 0; c < columns; ++c)
    {
        float target = 0.0f;
        if (audible)
        {
            const double lo = 20.0 * std::pow (1000.0, (double) c / columns) * binsPerHz;
            const double hi = 20.0 * std::pow (1000.0, (double) (c + 1) / columns) * binsPerHz;
            float mag = 0.0f;
            if (hi - lo < 1.0) // graves: interpolar entre bins
            {
                const double mid = juce::jmin (0.5 * (lo + hi), fftSize / 2 - 2.0);
                const int i = (int) mid;
                const float t = (float) (mid - i);
                mag = fftData[(size_t) i] * (1.0f - t) + fftData[(size_t) i + 1] * t;
            }
            else
                for (int i = (int) lo; i <= juce::jmin ((int) hi, fftSize / 2 - 1); ++i)
                    mag = juce::jmax (mag, fftData[(size_t) i]);

            // 4/N compensa la ventana Hann: un seno a 0 dBFS marca 0 dB
            const float db = juce::Decibels::gainToDecibels (mag * 4.0f / fftSize, floorDb);
            target = juce::jlimit (0.0f, 1.0f, 1.0f - db / floorDb);
        }
        auto& level = levels[(size_t) c];
        level = target > level ? level + (target - level) * 0.7f : juce::jmax (target, level - 0.045f);
        anything = anything || level > 0.001f;
    }

    const bool repaintNeeded = anything || spectrumVisible;
    spectrumVisible = anything;
    return repaintNeeded;
}

double SpectrumGraph::parameterHash() const
{
    double h = processor.getSampleRate();
    for (const auto& p : processor.bandParams)
        for (auto* v : { p.freq, p.gain, p.q, p.mode, p.amount, p.mix, p.bypass })
            h = h * 1.000731 + v->load();
    return h;
}

void SpectrumGraph::tick()
{
    const bool spectrumChanged = updateSpectrum();
    const double hash = parameterHash();
    if (spectrumChanged || hash != lastHash) repaint();
    lastHash = hash;
}

void SpectrumGraph::paint (juce::Graphics& g)
{
    g.drawImage (background, getLocalBounds().toFloat());

    if (spectrumVisible && levels.size() > 1)
    {
        juce::Path area;
        area.preallocateSpace ((int) levels.size() * 3 + 12);
        area.startNewSubPath (plot.getX(), plot.getBottom());
        for (size_t c = 0; c < levels.size(); ++c)
            area.lineTo (plot.getX() + plot.getWidth() * ((float) c + 0.5f) / (float) levels.size(),
                         plot.getBottom() - levels[c] * plot.getHeight());
        area.lineTo (plot.getRight(), plot.getBottom());
        area.closeSubPath();
        g.setGradientFill (juce::ColourGradient (green.withAlpha (0.75f), 0, plot.getY(),
                                                 juce::Colour (0xff0b5a2a).withAlpha (0.45f), 0, plot.getBottom(), false));
        g.fillPath (area);
    }

    // Curva: respuesta real de los mismos filtros que procesan el audio.
    // Linea ambar: suma del realce de los modos armonicos a nivel bajo.
    const double sr = processor.getSampleRate() > 0 ? processor.getSampleRate() : 44100.0;
    struct Active { Coeffs peak, bandPass; double extra; };
    std::array<Active, numBands> active;
    int count = 0;
    bool anyHarmonic = false;
    for (const auto& p : processor.bandParams)
    {
        if (p.bypass->load() > 0.5f) continue;
        const int m = juce::roundToInt (p.mode->load());
        const float drive = driveFor (m, p.amount->load() * 0.01f);
        const double extra = m == 0 ? 0.0 : (drive / std::tanh (drive) - 1.0) * p.mix->load() * 0.01;
        anyHarmonic = anyHarmonic || extra > 0.001;
        active[(size_t) count++] = { Coeffs::peak (sr, p.freq->load(), p.q->load(), p.gain->load()),
                                     Coeffs::bandPass (sr, p.freq->load(), p.q->load()), extra };
    }

    juce::Path eq, harmonic;
    const int steps = juce::jmax (2, (int) plot.getWidth() / 2);
    for (int i = 0; i <= steps; ++i)
    {
        const float x = plot.getX() + plot.getWidth() * (float) i / (float) steps;
        const double hz = juce::jmin (hzFor (x), sr * 0.499);
        const auto z1 = std::polar (1.0, -juce::MathConstants<double>::twoPi * hz / sr);
        std::complex<double> linear (1.0), total (1.0);
        for (int b = 0; b < count; ++b)
        {
            const auto h = active[(size_t) b].peak.response (z1);
            linear *= h;
            total *= active[(size_t) b].extra > 0.0
                       ? h + active[(size_t) b].extra * active[(size_t) b].bandPass.response (z1) : h;
        }
        const float y1 = yFor (juce::Decibels::gainToDecibels (std::abs (linear), -60.0));
        const float y2 = yFor (juce::Decibels::gainToDecibels (std::abs (total), -60.0));
        if (i == 0) { eq.startNewSubPath (x, y1); harmonic.startNewSubPath (x, y2); }
        else        { eq.lineTo (x, y1);          harmonic.lineTo (x, y2); }
    }
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (plot.toNearestInt().expanded (0, 2));
        if (anyHarmonic)
        {
            g.setColour (amber.withAlpha (0.8f));
            g.strokePath (harmonic, juce::PathStrokeType (1.2f));
        }
        g.setColour (juce::Colours::white);
        g.strokePath (eq, juce::PathStrokeType (1.8f * juce::jmin (1.4f, uiScale)));
    }

    const float r = 7.0f * uiScale;
    g.setFont (uiFont (9.0f * uiScale));
    for (int b = 0; b < numBands; ++b)
    {
        const auto c = pointFor (b);
        const auto dot = juce::Rectangle<float> (r * 2, r * 2).withCentre (c);
        const bool off = processor.bandParams[(size_t) b].bypass->load() > 0.5f;
        const auto colour = off ? steel : bandColours[(size_t) b];
        g.setColour (ink.withAlpha (0.85f));
        g.fillEllipse (dot);
        g.setColour (colour);
        g.drawEllipse (dot, 1.6f);
        if (b == selected)
        {
            g.setColour (juce::Colours::white);
            g.drawEllipse (dot.expanded (2.5f), 1.2f);
        }
        g.setColour (off ? silver : chrome);
        g.drawText (juce::String (b + 1), dot, juce::Justification::centred, false);
    }
}

int SpectrumGraph::bandAt (juce::Point<float> pos) const
{
    const float reach = 11.0f * uiScale;
    if (pointFor (selected).getDistanceFrom (pos) <= reach) return selected;
    int best = -1;
    float bestDistance = reach;
    for (int b = 0; b < numBands; ++b)
    {
        const float d = pointFor (b).getDistanceFrom (pos);
        if (d <= bestDistance) { best = b; bestDistance = d; }
    }
    return best;
}

void SpectrumGraph::setParam (const juce::String& id, float value)
{
    auto* p = processor.parameters.getParameter (id);
    p->setValueNotifyingHost (p->convertTo0to1 (value));
}

void SpectrumGraph::mouseDown (const juce::MouseEvent& e)
{
    const int band = bandAt (e.position);
    if (band < 0) return;
    if (onBandSelected) onBandSelected (band);
    if (e.mods.isPopupMenu()) // clic derecho: bypass de la banda
    {
        auto* p = param (band, "BYPASS");
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
        p->endChangeGesture();
    }
    else
    {
        dragging = band;
        param (band, "FREQ")->beginChangeGesture();
        param (band, "GAIN")->beginChangeGesture();
    }
    tick();
}

void SpectrumGraph::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0) return;
    setParam (paramID (dragging, "FREQ"), (float) hzFor (e.position.x));
    setParam (paramID (dragging, "GAIN"), juce::jlimit (-maxDb, maxDb,
              (plot.getCentreY() - e.position.y) / (plot.getHeight() * 0.5f) * maxDb));
    repaint();
}

void SpectrumGraph::mouseUp (const juce::MouseEvent&)
{
    if (dragging < 0) return;
    param (dragging, "FREQ")->endChangeGesture();
    param (dragging, "GAIN")->endChangeGesture();
    dragging = -1;
}

void SpectrumGraph::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int band = bandAt (e.position);
    if (band < 0) return;
    auto* p = param (band, "GAIN");
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->getDefaultValue());
    p->endChangeGesture();
    tick();
}

void SpectrumGraph::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    int band = bandAt (e.position);
    if (band < 0) band = selected;
    auto* p = param (band, "Q");
    const float q = p->convertFrom0to1 (p->getValue()) * std::pow (2.0f, juce::jlimit (-0.5f, 0.5f, w.deltaY));
    p->beginChangeGesture();
    setParam (paramID (band, "Q"), juce::jlimit (0.2f, 8.0f, q));
    p->endChangeGesture();
    tick();
}

//==============================================================================
void LevelMeter::push (float peak)
{
    const float db = juce::Decibels::gainToDecibels (peak, -60.0f);
    const float next = juce::jlimit (-60.0f, 6.0f, juce::jmax (db, level - 2.0f));
    if (std::abs (next - level) > 0.1f) { level = next; repaint(); }
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    g.setFont (uiFont (8.0f * uiScale));
    g.setColour (chrome);
    g.drawText (name, r.removeFromBottom (juce::roundToInt (12 * uiScale)), juce::Justification::centred, false);
    auto bar = r.toFloat().reduced (juce::jmax (2.0f, (float) r.getWidth() * 0.22f), 1.0f);
    g.setColour (ink);
    g.fillRect (bar);
    const float fill = (level + 60.0f) / 66.0f * bar.getHeight();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff5050), 0, bar.getY(),
                                             juce::Colour (0xff1f9d4a), 0, bar.getBottom(), false));
    g.fillRect (bar.withTop (bar.getBottom() - fill));
    g.setColour (chrome.withAlpha (0.45f)); // marca de 0 dB
    g.drawHorizontalLine (juce::roundToInt (bar.getBottom() - 60.0f / 66.0f * bar.getHeight()), bar.getX(), bar.getRight());
    g.setColour (steel);
    g.drawRect (bar, 1.0f);
}
} // namespace hq

//==============================================================================
LaPautaHarmoniEQAudioProcessorEditor::LaPautaHarmoniEQAudioProcessorEditor (LaPautaHarmoniEQAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), graph (p)
{
    setLookAndFeel (&look);
    setOpaque (true);
    addAndMakeVisible (graph);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    graph.onBandSelected = [this] (int b) { selectBand (b); };

    for (int i = 0; i < hq::numBands; ++i)
    {
        auto& t = tabs[(size_t) i];
        t.setButtonText (juce::String (i + 1));
        t.setColour (juce::TextButton::textColourOffId, bandColours[(size_t) i]);
        t.setColour (juce::TextButton::textColourOnId, ink);
        t.onClick = [this, i] { selectBand (i); };
        addAndMakeVisible (t);
    }

    bypass.setClickingTogglesState (true);
    bypass.setColour (juce::TextButton::textColourOffId, silver);
    bypass.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff8a0f0f));
    addAndMakeVisible (bypass);
    mode.addItemList ({ "OFF", "HARMONIC", "EXCITER", "SATURATION" }, 1);
    addAndMakeVisible (mode);

    const char* names[] = { "FREQ", "GAIN", "Q", "AMOUNT", "MIX" };
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        knobs[i].setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knobs[i].setColour (juce::Slider::rotarySliderFillColourId, i < 3 ? chrome : amber);
        addAndMakeVisible (knobs[i]);
        knobLabels[i].setText (names[i], juce::dontSendNotification);
        knobLabels[i].setJustificationType (juce::Justification::centred);
        knobLabels[i].setColour (juce::Label::textColourId, i < 3 ? silver : amber);
        knobLabels[i].setBorderSize ({});
        addAndMakeVisible (knobLabels[i]);
    }

    for (auto* s : { &input, &output })
    {
        s->setSliderStyle (juce::Slider::LinearHorizontal);
        addAndMakeVisible (*s);
    }
    inputLabel.setText ("IN", juce::dontSendNotification);
    outputLabel.setText ("OUT", juce::dontSendNotification);
    for (auto* l : { &inputLabel, &outputLabel })
    {
        l->setColour (juce::Label::textColourId, silver);
        l->setBorderSize ({});
        addAndMakeVisible (*l);
    }
    inputAttachment = std::make_unique<SliderAttachment> (processor.parameters, "INPUT", input);
    outputAttachment = std::make_unique<SliderAttachment> (processor.parameters, "OUTPUT", output);
    selectBand (0);

    // Tamano compacto por defecto; el proyecto recuerda el ultimo usado.
    const int w = processor.parameters.state.getProperty ("uiWidth", compactSize);
    const int h = processor.parameters.state.getProperty ("uiHeight", compactSize);
    setResizable (true, true);
    setResizeLimits (340, 340, 1600, 1200);
    ready = true;
    setSize (juce::jlimit (340, 1600, w), juce::jlimit (340, 1200, h));

    processor.analyzerActive = true;
    startTimerHz (15);
}

LaPautaHarmoniEQAudioProcessorEditor::~LaPautaHarmoniEQAudioProcessorEditor()
{
    stopTimer();
    processor.analyzerActive = false;
    setLookAndFeel (nullptr);
}

void LaPautaHarmoniEQAudioProcessorEditor::selectBand (int band)
{
    selected = band;
    for (auto& a : knobAttachments) a.reset();
    modeAttachment.reset();
    bypassAttachment.reset();

    const char* suffixes[] = { "FREQ", "GAIN", "Q", "AMOUNT", "MIX" };
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        knobAttachments[i] = std::make_unique<SliderAttachment> (processor.parameters, hq::paramID (band, suffixes[i]), knobs[i]);
        auto* param = processor.parameters.getParameter (hq::paramID (band, suffixes[i]));
        knobs[i].setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    }
    // El formato va despues de crear el attachment, que instala el suyo
    knobs[0].textFromValueFunction = [] (double v) { return hzText (v) + (v >= 1000.0 ? "Hz" : " Hz"); };
    knobs[1].textFromValueFunction = [] (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; };
    knobs[2].textFromValueFunction = [] (double v) { return juce::String (v, 2); };
    for (size_t i : { (size_t) 3, (size_t) 4 })
        knobs[i].textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v)) + " %"; };
    for (auto& k : knobs) k.updateText();

    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.parameters, hq::paramID (band, "MODE"), mode);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.parameters, hq::paramID (band, "BYPASS"), bypass);

    for (int i = 0; i < hq::numBands; ++i)
        tabs[(size_t) i].setToggleState (i == band, juce::dontSendNotification);
    graph.setSelected (band);
}

void LaPautaHarmoniEQAudioProcessorEditor::parentHierarchyChanged()
{
    useSoftwareRenderer();
}

void LaPautaHarmoniEQAudioProcessorEditor::useSoftwareRenderer()
{
   #if JUCE_WINDOWS
    // JUCE 8 usa Direct2D (GPU) por defecto; el motor 0 es el de software.
    if (auto* peer = getPeer())
        if (peer->getCurrentRenderingEngine() != 0)
            peer->setCurrentRenderingEngine (0);
   #endif
}

void LaPautaHarmoniEQAudioProcessorEditor::timerCallback()
{
    auto* peer = getPeer();
    const bool visible = isShowing() && peer != nullptr && ! peer->isMinimised();
    processor.analyzerActive = visible;
    if (! visible) return;

    useSoftwareRenderer();
    graph.tick();
    inMeter.push (processor.inputPeak.exchange (0.0f));
    outMeter.push (processor.outputPeak.exchange (0.0f));
}

void LaPautaHarmoniEQAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto all = getLocalBounds().toFloat();
    // Cromado plateado que se oscurece hasta negro
    juce::ColourGradient shell (juce::Colour (0xffd9dfe3), 0, 0, ink, 0, all.getBottom(), false);
    shell.addColour (0.07, juce::Colour (0xff8b949a));
    shell.addColour (0.16, juce::Colour (0xff343b41));
    shell.addColour (0.55, juce::Colour (0xff15191d));
    g.setGradientFill (shell);
    g.fillAll();
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.drawRect (all.reduced (0.5f), 1.0f);
    g.setColour (ink.withAlpha (0.8f));
    g.drawRect (all.reduced (2.0f), 1.0f);

    auto header = headerArea;
    g.setFont (uiFont (15.0f * uiScale));
    g.setColour (ink);
    g.drawText ("LA PAUTA", header, juce::Justification::centredLeft, false);
    g.setFont (uiFont (11.0f * uiScale));
    g.drawText ("HARMONIEQ", header, juce::Justification::centredRight, false);

    const auto groupBox = [&g, this] (juce::Rectangle<int> r, juce::Colour accent, const char* title)
    {
        if (r.isEmpty()) return;
        const auto f = r.toFloat().reduced (0.5f);
        g.setColour (ink.withAlpha (0.45f));
        g.fillRoundedRectangle (f, 4.0f);
        g.setColour (accent.withAlpha (0.35f));
        g.drawRoundedRectangle (f, 4.0f, 1.0f);
        g.setColour (accent);
        g.setFont (uiFont (8.0f * uiScale));
        g.drawText (title, r.reduced (juce::roundToInt (5 * uiScale), 2).removeFromTop (juce::roundToInt (10 * uiScale)),
                    juce::Justification::centredLeft, false);
    };
    groupBox (eqArea, silver, "ECUALIZADOR");
    groupBox (harmonicArea, amber, "ARMONICOS");
}

void LaPautaHarmoniEQAudioProcessorEditor::resized()
{
    if (! ready) return;

    uiScale = juce::jlimit (0.9f, 2.0f, (float) juce::jmin (getWidth(), getHeight()) / (float) compactSize);
    look.scale = uiScale;
    const auto px = [this] (float v) { return juce::roundToInt (v * uiScale); };

    auto area = getLocalBounds().reduced (px (7), px (4));
    headerArea = area.removeFromTop (px (20)).reduced (px (3), 0);

    // De abajo hacia arriba: el analizador se queda con todo el espacio libre
    auto footer = area.removeFromBottom (px (20));
    footer.removeFromRight (px (12)); // tirador para redimensionar
    auto inArea = footer.removeFromLeft (footer.getWidth() / 2);
    inputLabel.setBounds (inArea.removeFromLeft (px (16)));
    input.setBounds (inArea);
    footer.removeFromLeft (px (6));
    outputLabel.setBounds (footer.removeFromLeft (px (26)));
    output.setBounds (footer);
    area.removeFromBottom (px (4));

    auto controls = area.removeFromBottom (px (108));
    area.removeFromBottom (px (4));
    auto tabRow = area.removeFromBottom (px (19));
    area.removeFromBottom (px (4));

    inMeter.uiScale = outMeter.uiScale = uiScale;
    inMeter.setBounds (area.removeFromLeft (px (18)));
    outMeter.setBounds (area.removeFromRight (px (18)));
    graph.setUiScale (uiScale);
    graph.setBounds (area.reduced (px (2), 0));

    for (int i = 0; i < hq::numBands; ++i)
    {
        const int w = tabRow.getWidth() / (hq::numBands - i);
        tabs[(size_t) i].setBounds (tabRow.removeFromLeft (w).reduced (px (1.5f), 0));
    }

    eqArea = controls.removeFromLeft (controls.getWidth() * 3 / 5);
    controls.removeFromLeft (px (4));
    harmonicArea = controls;

    auto eq = eqArea.reduced (px (3), px (2));
    auto harm = harmonicArea.reduced (px (3), px (2));
    auto eqTop = eq.removeFromTop (px (19));
    eqTop.removeFromLeft (px (80));
    bypass.setBounds (eqTop.removeFromRight (juce::jmin (px (64), eqTop.getWidth())));
    auto harmTop = harm.removeFromTop (px (19));
    harmTop.removeFromLeft (px (58));
    mode.setBounds (harmTop);

    const auto place = [this, px] (size_t i, juce::Rectangle<int> cell)
    {
        knobLabels[i].setFont (uiFont (9.0f * uiScale));
        knobLabels[i].setBounds (cell.removeFromTop (px (13)));
        knobs[i].setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jmin (cell.getWidth(), px (62)), px (15));
        knobs[i].setBounds (cell);
    };
    eq.removeFromTop (px (2));
    harm.removeFromTop (px (2));
    const int eqCell = eq.getWidth() / 3;
    for (size_t i = 0; i < 3; ++i) place (i, eq.removeFromLeft (eqCell));
    place (3, harm.removeFromLeft (harm.getWidth() / 2));
    place (4, harm);

    for (auto* s : { &input, &output })
        s->setTextBoxStyle (juce::Slider::TextBoxRight, false, px (38), px (15));
    for (auto* l : { &inputLabel, &outputLabel })
        l->setFont (uiFont (9.0f * uiScale));

    processor.parameters.state.setProperty ("uiWidth", getWidth(), nullptr);
    processor.parameters.state.setProperty ("uiHeight", getHeight(), nullptr);
    repaint();
}
