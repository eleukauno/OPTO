#pragma once
#include "Processor.h"
#if JucePlugin_Build_Standalone
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif

// =====================================================================================
//  HUSTLE AUDIO TO MIDI — marfil antiguo, bordo profundo y rojo; pantallas oscuras con brillo rojo
// =====================================================================================
namespace a2mui
{
    const juce::Colour ivory { 0xfff3eee6 }, ivory2 { 0xffe7e0d4 }, ink { 0xff1d1414 }, dim { 0xff6e6260 },
                       red { 0xffd61f26 }, redHi { 0xffff3a3a }, burgundy { 0xff6e0d13 }, deep { 0xff1c0607 };

    inline void panel (juce::Graphics& g, juce::Rectangle<float> r, float rad = 14)
    {
        for (int i = 6; i >= 1; --i) { g.setColour (juce::Colour (0xff5a3a30).withAlpha (0.03f)); g.fillRoundedRectangle (r.translated (0, 3).expanded ((float) i), rad + i); }
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffbf8f3), r.getX(), r.getY(), juce::Colour (0xfff0ebe2), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setColour (juce::Colours::white); g.drawRoundedRectangle (r.reduced (0.6f), rad, 1.2f);
        g.setColour (juce::Colour (0x1a3a1a10)); g.drawRoundedRectangle (r.expanded (0.5f), rad, 0.8f);
    }
    inline void title (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t)
    {
        g.setColour (ink); g.setFont (zfc::serif (25.0f, true, 0.02f)); g.drawText (t, r, juce::Justification::centredLeft);
    }
    inline void darkScreen (juce::Graphics& g, juce::Rectangle<float> r, float rad = 12)
    {
        for (int i = 4; i >= 1; --i) { g.setColour (juce::Colours::black.withAlpha (0.05f)); g.fillRoundedRectangle (r.translated (0, 2).expanded ((float) i), rad + i); }
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3d0a0d), r.getCentreX(), r.getY(), deep, r.getCentreX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setColour (juce::Colour (0x55ff5050)); g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
    }
    inline void button (juce::Graphics& g, juce::Rectangle<float> r, bool hover, bool down, bool on, float rad = 10)
    {
        g.setColour (juce::Colour (0x18000000)); g.fillRoundedRectangle (r.translated (0, down ? 0.5f : 2.0f), rad);
        if (on) g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe8312f), r.getX(), r.getY(), juce::Colour (0xff8c0e14), r.getX(), r.getBottom(), false));
        else g.setGradientFill (juce::ColourGradient (hover ? juce::Colours::white : juce::Colour (0xfffbf9f5), r.getX(), r.getY(), juce::Colour (0xffe6dfd3), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setColour (on ? juce::Colour (0x55ffffff) : juce::Colours::white); g.drawRoundedRectangle (r.reduced (0.6f), rad, 1.0f);
        g.setColour (juce::Colour (0x22000000)); g.drawRoundedRectangle (r, rad, 0.8f);
        if (on) for (int k = 3; k >= 1; --k) { g.setColour (red.withAlpha (0.07f)); g.drawRoundedRectangle (r.expanded ((float) k * 2), rad + k * 2, 3.0f); }
    }
    inline void micIcon (juce::Graphics& g, juce::Rectangle<float> r, float th = 1.8f)
    {
        auto c = r.getCentre(); const float w = r.getWidth();
        g.drawRoundedRectangle (c.x - w * 0.16f, r.getY(), w * 0.32f, r.getHeight() * 0.58f, w * 0.16f, th);
        juce::Path p; p.addCentredArc (c.x, r.getY() + r.getHeight() * 0.38f, w * 0.3f, r.getHeight() * 0.3f, 0, juce::MathConstants<float>::halfPi, juce::MathConstants<float>::pi * 1.5f, true);
        g.strokePath (p, juce::PathStrokeType (th));
        g.drawLine (c.x, r.getY() + r.getHeight() * 0.7f, c.x, r.getBottom(), th);
        g.drawLine (c.x - w * 0.18f, r.getBottom(), c.x + w * 0.18f, r.getBottom(), th);
    }
    inline void toolIcon (juce::Graphics& g, int t, juce::Rectangle<float> r, float th = 2.0f)
    {
        auto c = r.getCentre(); const float s = r.getWidth() * 0.42f;
        juce::PathStrokeType st (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        switch (t)
        {
            case 0: { juce::Path p; p.startNewSubPath (c.x - s * 0.5f, c.y - s); p.lineTo (c.x - s * 0.5f, c.y + s * 0.7f); p.lineTo (c.x - s * 0.1f, c.y + s * 0.3f); p.lineTo (c.x + s * 0.25f, c.y + s); p.lineTo (c.x + s * 0.45f, c.y + s * 0.85f); p.lineTo (c.x + s * 0.1f, c.y + s * 0.15f); p.lineTo (c.x + s * 0.65f, c.y + s * 0.15f); p.closeSubPath(); g.fillPath (p); break; }
            case 1: { juce::Path p; p.startNewSubPath (c.x - s * 0.8f, c.y + s * 0.8f); p.lineTo (c.x - s * 0.55f, c.y + s * 0.1f); p.lineTo (c.x + s * 0.5f, c.y - s * 0.95f); p.lineTo (c.x + s * 0.95f, c.y - s * 0.5f); p.lineTo (c.x - s * 0.1f, c.y + s * 0.55f); p.closeSubPath(); g.strokePath (p, st); break; }
            case 2: { juce::Path p; p.addRoundedRectangle (c.x - s * 0.9f, c.y - s * 0.35f, s * 1.8f, s * 0.75f, 3); p.applyTransform (juce::AffineTransform::rotation (-0.7f, c.x, c.y)); g.strokePath (p, st); g.drawLine (c.x - s * 0.9f, c.y + s, c.x + s * 0.6f, c.y + s, th); break; }
            case 3: { const float dl[] = { 4, 3 }; juce::Path p; p.addRectangle (c.x - s, c.y - s * 0.8f, s * 2, s * 1.6f); juce::Path d; juce::PathStrokeType (th).createDashedStroke (d, p, dl, 2); g.fillPath (d); break; }
            case 4: { g.drawEllipse (c.x - s * 0.9f, c.y + s * 0.25f, s * 0.6f, s * 0.6f, th); g.drawEllipse (c.x + s * 0.3f, c.y + s * 0.25f, s * 0.6f, s * 0.6f, th);
                      g.drawLine (c.x - s * 0.45f, c.y + s * 0.3f, c.x + s * 0.6f, c.y - s, th); g.drawLine (c.x + s * 0.45f, c.y + s * 0.3f, c.x - s * 0.6f, c.y - s, th); break; }
            default: break;
        }
    }
}

// ---------------------------------------------------------------- pantalla de onda (sincronizada con el piano roll)
class A2MWave : public juce::Component
{
public:
    A2MWave (AudioToMidiProcessor& p, hk::PianoRoll& r) : proc (p), roll (r) {}
    std::function<void()> onFit;
    std::function<void (double, double)> onSelectRegion;
    double selA = -1, selB = -1;   // segundos

    float xOfSec (double s) const { return roll.xOf (proc.secToBeats (s)) - (float) getX() + (float) roll.getX(); }
    double secOfX (float x) const { return proc.beatsToSec (roll.beatOf (x + (float) getX() - (float) roll.getX())); }
    juce::Rectangle<float> fitRect() const { return { 16, 12, 26, 22 }; }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        a2mui::darkScreen (g, r);
        auto plot = r.reduced (14, 34).withTrimmedBottom (-20);
        const float cy = plot.getCentreY(), hh = plot.getHeight() * 0.48f;
        const int len = proc.recLen.load();
        const double fs = proc.sampleRate();
        // seleccion
        if (selA >= 0 && selB > selA)
        {
            const float x0 = xOfSec (selA), x1 = xOfSec (selB);
            g.setColour (juce::Colour (0x22ffffff)); g.fillRect (juce::Rectangle<float> (x0, plot.getY(), x1 - x0, plot.getHeight()).getIntersection (r));
        }
        // eventos detectados (marcas finas)
        g.setColour (juce::Colour (0x30ff6060));
        for (auto& n : proc.notes) { const float x = xOfSec (proc.beatsToSec (n.start)); if (x > plot.getX() && x < plot.getRight()) g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom()); }
        // onda
        if (len > 0)
        {
            juce::Path wave;
            const int w = (int) plot.getWidth();
            std::vector<float> pk ((size_t) w, 0.0f);
            for (int px = 0; px < w; ++px)
            {
                const double t0 = secOfX (plot.getX() + (float) px), t1 = secOfX (plot.getX() + (float) px + 1);
                int b0 = (int) (t0 * fs / AudioToMidiProcessor::ovBlock), b1 = (int) (t1 * fs / AudioToMidiProcessor::ovBlock);
                b0 = juce::jmax (0, b0); b1 = juce::jmin (len / AudioToMidiProcessor::ovBlock, juce::jmax (b0, b1));
                float m = 0; for (int b = b0; b <= b1 && b < (int) proc.overview.size(); ++b) m = juce::jmax (m, proc.overview[(size_t) b]);
                if (t0 * fs > len) m = 0;
                pk[(size_t) px] = std::pow (juce::jmin (1.0f, m * 1.1f), 0.8f);
            }
            for (int k = 2; k >= 0; --k)
            {
                const float a = k == 0 ? 1.0f : 0.12f;
                g.setColour ((k == 0 ? juce::Colour (0xfffff0f0) : a2mui::redHi).withAlpha (a));
                for (int px = 0; px < w; ++px) { const float h = pk[(size_t) px] * hh; if (h > 0.4f) g.drawVerticalLine ((int) plot.getX() + px, cy - h - k * 2, cy + h + k * 2); }
            }
            g.setColour (juce::Colour (0x40ffffff)); g.drawHorizontalLine ((int) cy, plot.getX(), plot.getRight());
        }
        else
        {
            g.setColour (juce::Colours::white.withAlpha (0.45f)); g.setFont (zfc::serif (21.0f, false));
            g.drawText ("Grabá (RECORD) la pista o el micrófono, o abrí un archivo de audio", r, juce::Justification::centred);
        }
        // cursor
        if (len > 0)
        {
            const double t = proc.playPos.load() / fs;
            const float x = proc.recording.load() ? xOfSec (len / fs) : xOfSec (t);
            if (x > plot.getX() - 1 && x < plot.getRight() + 1)
            {
                g.setColour (juce::Colours::white); g.drawLine (x, plot.getY() - 6, x, plot.getBottom(), 1.6f);
                juce::Path tri; tri.addTriangle (x - 8, plot.getY() - 18, x + 8, plot.getY() - 18, x, plot.getY() - 4);
                g.setColour (a2mui::redHi); g.fillPath (tri); g.setColour (juce::Colours::white); g.strokePath (tri, juce::PathStrokeType (1.4f));
            }
        }
        // textos
        g.setColour (juce::Colours::white.withAlpha (0.85f)); g.setFont (zfc::font (19.0f, true));
        auto fmt = [] (double s) { const int m = (int) (s / 60); return juce::String (m) + ":" + juce::String ((int) s % 60).paddedLeft ('0', 2); };
        g.drawText (fmt (proc.playPos.load() / fs) + " / " + fmt (len / fs), r.reduced (18, 10).withHeight (24), juce::Justification::centredRight);
        g.setColour (juce::Colours::white.withAlpha (0.8f));
        // icono de encuadre
        auto f = fitRect(); juce::Path br;
        for (int k = 0; k < 4; ++k)
        {
            const float sx = (k % 2) ? f.getRight() : f.getX(), sy = (k / 2) ? f.getBottom() : f.getY(), dx = (k % 2) ? -7.0f : 7.0f, dy = (k / 2) ? -7.0f : 7.0f;
            br.startNewSubPath (sx + dx, sy); br.lineTo (sx, sy); br.lineTo (sx, sy + dy);
        }
        g.strokePath (br, juce::PathStrokeType (1.8f));
        g.fillEllipse (f.getCentreX() - 2, f.getCentreY() - 2, 4, 4);
        if (proc.recording.load())
        {
            const bool blink = (juce::Time::getMillisecondCounter() / 450) % 2 == 0;
            g.setColour (a2mui::redHi.withAlpha (blink ? 1.0f : 0.4f)); g.fillEllipse (56, 16, 13, 13);
            g.setColour (juce::Colours::white); g.setFont (zfc::font (17.0f, true, 0.1f));
            g.drawText ("REC  " + fmt (len / fs) + (proc.on ("realtime") ? "   transcribiendo en tiempo real" : ""), juce::Rectangle<float> (76, 10, 520, 26), juce::Justification::centredLeft);
        }
        else if (proc.progress.load() >= 0)
        {
            g.setColour (juce::Colours::white); g.setFont (zfc::font (17.0f, true, 0.1f));
            g.drawText ("ANALIZANDO...", juce::Rectangle<float> (56, 10, 300, 26), juce::Justification::centredLeft);
            auto bar = juce::Rectangle<float> (200, 20, 220, 6);
            g.setColour (juce::Colour (0x33ffffff)); g.fillRoundedRectangle (bar, 3);
            g.setColour (a2mui::redHi); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * juce::jlimit (0.05f, 1.0f, proc.progress.load() + 0.2f * (float) std::fmod (juce::Time::getMillisecondCounter() / 900.0, 1.0))), 3);
        }
        else if (! proc.notes.empty())
        {
            g.setColour (juce::Colours::white.withAlpha (0.65f)); g.setFont (zfc::font (16.0f, false));
            juce::String info = juce::String ((int) proc.notes.size()) + " notas   " + juce::String (proc.bpm(), 0) + " bpm";
            if (proc.vibratoCount > 0) info << "   vibrato en " << proc.vibratoCount;
            if (proc.slideCount > 0) info << "   slides " << proc.slideCount;
            g.drawText (info, juce::Rectangle<float> (56, 10, 600, 26), juce::Justification::centredLeft);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (fitRect().contains (e.position)) { if (onFit) onFit(); return; }
        dragStartSec = juce::jmax (0.0, secOfX (e.position.x));
        selA = selB = -1;
        const int pos = (int) (dragStartSec * proc.sampleRate());
        proc.playPos = juce::jlimit (0, proc.recLen.load(), pos);
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.getDistanceFromDragStart() < 4) return;
        const double t = juce::jmax (0.0, secOfX (e.position.x));
        selA = juce::jmin (t, dragStartSec); selB = juce::jmax (t, dragStartSec);
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { if (selB > selA && onSelectRegion) onSelectRegion (selA, selB); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { roll.mouseWheelMove (e.getEventRelativeTo (&roll), w); }

private:
    AudioToMidiProcessor& proc;
    hk::PianoRoll& roll;
    double dragStartSec = 0;
};

// ---------------------------------------------------------------- fila de acordes detectados
class A2MChordRow : public juce::Component
{
public:
    A2MChordRow (AudioToMidiProcessor& p, hk::PianoRoll& r) : proc (p), roll (r) {}
    int selected = -1;
    std::function<void (int)> onPick;
    juce::Rectangle<float> rectOf (int i) const
    {
        auto& c = proc.chords[(size_t) i];
        const float x0 = roll.xOf (proc.secToBeats (c.t0)) - (float) getX() + (float) roll.getX();
        const float x1 = roll.xOf (proc.secToBeats (c.t1)) - (float) getX() + (float) roll.getX();
        return { x0 + 2, 2, juce::jmax (8.0f, x1 - x0 - 4), (float) getHeight() - 4 };
    }
    void paint (juce::Graphics& g) override
    {
        g.reduceClipRegion (getLocalBounds());
        if (proc.chords.empty())
        {
            g.setColour (a2mui::dim.withAlpha (0.7f)); g.setFont (zfc::serif (17.0f, false));
            g.drawText (proc.on ("chordDetect") ? "los acordes detectados aparecen aca" : "deteccion de acordes apagada", getLocalBounds(), juce::Justification::centred);
            return;
        }
        for (int i = 0; i < (int) proc.chords.size(); ++i)
        {
            auto r = rectOf (i); if (r.getRight() < 0 || r.getX() > getWidth()) continue;
            const bool sel = i == selected;
            g.setGradientFill (juce::ColourGradient (sel ? juce::Colour (0xffff4040) : juce::Colour (0xffd8262c), r.getX(), r.getY(), sel ? juce::Colour (0xffa50f16) : a2mui::burgundy, r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 6);
            g.setColour (juce::Colours::white.withAlpha (sel ? 0.9f : 0.3f)); g.drawRoundedRectangle (r.reduced (0.5f), 6, sel ? 1.8f : 1.0f);
            g.setColour (juce::Colours::white); g.setFont (zfc::font (r.getHeight() * 0.62f, true));
            g.drawFittedText (proc.chords[(size_t) i].name, r.toNearestInt(), juce::Justification::centred, 1, 0.6f);
        }
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < (int) proc.chords.size(); ++i) if (rectOf (i).contains (e.position)) { selected = i; repaint(); if (onPick) onPick (i); return; }
    }
private:
    AudioToMidiProcessor& proc;
    hk::PianoRoll& roll;
};

// ---------------------------------------------------------------- medidor de entrada
class A2MMeter : public juce::Component
{
public:
    explicit A2MMeter (AudioToMidiProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colours::white); g.fillRoundedRectangle (r, 8);
        g.setColour (juce::Colour (0x22000000)); g.drawRoundedRectangle (r.reduced (0.5f), 8, 1.0f);
        const float db = juce::Decibels::gainToDecibels (proc.inLevel.load(), -60.0f);
        const int segs = 14; const float lit = juce::jmap (db, -54.0f, 0.0f, 0.0f, (float) segs);
        auto in = r.reduced (10, 9);
        const float w = in.getWidth() / segs;
        for (int i = 0; i < segs; ++i)
        {
            auto s = juce::Rectangle<float> (in.getX() + i * w + 1.5f, in.getY(), w - 3, in.getHeight());
            const bool on = i < lit;
            g.setColour (on ? (i >= segs - 2 ? juce::Colour (0xffff2020) : a2mui::red) : juce::Colour (0xffd9d1c6));
            g.fillRoundedRectangle (s, 2.5f);
        }
        if (proc.clipHold.load() > 0) { g.setColour (juce::Colour (0xffff2020)); g.setFont (zfc::font (13.0f, true)); g.drawText ("CLIP", r.withTrimmedLeft (r.getWidth() - 44).withHeight (12).translated (0, -13), juce::Justification::centredRight); }
    }
private:
    AudioToMidiProcessor& proc;
};

// ---------------------------------------------------------------- editor
class AudioToMidiEditor : public hk::ScaledEditor, private juce::Timer
{
public:
    explicit AudioToMidiEditor (AudioToMidiProcessor& p)
        : hk::ScaledEditor (p), proc (p), look (pal), wave (p, roll), chordRow (p, roll), meter (p)
    {
        pal.text = a2mui::ink; pal.dim = a2mui::dim; pal.accent = a2mui::red; pal.accentText = juce::Colours::white; pal.pointer = a2mui::red;
        pal.knobStyle = 1; pal.lightUI = true;
        pal.font = [] (float h, bool b) { return zfc::font (h, b); };
        pal.labelFont = [] (float h, bool b) { return zfc::font (h, b); };
        look.refresh();
        setLookAndFeel (&look);
        auto& st = proc.apvts;

        // ---- header
        addBtn (recB, [this] { if (proc.recording) proc.stopAll(); else { proc.startRecording(); fitView(); } }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        {
            const bool on = proc.recording.load();
            a2mui::button (g, r, h, d, true, 12);
            if (! on) { g.setColour (juce::Colours::black.withAlpha (0.1f)); g.fillRoundedRectangle (r, 12); }
            const bool blink = on && (juce::Time::getMillisecondCounter() / 450) % 2 == 0;
            g.setColour (juce::Colours::white.withAlpha (blink ? 0.45f : 1.0f)); g.fillEllipse (r.getX() + 30, r.getCentreY() - 8, 16, 16);
            g.setColour (juce::Colours::white); g.setFont (zfc::font (24.0f, true, 0.06f)); g.drawText (on ? "STOP REC" : "RECORD", r.withTrimmedLeft (40), juce::Justification::centred);
        });
        addBtn (anaB, [this] { proc.requestAnalysis(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        {
            a2mui::button (g, r, h, d, false, 12); g.setColour (a2mui::ink);
            hk::icon::waveMark (g, juce::Rectangle<float> (r.getX() + 28, r.getCentreY() - 11, 26, 22), 2.2f);
            g.setFont (zfc::font (24.0f, true, 0.06f)); g.drawText ("ANALYZE", r.withTrimmedLeft (52), juce::Justification::centred);
            if (proc.progress.load() >= 0) { g.setColour (a2mui::red.withAlpha (0.25f)); g.fillRoundedRectangle (r, 12); }
        });
        addBtn (playB, [this] { proc.togglePlay(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        {
            const bool on = proc.playing.load();
            a2mui::button (g, r, h, d, false, 12); g.setColour (on ? a2mui::red : a2mui::ink);
            if (on) { g.fillRect (r.getX() + 26, r.getCentreY() - 10, 6.0f, 20.0f); g.fillRect (r.getX() + 37, r.getCentreY() - 10, 6.0f, 20.0f); }
            else hk::icon::play (g, juce::Rectangle<float> (r.getX() + 26, r.getCentreY() - 11, 20, 22));
            g.setColour (a2mui::ink); g.setFont (zfc::font (24.0f, true, 0.06f)); g.drawText (on ? "PAUSE" : "PLAY", r.withTrimmedLeft (44), juce::Justification::centred);
        });
        addBtn (stopB, [this] { proc.stopAll(); proc.playPos = 0; }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d) { a2mui::button (g, r, h, d, false, 12); g.setColour (a2mui::ink); hk::icon::stop (g, r.withSizeKeepingCentre (22, 22)); });
        addBtn (undoB, [this] { proc.undo(); content.repaint(); }, iconDraw ([] (juce::Graphics& g, juce::Rectangle<float> r) { hk::icon::undo (g, r, false, 2.4f); }));
        addBtn (redoB, [this] { proc.redo(); content.repaint(); }, iconDraw ([] (juce::Graphics& g, juce::Rectangle<float> r) { hk::icon::undo (g, r, true, 2.4f); }));
        addBtn (openB, [this] { openFile(); }, iconDraw ([] (juce::Graphics& g, juce::Rectangle<float> r) { hk::icon::folder (g, r, 2.2f); }));
        openB.setTooltip ("Abrir un archivo de audio (WAV / AIFF / FLAC / OGG / MP3 segun el sistema) para transcribirlo");
        addBtn (saveB, [this] { auto d = proc.saveSession(); d.revealToUser(); }, iconDraw ([] (juce::Graphics& g, juce::Rectangle<float> r) { hk::icon::save (g, r, 2.2f); }));
        saveB.setTooltip ("Guardar la sesion: audio grabado (WAV) + transcripcion (MIDI)");
        addBtn (gearB, [this] { settingsMenu(); }, iconDraw ([] (juce::Graphics& g, juce::Rectangle<float> r) { hk::icon::gear (g, r, 2.2f); }));
        addBtn (powerB, [this] { proc.setParam ("power", proc.on ("power") ? 0.0f : 1.0f); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool, bool)
        {
            const bool o = proc.on ("power"); auto c = r.reduced (4);
            for (int k = 4; k >= 1; --k) { g.setColour (a2mui::red.withAlpha (o ? 0.1f : 0.0f)); g.fillEllipse (c.expanded ((float) k * 2.5f)); }
            g.setGradientFill (juce::ColourGradient (o ? juce::Colour (0xffff4a44) : juce::Colour (0xffd9d1c6), c.getX(), c.getY(), o ? juce::Colour (0xff9c0f15) : juce::Colour (0xffa8a097), c.getX(), c.getBottom(), false));
            g.fillEllipse (c); g.setColour (juce::Colours::white); hk::icon::power (g, c.reduced (c.getWidth() * 0.27f), 2.6f);
        });

        // ---- entrada
        addBtn (srcB, [this] { inputMenu(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        {
            a2mui::button (g, r, h, d, false, 8); g.setColour (a2mui::ink);
            a2mui::micIcon (g, juce::Rectangle<float> (r.getX() + 14, r.getCentreY() - 12, 18, 24));
            g.setFont (zfc::font (18.0f, true)); g.drawFittedText (inputName(), r.withTrimmedLeft (42).withTrimmedRight (30).toNearestInt(), juce::Justification::centredLeft, 1);
            juce::Path a; const float cx = r.getRight() - 18, cy = r.getCentreY(); a.startNewSubPath (cx - 6, cy - 3); a.lineTo (cx, cy + 3); a.lineTo (cx + 6, cy - 3); g.strokePath (a, juce::PathStrokeType (2.0f));
        });
        content.addAndMakeVisible (meter);
        gain = std::make_unique<hk::Knob> (st, "inGain", pal, "Gain"); content.addAndMakeVisible (*gain);
        monitor = std::make_unique<hk::Switch> (st, "monitor", pal); content.addAndMakeVisible (*monitor);

        // ---- modo
        for (int i = 0; i < 2; ++i)
        {
            auto* b = modeBtns.add (new hk::Btn());
            b->onClick = [this, i] { proc.setParam ("mode", (float) i); };
            b->draw = [this, i] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
            {
                const bool on = proc.idx ("mode") == i;
                a2mui::button (g, r, h, d, on, 10);
                g.setColour (on ? juce::Colours::white : a2mui::ink);
                auto ic = juce::Rectangle<float> (r.getX() + 26, r.getCentreY() - 12, 24, 24);
                if (i == 0) { juce::Path p; p.startNewSubPath (ic.getX() + 16, ic.getY() + 19); p.lineTo (ic.getX() + 16, ic.getY() + 2); p.lineTo (ic.getRight() + 2, ic.getY() + 6); g.strokePath (p, juce::PathStrokeType (2.2f)); g.fillEllipse (ic.getX() + 6, ic.getY() + 15, 11, 9); }
                else for (int k = 0; k < 3; ++k) { juce::Path p; const float y = ic.getY() + 6 + k * 6.0f; p.startNewSubPath (ic.getX(), y); p.lineTo (ic.getCentreX(), y - 5); p.lineTo (ic.getRight(), y); p.lineTo (ic.getCentreX(), y + 5); p.closeSubPath(); g.strokePath (p, juce::PathStrokeType (1.8f)); }
                g.setFont (zfc::font (22.0f, true)); g.drawText (i == 0 ? "Nota Individual" : "Acordes", r.withTrimmedLeft (68), juce::Justification::centredLeft);
            };
            content.addAndMakeVisible (b);
        }
        // ---- transcripcion
        for (auto id : { "realtime", "scaleCorr", "chordDetect" }) { auto* s = switches.add (new hk::Switch (st, id, pal)); content.addAndMakeVisible (s); }
        // ---- sensibilidad
        const char* sk[] = { "pitchSens", "chordSens", "noiseRej", "onsetSens", "minNote", "smooth" };
        const char* sl[] = { "Pitch", "Chords", "Noise", "Onset", "Min Note", "Smooth" };
        for (int i = 0; i < 6; ++i) { auto* k = sens.add (new hk::Knob (st, sk[i], pal, sl[i])); k->labelH = 16; content.addAndMakeVisible (k); }

        // ---- centro
        content.addAndMakeVisible (wave);
        wave.onFit = [this] { fitView(); };
        wave.onSelectRegion = [this] (double a, double b) { for (auto& n : proc.notes) { const double s = proc.beatsToSec (n.start); n.sel = s >= a && s < b; } roll.repaint(); };
        content.addAndMakeVisible (chordRow);
        chordRow.onPick = [this] (int i) { chordIdx = i; selectChordNotes (i); content.repaint(); };
        roll.notes = &proc.notes;
        roll.col.bg = juce::Colour (0xff1a0507); roll.col.rowDark = juce::Colour (0xff200709); roll.col.rowLight = juce::Colour (0xff2b0a0d);
        roll.col.grid = juce::Colour (0x18ffffff); roll.col.beat = juce::Colour (0x30ffffff); roll.col.bar = juce::Colour (0x70ffffff);
        roll.col.note = juce::Colour (0xffff3434); roll.col.noteSel = juce::Colour (0xfffff4ec); roll.col.noteEdge = juce::Colour (0xffffc4c4);
        roll.col.keyW = juce::Colour (0xfff6f1ea); roll.col.keyB = juce::Colour (0xff150405); roll.col.text = juce::Colours::white; roll.col.velBg = juce::Colour (0xff140405);
        roll.col.playhead = juce::Colours::white; roll.col.marquee = juce::Colour (0xffffb0b0);
        roll.velH = 52;
        roll.beforeEdit = [this] { proc.pushHistory(); };
        roll.afterEdit = [this] { proc.commitManualEdit(); };
        roll.onUndo = [this] { proc.undo(); content.repaint(); };
        roll.onRedo = [this] { proc.redo(); content.repaint(); };
        content.addAndMakeVisible (roll);
        for (int i = 0; i < 5; ++i)
        {
            auto* b = toolBtns.add (new hk::Btn());
            static const char* tips[] = { "Seleccionar / mover / estirar (doble clic agrega o borra)", "Lapiz: dibujar notas", "Goma: borrar notas", "Seleccion por area", "Tijera: cortar una nota" };
            b->setTooltip (tips[i]);
            b->onClick = [this, i] { roll.tool = (hk::PianoRoll::Tool) i; for (auto* t : toolBtns) t->repaint(); };
            b->draw = [this, i] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
            {
                const bool on = (int) roll.tool == i;
                a2mui::button (g, r.reduced (2), h, d, on, 8);
                g.setColour (on ? juce::Colours::white : a2mui::ink); a2mui::toolIcon (g, i, r.withSizeKeepingCentre (26, 26), 2.0f);
            };
            content.addAndMakeVisible (b);
        }
        quant = std::make_unique<hk::Combo> (st, "quant"); content.addAndMakeVisible (*quant);
        const char* ek[] = { "swing", "humanize", "velocity" }; const char* el[] = { "Swing", "Humanize", "Velocidad" };
        for (int i = 0; i < 3; ++i) { auto* k = editKnobs.add (new hk::Knob (st, ek[i], pal, el[i])); k->labelH = 16; content.addAndMakeVisible (k); }

        // ---- escala
        for (int i = 0; i < 3; ++i)
        {
            auto* b = scaleBtns.add (new hk::Btn());
            b->onClick = [this, i] { proc.setParam ("scaleMode", (float) i); };
            b->draw = [this, i] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
            {
                const bool on = proc.idx ("scaleMode") == i;
                a2mui::button (g, r, h, d, on, 10);
                g.setColour (on ? juce::Colours::white : a2mui::ink);
                auto ic = juce::Rectangle<float> (r.getCentreX() - 12, r.getY() + 12, 24, 24);
                if (i == 0) { g.drawEllipse (ic.reduced (3), 2.0f); g.drawLine (ic.getX() + 2, ic.getBottom() - 2, ic.getRight() - 2, ic.getY() + 2, 2.0f); }
                else if (i == 1) { juce::Path p; p.startNewSubPath (ic.getX() + 8, ic.getBottom() - 5); p.lineTo (ic.getX() + 8, ic.getY() + 3); p.lineTo (ic.getRight() - 2, ic.getY()); p.lineTo (ic.getRight() - 2, ic.getBottom() - 8); g.strokePath (p, juce::PathStrokeType (2.0f)); g.fillEllipse (ic.getX() + 1, ic.getBottom() - 9, 9, 7); g.fillEllipse (ic.getRight() - 9, ic.getBottom() - 12, 9, 7); }
                else { g.drawEllipse (ic.reduced (7), 2.0f); juce::Path p; for (int k = 0; k < 4; ++k) { const float sx = (k % 2) ? ic.getRight() : ic.getX(), sy = (k / 2) ? ic.getBottom() : ic.getY(), dx = (k % 2) ? -6.0f : 6.0f, dy = (k / 2) ? -6.0f : 6.0f; p.startNewSubPath (sx + dx, sy); p.lineTo (sx, sy); p.lineTo (sx, sy + dy); } g.strokePath (p, juce::PathStrokeType (2.0f)); }
                g.setFont (zfc::font (20.0f, true)); g.drawText (juce::StringArray { "Libre", "Escala", "Auto" }[i], r.withTrimmedTop (r.getHeight() * 0.55f), juce::Justification::centred);
            };
            content.addAndMakeVisible (b);
        }
        keyBox = std::make_unique<hk::Combo> (st, "key"); content.addAndMakeVisible (*keyBox);
        scaleBox = std::make_unique<hk::Combo> (st, "scale"); content.addAndMakeVisible (*scaleBox);
        corr = std::make_unique<hk::HSlider> (st, "correction", pal); corr->labelW = 0; corr->valueW = 64; content.addAndMakeVisible (*corr);

        // ---- analisis
        addBtn (prevC, [this] { stepChord (-1); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { g.setColour (a2mui::ink.withAlpha (h ? 1.0f : 0.7f)); hk::icon::chevron (g, r, false, 2.6f); });
        addBtn (nextC, [this] { stepChord (1); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool) { g.setColour (a2mui::ink.withAlpha (h ? 1.0f : 0.7f)); hk::icon::chevron (g, r, true, 2.6f); });
        addBtn (acceptB, [this] { acceptKey(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        {
            const bool ok = proc.keyRes.key >= 0;
            a2mui::button (g, r, h, d, ok && proc.idx ("scaleMode") == 2, 8);
            g.setColour (ok && proc.idx ("scaleMode") == 2 ? juce::Colours::white : a2mui::ink.withAlpha (ok ? 1.0f : 0.4f));
            g.setFont (zfc::font (18.0f, true)); g.drawText ("Aceptar tonalidad", r, juce::Justification::centred);
        });
        acceptB.setTooltip ("Usar la tonalidad detectada (pasa a modo Escala con esa tonalidad; despues la podes cambiar)");

        // ---- abajo
        dragB.makeFile = [this] { return proc.writeMidiFile (hasSelection()); };
        dragB.onClick = [this] { auto f = proc.writeMidiFile (hasSelection()); if (f.existsAsFile()) f.revealToUser(); };
        dragB.setTooltip ("Arrastralo al playlist / piano roll del DAW o a un instrumento. Si hay notas elegidas, arrastra solo esas");
        dragB.draw = [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        {
            for (int k = 4; k >= 1; --k) { g.setColour (a2mui::red.withAlpha (0.06f)); g.fillRoundedRectangle (r.expanded ((float) k * 2), 14.0f + k); }
            g.setGradientFill (juce::ColourGradient (h ? juce::Colour (0xffff4040) : juce::Colour (0xffe12a2c), r.getX(), r.getY(), d ? juce::Colour (0xff6e0b10) : juce::Colour (0xff8e0e14), r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 14);
            g.setColour (juce::Colours::white.withAlpha (0.55f)); g.drawRoundedRectangle (r.reduced (1), 14, 1.4f);
            g.setColour (juce::Colours::white);
            hk::icon::grip (g, juce::Rectangle<float> (r.getX() + 40, r.getCentreY() - 14, 18, 28));
            g.setFont (zfc::font (30.0f, true, 0.05f)); g.drawText (hasSelection() ? "ARRASTRAR SELECCION" : "ARRASTRAR MIDI", r.withTrimmedLeft (60).withTrimmedBottom (26), juce::Justification::centred);
            g.setFont (zfc::font (19.0f, false)); g.drawText ("Arrastra a tu DAW o instrumento", r.withTrimmedLeft (60).withTrimmedTop (38), juce::Justification::centred);
        };
        content.addAndMakeVisible (dragB);
        addBtn (expB, [this] { exportMidi(); }, [] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        { a2mui::button (g, r, h, d, false, 12); g.setColour (a2mui::ink); hk::icon::download (g, juce::Rectangle<float> (r.getX() + 44, r.getCentreY() - 13, 26, 26), 2.4f);
          g.setFont (zfc::font (24.0f, true)); g.drawText ("Exportar MIDI", r.withTrimmedLeft (64), juce::Justification::centred); });
        addBtn (copyB, [this] { copyMidi(); }, [this] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d)
        { a2mui::button (g, r, h, d, false, 12); g.setColour (a2mui::ink); hk::icon::copy (g, juce::Rectangle<float> (r.getX() + 50, r.getCentreY() - 13, 26, 26), 2.2f);
          g.setFont (zfc::font (24.0f, true)); g.drawText (copied > 0 ? "Copiado" : "Copiar MIDI", r.withTrimmedLeft (70), juce::Justification::centred); });
        copyB.setTooltip ("Guarda el .mid y copia su ruta + la lista de notas al portapapeles (los DAW no aceptan pegar MIDI desde otro programa: para eso usa ARRASTRAR)");

        for (auto id : { "mode", "scaleMode", "key", "scale", "correction", "scaleCorr", "chordDetect", "pitchSens", "chordSens", "noiseRej", "onsetSens", "minNote", "smooth", "gate", "quant", "swing", "humanize", "velocity", "power", "realtime" })
            proc.apvts.addParameterListener (id, &relay);
        relay.fn = [this] (const juce::String& id) { onParam (id); };
        tooltip = std::make_unique<juce::TooltipWindow> (this, 700);

       #if JucePlugin_Build_Standalone
        if (auto* h = juce::StandalonePluginHolder::getInstance())
        {
            // en la app standalone el microfono tiene que llegar al plugin; el monitoreo se apaga para no acoplar
            if ((bool) h->getMuteInputValue().getValue()) { h->getMuteInputValue().setValue (false); proc.setParam ("monitor", 0.0f); }
        }
       #endif
        proc.pullResults();
        fitView();
        finishSetup();
        startTimerHz (30);
    }

    ~AudioToMidiEditor() override
    {
        for (auto id : { "mode", "scaleMode", "key", "scale", "correction", "scaleCorr", "chordDetect", "pitchSens", "chordSens", "noiseRej", "onsetSens", "minNote", "smooth", "gate", "quant", "swing", "humanize", "velocity", "power", "realtime" })
            proc.apvts.removeParameterListener (id, &relay);
        setLookAndFeel (nullptr);
    }

    void paintContent (juce::Graphics& g) override
    {
        const float W = (float) hk::ScaledEditor::W, H = (float) hk::ScaledEditor::H;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffece6dc), 0, 0, juce::Colour (0xfff5f1ea), W * 0.5f, H, false)); g.fillAll();
        // textura de papel muy suave
        juce::Random rnd (5);
        for (int i = 0; i < 900; ++i) { g.setColour (juce::Colour (0xff8a6a50).withAlpha (0.025f * rnd.nextFloat())); g.fillRect (rnd.nextFloat() * W, rnd.nextFloat() * H, 1.5f, 1.5f); }

        // header: placa bordo
        {
            juce::Path plate; plate.startNewSubPath (0, 0); plate.lineTo (505, 0); plate.lineTo (458, 102); plate.lineTo (0, 102); plate.closeSubPath();
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb3161d), 0, 0, juce::Colour (0xff4a070b), 300, 102, false)); g.fillPath (plate);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.18f), 0, 0, juce::Colours::white.withAlpha (0.0f), 0, 52, false)); g.fillPath (plate);
            g.setColour (juce::Colours::white.withAlpha (0.3f)); g.strokePath (plate, juce::PathStrokeType (1.0f));
            for (int k = 3; k >= 1; --k) { g.setColour (juce::Colour (0xffff6060).withAlpha (0.12f)); hk::icon::waveMark (g, { 34, 26, 76, 50 }, 2.6f + k * 2.0f); }
            g.setColour (juce::Colours::white); hk::icon::waveMark (g, { 34, 26, 76, 50 }, 2.6f);
            g.setFont (zfc::serif (27.0f, true, 0.06f)); g.drawText (juce::String (juce::CharPointer_UTF8 ("HUSTLE\xc2\xae")), juce::Rectangle<float> (136, 8, 300, 30), juce::Justification::centredLeft);
            g.setFont (zfc::serif (46.0f, true, 0.01f)); g.drawText ("AUDIO TO MIDI", juce::Rectangle<float> (134, 30, 330, 46), juce::Justification::centredLeft);
            g.setColour (juce::Colours::white.withAlpha (0.85f)); g.setFont (zfc::font (16.0f, true, 0.16f));
            g.drawText ("REAL-TIME AUDIO TRANSCRIPTION", juce::Rectangle<float> (136, 74, 330, 20), juce::Justification::centredLeft);
        }
        // grupos de botones del header
        auto group = [&] (juce::Rectangle<float> r) { g.setColour (juce::Colour (0x10000000)); g.fillRoundedRectangle (r.expanded (4), 14); };
        group ({ (float) undoB.getX(), (float) undoB.getY(), (float) (redoB.getRight() - undoB.getX()), (float) undoB.getHeight() });

        // izquierda
        a2mui::panel (g, inPanel.toFloat()); a2mui::title (g, inPanel.toFloat().reduced (20, 10).withHeight (34), "INPUT");
        g.setColour (a2mui::ink); g.setFont (zfc::font (17.0f, false));
        g.drawText ("Monitor", juce::Rectangle<float> (28, (float) monitor->getY(), 80, (float) monitor->getHeight()), juce::Justification::centredLeft);
        g.setColour (a2mui::dim); g.setFont (zfc::font (15.0f, false));
        g.drawText (proc.recording.load() ? "Grabando" : (proc.inLevel.load() > 0.003f ? "Senal presente" : "Sin senal"), juce::Rectangle<float> ((float) inPanel.getX() + 20, (float) meter.getBottom() + 2, 180, 20), juce::Justification::centredLeft);
        a2mui::panel (g, modePanel.toFloat()); a2mui::title (g, modePanel.toFloat().reduced (20, 10).withHeight (34), "MODE");
        a2mui::panel (g, trPanel.toFloat()); a2mui::title (g, trPanel.toFloat().reduced (20, 10).withHeight (34), "TRANSCRIPTION");
        g.setColour (a2mui::ink); g.setFont (zfc::font (19.0f, false));
        const char* tl[] = { "Tiempo Real", "Correccion de Escala", "Deteccion de Acordes" };
        for (int i = 0; i < 3; ++i) g.drawText (tl[i], juce::Rectangle<float> ((float) trPanel.getX() + 22, (float) switches[i]->getY(), 220, (float) switches[i]->getHeight()), juce::Justification::centredLeft);
        a2mui::panel (g, sensPanel.toFloat()); a2mui::title (g, sensPanel.toFloat().reduced (20, 10).withHeight (34), "SENSIBILIDAD");

        // centro
        a2mui::panel (g, toolPanel.toFloat());
        g.setColour (a2mui::ink); g.setFont (zfc::font (19.0f, true));
        g.drawText ("Cuantizar", juce::Rectangle<float> ((float) quant->getX() - 92, (float) quant->getY(), 88, (float) quant->getHeight()), juce::Justification::centredRight);
        // borde del roll
        g.setColour (juce::Colour (0x55ff5050)); g.drawRoundedRectangle (roll.getBounds().toFloat().expanded (1.5f), 6, 1.2f);

        // derecha
        a2mui::panel (g, scalePanel.toFloat()); a2mui::title (g, scalePanel.toFloat().reduced (20, 10).withHeight (34), "ESCALA Y TONALIDAD");
        g.setColour (a2mui::ink); g.setFont (zfc::font (18.0f, false));
        g.drawText ("Tonalidad", juce::Rectangle<float> ((float) scalePanel.getX() + 20, (float) keyBox->getY(), 110, (float) keyBox->getHeight()), juce::Justification::centredLeft);
        g.drawText ("Escala", juce::Rectangle<float> ((float) scalePanel.getX() + 20, (float) scaleBox->getY(), 110, (float) scaleBox->getHeight()), juce::Justification::centredLeft);
        g.drawText ("Correccion de Escala", corr->getBounds().toFloat().translated (0, -26).withHeight (22), juce::Justification::centredLeft);
        g.setColour (a2mui::dim); g.setFont (zfc::font (15.0f, false));
        juce::String cs;
        if (proc.idx ("scaleMode") == 0) cs = "Libre: se conserva la interpretacion original";
        else if (! proc.on ("scaleCorr")) cs = "Correccion apagada (TRANSCRIPTION)";
        else if (proc.manualEdits) cs = "Notas editadas a mano: la correccion no las toca";
        else cs = juce::String (proc.correctedCount) + " notas corregidas de " + juce::String ((int) proc.detected.size());
        if (proc.idx ("scaleMode") == 2) cs = (proc.keyRes.key >= 0 ? "Auto: " + hk::noteName (proc.keyRes.key, proc.flats()) + " " + hk::scaleNames()[proc.keyRes.scale] + "  |  " : juce::String ("Auto: sin datos  |  ")) + cs;
        g.drawFittedText (cs, juce::Rectangle<int> (scalePanel.getX() + 20, corr->getBottom() + 4, scalePanel.getWidth() - 40, 22), juce::Justification::centredLeft, 1);

        a2mui::panel (g, anPanel.toFloat()); a2mui::title (g, anPanel.toFloat().reduced (20, 10).withHeight (34), juce::String (juce::CharPointer_UTF8 ("AN\xc3\x81LISIS")));
        auto cb = chordBox.toFloat();
        a2mui::button (g, cb, false, false, false, 12);
        const bool has = juce::isPositiveAndBelow (chordIdx, (int) proc.chords.size());
        g.setColour (a2mui::ink); g.setFont (zfc::serif (40.0f, true));
        g.drawFittedText (has ? proc.chords[(size_t) chordIdx].name : juce::String ("--"), cb.withTrimmedBottom (26).reduced (44, 0).toNearestInt(), juce::Justification::centred, 1);
        g.setColour (a2mui::dim); g.setFont (zfc::font (17.0f, false));
        g.drawText (has ? "(Detectado  " + juce::String (chordIdx + 1) + "/" + juce::String ((int) proc.chords.size()) + ")" : juce::String ("(sin acordes)"), cb.withTrimmedTop (cb.getHeight() - 32), juce::Justification::centred);
        g.setColour (a2mui::ink); g.setFont (zfc::font (18.0f, false));
        g.drawText ("Confianza", juce::Rectangle<float> (cb.getX(), cb.getBottom() + 12, 140, 22), juce::Justification::centredLeft);
        const float conf = has ? proc.chords[(size_t) chordIdx].conf : 0.0f;
        bar (g, juce::Rectangle<float> (cb.getX(), cb.getBottom() + 40, cb.getWidth() - 56, 8), conf);
        g.setFont (zfc::font (19.0f, true)); g.drawText (juce::String ((int) std::round (conf * 100)) + "%", juce::Rectangle<float> (cb.getRight() - 52, cb.getBottom() + 30, 52, 26), juce::Justification::centredRight);
        // tonalidad estimada
        const auto& kr = proc.keyRes;
        auto rowY = cb.getBottom() + 66;
        g.setColour (a2mui::ink); g.setFont (zfc::font (18.0f, false));
        g.drawText ("Tonalidad Estimada", juce::Rectangle<float> (cb.getX(), rowY, 160, 34), juce::Justification::centredLeft);
        g.drawText ("Escala Estimada", juce::Rectangle<float> (cb.getX(), rowY + 44, 160, 34), juce::Justification::centredLeft);
        const bool fl = kr.key >= 0 ? hk::keyUsesFlats (kr.key, kr.scale) : true;
        pill (g, juce::Rectangle<float> (cb.getRight() - 112, rowY, 112, 34), kr.key >= 0 ? hk::noteName (kr.key, fl) + (kr.scale == 0 ? " Mayor" : (kr.scale == 1 ? " Menor" : "")) : juce::String ("--"));
        static const char* esN[] = { "Mayor", "Menor Natural", "Menor Armonica", "Menor Melodica", "Dorica", "Frigia", "Lidia", "Mixolidia", "Locria" };
        pill (g, juce::Rectangle<float> (cb.getRight() - 134, rowY + 44, 134, 34), kr.key >= 0 ? juce::String (esN[kr.scale]) : juce::String ("--"));
        g.setColour (a2mui::dim); g.setFont (zfc::font (15.0f, false));
        if (kr.key >= 0)
        {
            juce::String alt = "Confianza " + juce::String ((int) std::round (kr.conf * 100)) + "%   Otras: ";
            for (auto& [k, s, v] : kr.alts) alt << hk::noteName (k, hk::keyUsesFlats (k, s)) << " " << juce::String (esN[s]).upToFirstOccurrenceOf (" ", false, false) << "  ";
            g.drawFittedText (alt, juce::Rectangle<int> ((int) cb.getX(), (int) rowY + 84, (int) cb.getWidth(), 20), juce::Justification::centredLeft, 1);
            if (! proc.chords.empty()) g.drawFittedText ("Acordes compatibles con la escala: " + juce::String ((int) std::round (kr.compat * 100)) + "%", juce::Rectangle<int> ((int) cb.getX(), (int) rowY + 104, (int) cb.getWidth(), 20), juce::Justification::centredLeft, 1);
        }

        // abajo
        a2mui::panel (g, bottomPanel.toFloat());
        g.setColour (a2mui::ink); g.setFont (zfc::serif (34.0f, true));
        g.drawText (juce::String (juce::CharPointer_UTF8 ("HUSTLE\xc2\xae")), juce::Rectangle<float> (40, (float) bottomPanel.getY() + 10, 220, 36), juce::Justification::centredLeft);
        g.setFont (zfc::font (20.0f, true)); g.drawText ("AUDIO TO MIDI", juce::Rectangle<float> (40, (float) bottomPanel.getY() + 44, 160, 24), juce::Justification::centredLeft);
        g.setColour (a2mui::dim); g.drawText ("v1.0", juce::Rectangle<float> (196, (float) bottomPanel.getY() + 44, 60, 24), juce::Justification::centredLeft);
        g.setColour (juce::Colour (0x22000000)); g.drawVerticalLine (300, (float) bottomPanel.getY() + 14, (float) bottomPanel.getBottom() - 14); g.drawVerticalLine (1440, (float) bottomPanel.getY() + 14, (float) bottomPanel.getBottom() - 14);
        g.setColour (a2mui::red); hk::icon::waveMark (g, { 1480, (float) bottomPanel.getY() + 16, 80, 46 }, 2.4f);
    }

    void layoutContent() override
    {
        recB.setBounds (518, 22, 196, 58); anaB.setBounds (728, 22, 186, 58); playB.setBounds (928, 22, 150, 58); stopB.setBounds (1090, 22, 70, 58);
        undoB.setBounds (1186, 22, 56, 58); redoB.setBounds (1246, 22, 56, 58);
        openB.setBounds (1324, 22, 62, 58); saveB.setBounds (1396, 22, 62, 58); gearB.setBounds (1468, 22, 62, 58); powerB.setBounds (1532, 16, 64, 64);

        inPanel = { 12, 114, 322, 188 };
        srcB.setBounds (28, 156, 290, 42);
        meter.setBounds (28, 208, 186, 34);
        gain->setBounds (226, 198, 96, 96); gain->labelH = 15;
        monitor->setBounds (110, 268, 54, 26);
        modePanel = { 12, 312, 322, 146 };
        modeBtns[0]->setBounds (28, 352, 290, 46); modeBtns[1]->setBounds (28, 404, 290, 46);
        trPanel = { 12, 468, 322, 152 };
        for (int i = 0; i < 3; ++i) switches[i]->setBounds (262, 510 + i * 36, 56, 28);
        sensPanel = { 12, 630, 322, 170 };
        for (int i = 0; i < 6; ++i) sens[i]->setBounds (20 + (i % 3) * 104, 664 + (i / 3) * 70, 100, 68);
        for (auto* k : sens) k->maxKnob = 42;

        wave.setBounds (346 + 46, 114, 922 - 46, 196);
        chordRow.setBounds (346 + 46, 316, 922 - 46, 40);
        roll.setBounds (346, 362, 922, 344);
        toolPanel = { 346, 716, 922, 84 };
        for (int i = 0; i < 5; ++i) toolBtns[i]->setBounds (360 + i * 58, 730, 56, 56);
        quant->setBounds (764, 738, 110, 40);
        for (int i = 0; i < 3; ++i) editKnobs[i]->setBounds (896 + i * 124, 720, 120, 78);
        for (auto* k : editKnobs) k->maxKnob = 40;

        scalePanel = { 1282, 114, 306, 338 };
        for (int i = 0; i < 3; ++i) scaleBtns[i]->setBounds (1298 + i * 92, 156, 88, 78);
        keyBox->setBounds (1408, 250, 166, 40);
        scaleBox->setBounds (1408, 302, 166, 40);
        corr->setBounds (1298, 384, 276, 30);
        anPanel = { 1282, 462, 306, 338 };
        chordBox = { 1298, 504, 274, 84 };
        prevC.setBounds (1300, 516, 36, 50); nextC.setBounds (1534, 516, 36, 50);
        acceptB.setBounds (1298, 754, 274, 36);

        bottomPanel = { 12, 810, 1576, 80 };
        dragB.setBounds (330, 816, 520, 68);
        expB.setBounds (880, 822, 260, 56);
        copyB.setBounds (1160, 822, 256, 56);
    }

private:
    struct Relay : public juce::AudioProcessorValueTreeState::Listener
    {
        std::function<void (const juce::String&)> fn;
        void parameterChanged (const juce::String& id, float) override { juce::MessageManager::callAsync ([f = fn, id] { if (f) f (id); }); }
    };
    AudioToMidiProcessor& proc;
    hk::Palette pal;
    hk::Look look;
    hk::Btn recB, anaB, playB, stopB, undoB, redoB, openB, saveB, gearB, powerB, srcB, prevC, nextC, acceptB, expB, copyB;
    hk::DragSource dragB;
    juce::OwnedArray<hk::Btn> modeBtns, toolBtns, scaleBtns;
    juce::OwnedArray<hk::Switch> switches;
    juce::OwnedArray<hk::Knob> sens, editKnobs;
    std::unique_ptr<hk::Knob> gain;
    std::unique_ptr<hk::Switch> monitor;
    std::unique_ptr<hk::HSlider> corr;
    std::unique_ptr<hk::Combo> quant, keyBox, scaleBox;
    hk::PianoRoll roll;
    A2MWave wave;
    A2MChordRow chordRow;
    A2MMeter meter;
    Relay relay;
    std::unique_ptr<juce::TooltipWindow> tooltip;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> inPanel, modePanel, trPanel, sensPanel, toolPanel, scalePanel, anPanel, chordBox, bottomPanel;
    int chordIdx = 0, copied = 0, resegCountdown = 0;
    double lastSeconds = -1;

    void addBtn (hk::Btn& b, std::function<void()> click, std::function<void (juce::Graphics&, juce::Rectangle<float>, bool, bool)> draw)
    { b.onClick = std::move (click); b.draw = std::move (draw); content.addAndMakeVisible (b); }
    static std::function<void (juce::Graphics&, juce::Rectangle<float>, bool, bool)> iconDraw (std::function<void (juce::Graphics&, juce::Rectangle<float>)> ic)
    { return [ic] (juce::Graphics& g, juce::Rectangle<float> r, bool h, bool d) { a2mui::button (g, r, h, d, false, 12); g.setColour (a2mui::ink); ic (g, r.withSizeKeepingCentre (28, 28)); }; }

    static void bar (juce::Graphics& g, juce::Rectangle<float> r, float v)
    {
        g.setColour (juce::Colour (0xffded6ca)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff3a3a), r.getX(), r.getY(), a2mui::burgundy, r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r.withWidth (r.getWidth() * juce::jlimit (0.0f, 1.0f, v)), r.getHeight() * 0.5f);
    }
    static void pill (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t)
    {
        a2mui::button (g, r, false, false, false, 8);
        g.setColour (a2mui::ink); g.setFont (zfc::font (18.0f, true)); g.drawFittedText (t, r.toNearestInt(), juce::Justification::centred, 1);
    }

    bool hasSelection() const { for (auto& n : proc.notes) if (n.sel) return true; return false; }

    juce::String inputName() const
    {
       #if JucePlugin_Build_Standalone
        if (auto* h = juce::StandalonePluginHolder::getInstance())
            if (auto* d = h->deviceManager.getCurrentAudioDevice()) return d->getName();
       #endif
        return "Host Audio (pista del DAW)";
    }
    void inputMenu()
    {
       #if JucePlugin_Build_Standalone
        if (auto* h = juce::StandalonePluginHolder::getInstance()) { h->showAudioSettingsDialog(); return; }
       #endif
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Entrada de audio",
            "Dentro de un DAW, el plugin escucha la pista donde esta insertado.\n\n"
            "Para usar el microfono: crea una pista de audio con la entrada del microfono, activa el monitoreo de esa pista "
            "(FL Studio: elegi la entrada en el mixer; Ableton: Monitor en IN o AUTO + armar la pista) y pone HUSTLE AUDIO TO MIDI en esa pista.\n\n"
            "Los plugins VST3 no pueden abrir el microfono por su cuenta en todos los DAW. La version standalone (HUSTLE AUDIO TO MIDI.exe) si usa el microfono directo.", "OK", this);
    }

    void fitView()
    {
        double beats = proc.secToBeats (proc.seconds());
        beats = juce::jmax (beats, hk::notesEnd (proc.notes));
        if (proc.recording.load()) beats = juce::jmax (beats, proc.secToBeats (30.0));
        roll.fitToNotes (juce::jmax (8.0, std::ceil (beats / 4.0) * 4.0));
        roll.maxBeats = juce::jmax (64.0, beats + 16);
        content.repaint();
    }

    void selectChordNotes (int i)
    {
        if (! juce::isPositiveAndBelow (i, (int) proc.chords.size())) return;
        auto& c = proc.chords[(size_t) i];
        const double a = proc.secToBeats (c.t0), b = proc.secToBeats (c.t1);
        for (auto& n : proc.notes) n.sel = n.start < b - 0.01 && n.start + n.len > a + 0.01;
        roll.repaint();
    }
    void stepChord (int d)
    {
        if (proc.chords.empty()) return;
        chordIdx = juce::jlimit (0, (int) proc.chords.size() - 1, chordIdx + d);
        chordRow.selected = chordIdx; selectChordNotes (chordIdx);
        content.repaint();
    }
    void acceptKey()
    {
        if (proc.keyRes.key < 0) return;
        proc.setParam ("key", (float) proc.keyRes.key); proc.setParam ("scale", (float) proc.keyRes.scale); proc.setParam ("scaleMode", 1.0f);
    }

    void onParam (const juce::String& id)
    {
        if (id == "quant" || id == "swing" || id == "humanize" || id == "velocity") { proc.beginTransform(); content.repaint(); return; }
        if (id == "scaleMode" || id == "key" || id == "scale" || id == "correction" || id == "scaleCorr")
        {
            if (! proc.manualEdits) { proc.rebuildNotes(); }
            content.repaint(); return;
        }
        if (id == "power") { powerB.repaint(); return; }
        // sensibilidad / modo: se recorta de nuevo (con un pequeno retraso mientras se arrastra la perilla)
        if (id == "mode" || id == "chordDetect") { proc.requestAnalysis(); content.repaint(); return; }
        if (id != "realtime") resegCountdown = 8;
        content.repaint();
    }

    void timerCallback() override
    {
        if (resegCountdown > 0 && --resegCountdown == 0) proc.requestResegment();
        if (copied > 0 && --copied == 0) copyB.repaint();
        if (proc.pullResults())
        {
            if (chordIdx >= (int) proc.chords.size()) chordIdx = 0;
            if (! proc.recording.load()) fitView();
            content.repaint();
        }
        if (proc.recording.load())
        {
            // la vista crece con la grabacion
            const double b = proc.secToBeats (proc.seconds());
            if (b > roll.viewStart + roll.viewBeats - 1) { roll.viewBeats = std::ceil ((b + 8) / 4.0) * 4.0; roll.maxBeats = roll.viewBeats + 16; roll.repaint(); }
        }
        const double pb = (proc.playing.load() || proc.playPos.load() > 0) ? proc.secToBeats (proc.playPos.load() / proc.sampleRate()) : -1.0;
        roll.playBeat = pb;
        // en reproduccion el acorde mostrado sigue al cursor
        if (proc.playing.load())
        {
            const double t = proc.playPos.load() / proc.sampleRate();
            for (int i = 0; i < (int) proc.chords.size(); ++i) if (t >= proc.chords[(size_t) i].t0 && t < proc.chords[(size_t) i].t1 && chordIdx != i) { chordIdx = i; chordRow.selected = i; content.repaint (anPanel); chordRow.repaint(); }
        }
        wave.repaint(); roll.repaint(); meter.repaint();
        recB.repaint(); anaB.repaint(); playB.repaint();
        static int fr = 0; if (++fr % 6 == 0) { content.repaint (inPanel); content.repaint (scalePanel); dragB.repaint(); }
    }

    void openFile()
    {
        chooser = std::make_unique<juce::FileChooser> ("Abrir audio para transcribir", juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult(); if (! f.existsAsFile()) return;
            juce::String err;
            if (! proc.loadAudioFile (f, err)) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Audio", err, "OK", this);
            fitView();
        });
    }
    void exportMidi()
    {
        chooser = std::make_unique<juce::FileChooser> ("Exportar MIDI", hk::midiFolder ("AudioToMidi").getChildFile ("Transcripcion.mid"), "*.mid");
        const bool sel = hasSelection();
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this, sel] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult(); if (f == juce::File()) return;
            if (! f.hasFileExtension ("mid")) f = f.withFileExtension ("mid");
            hk::writeMidi (proc.notes, proc.bpm(), f, sel, "HUSTLE AUDIO TO MIDI");
        });
    }
    void copyMidi()
    {
        auto f = proc.writeMidiFile (hasSelection());
        if (! f.existsAsFile()) return;
        juce::SystemClipboard::copyTextToClipboard (f.getFullPathName() + "\n\n" + hk::notesAsText (proc.notes, proc.flats()));
        copied = 60; copyB.repaint();
    }
    void settingsMenu()
    {
        juce::PopupMenu m, listen, tempo;
        const char* ln[] = { "Escuchar: Audio", "Escuchar: MIDI", "Escuchar: Audio + MIDI" };
        for (int i = 0; i < 3; ++i) listen.addItem (10 + i, ln[i], true, proc.idx ("listen") == i);
        m.addSubMenu ("Reproduccion", listen);
        m.addItem (20, "Alinear al compas del DAW al grabar", true, proc.on ("alignBar"));
        m.addItem (21, "Umbral de ruido: " + proc.apvts.getParameter ("gate")->getCurrentValueAsText() + "  (subir)");
        m.addItem (22, "Umbral de ruido: bajar");
        m.addItem (23, "Separacion de notas: " + proc.apvts.getParameter ("noteSep")->getCurrentValueAsText() + "  (+10)");
        m.addItem (24, "Separacion de notas: -10");
        m.addItem (25, "Tempo sin DAW: " + juce::String ((int) proc.val ("bpm")) + " bpm (+5)");
        m.addItem (26, "Tempo sin DAW: -5 bpm");
        m.addSeparator();
        m.addItem (30, "Abrir carpeta de MIDI");
        m.addItem (31, "Borrar grabacion y notas (Clear)");
        m.addItem (32, "Importar un .mid al piano roll...");
        m.addSectionHeader ("Atajos: Supr borrar | Ctrl+D duplicar | Ctrl+Z / Ctrl+Y | flechas mover / transponer (Shift = octava)");
        m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this), [this] (int r)
        {
            if (r >= 10 && r < 13) proc.setParam ("listen", (float) (r - 10));
            else if (r == 20) proc.setParam ("alignBar", proc.on ("alignBar") ? 0.0f : 1.0f);
            else if (r == 21) proc.setParam ("gate", proc.val ("gate") + 5);
            else if (r == 22) proc.setParam ("gate", proc.val ("gate") - 5);
            else if (r == 23) proc.setParam ("noteSep", proc.val ("noteSep") + 10);
            else if (r == 24) proc.setParam ("noteSep", proc.val ("noteSep") - 10);
            else if (r == 25) proc.setParam ("bpm", proc.val ("bpm") + 5);
            else if (r == 26) proc.setParam ("bpm", proc.val ("bpm") - 5);
            else if (r == 30) hk::midiFolder ("AudioToMidi").revealToUser();
            else if (r == 31) { proc.clearAll(); fitView(); }
            else if (r == 32)
            {
                chooser = std::make_unique<juce::FileChooser> ("Importar MIDI", hk::midiFolder ("AudioToMidi"), "*.mid");
                chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
                {
                    auto f = fc.getResult(); if (! f.existsAsFile()) return;
                    auto n = hk::readMidi (f); if (n.empty()) return;
                    proc.pushHistory(); proc.notes = n; proc.commitManualEdit(); fitView();
                });
            }
        });
    }
};
