#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <BinaryData.h>

// ============================================================
//  zerofive — estetica blanco y negro, moderna
// ============================================================
namespace zfc
{
    // Paleta activa. Cada plugin es un binario aparte, asi que cada uno fija la suya
    // con setTheme() antes de crear su interfaz.
    inline juce::Colour bg      { 0xff0a0a0a };
    inline juce::Colour bg2     { 0xff111111 };
    inline juce::Colour panel   { 0xff141414 };
    inline juce::Colour panelHi { 0xff1c1c1c };
    inline juce::Colour line    { 0xff262626 };
    inline juce::Colour lineHi  { 0xff3a3a3a };
    inline juce::Colour text    { 0xfff4f4f4 };
    inline juce::Colour dim     { 0xff7a7a7a };
    inline juce::Colour faint   { 0xff4a4a4a };
    inline juce::Colour accent  { 0xfff4f4f4 };   // arco de las perillas, curvas
    inline juce::Colour onFill  { 0xfff4f4f4 };   // botones encendidos
    inline juce::Colour onText  { 0xff0a0a0a };
    inline juce::Colour knobTop { 0xff222222 };   // cuerpo de la perilla
    inline juce::Colour knobBot { 0xff0d0d0d };
    inline juce::Colour knobPtr { 0xfff4f4f4 };   // indicador
    inline bool tagTitles = false;                  // titulos de seccion sobre etiqueta de color (accent)
    inline bool grime = false;                      // textura sucia: polvo, rayas y vineta
    inline bool serifUI = false;                    // si es true, font() usa la serif en lugar de la condensada
    inline bool realStyle = false;                  // estilo hardware: metal cepillado, perillas con volumen, LEDs
    inline juce::Colour plate { 0xff2b2d31 };       // color del panel de metal (anodizado)
    inline juce::Colour engrave { 0xffe9e4d8 };     // color del texto grabado / serigrafia
    inline juce::Colour led { 0xffff5a36 };         // color de los LEDs

    struct Theme
    {
        juce::uint32 bg, bg2, panel, panelHi, line, lineHi, text, dim, faint, accent, onFill, onText, knobTop, knobBot, knobPtr;
    };

    inline void setTheme (const Theme& t)
    {
        bg = juce::Colour (t.bg); bg2 = juce::Colour (t.bg2); panel = juce::Colour (t.panel); panelHi = juce::Colour (t.panelHi);
        line = juce::Colour (t.line); lineHi = juce::Colour (t.lineHi); text = juce::Colour (t.text); dim = juce::Colour (t.dim);
        faint = juce::Colour (t.faint); accent = juce::Colour (t.accent); onFill = juce::Colour (t.onFill); onText = juce::Colour (t.onText);
        knobTop = juce::Colour (t.knobTop); knobBot = juce::Colour (t.knobBot); knobPtr = juce::Colour (t.knobPtr);
        realStyle = false; grime = false; tagTitles = false; serifUI = false;   // cada plugin activa lo suyo despues
    }

    // Azul profundo con perillas blancas y negras
    inline const Theme blueTheme { 0xff10265e, 0xff16317a, 0xff0d2052, 0xff15306f, 0xff2a4a92, 0xff4466b0,
                                   0xfff3f5fb, 0xff9fb2dc, 0xff5f78b4, 0xfff3f5fb, 0xfff3f5fb, 0xff10265e,
                                   0xfff7f7f7, 0xffcfcfcf, 0xff111111 };
    // Grafito anodizado, serigrafia crema, LEDs ambar (estilo hardware real)
    inline const Theme steelTheme { 0xff0b0c0e, 0xff141518, 0xff121316, 0xff1d1f23, 0xff3a3d43, 0xff565a62,
                                    0xfff0e9da, 0xffcfc6b3, 0xff8d8677, 0xffffa23a, 0xffffa23a, 0xff1a1206,
                                    0xff3a3c40, 0xff0c0d0f, 0xff111111 };
    // Bordo y negro sucio vintage
    inline const Theme bordoTheme { 0xff0b0707, 0xff160c0c, 0xff1a0f0f, 0xff241414, 0xff3a1c1e, 0xff5a2a2d,
                                    0xffe8dccb, 0xffa08a7a, 0xff6a5048, 0xffa3203a, 0xff8e1b2a, 0xffefe3d2,
                                    0xff2a1c1a, 0xff090505, 0xffe8dccb };
    // Rack de los 90: negro azulado, paneles gris acero, etiquetas naranja
    inline const Theme rackTheme { 0xff070d18, 0xff0d1626, 0xff111d31, 0xff18263f, 0xff23344f, 0xff34496b,
                                   0xffe9e1d3, 0xff8e9bb0, 0xff53627b, 0xffc0521d, 0xffb84a17, 0xfff3e8da,
                                   0xff1f2836, 0xff05080d, 0xfff3e8da };
    // Violeta espacial con azul
    inline const Theme spaceTheme { 0xff12082a, 0xff1b0d3d, 0xff170b36, 0xff22124a, 0xff352064, 0xff4c3190,
                                    0xffeeeaff, 0xff9a90d6, 0xff5a4fa0, 0xff8f6bff, 0xff6f8dff, 0xff07051a,
                                    0xff241c52, 0xff0a0720, 0xff7fb2ff };
    // Jade con negro
    inline const Theme jadeTheme { 0xff050b09, 0xff08120f, 0xff0a1613, 0xff10211c, 0xff173a30, 0xff22574a,
                                   0xffe4f5ee, 0xff7fae9c, 0xff3f6b5c, 0xff2fd39a, 0xff2fd39a, 0xff04100c,
                                   0xff1b2a25, 0xff050a08, 0xff2fd39a };
    // Negro envejecido de consola vieja: serigrafia crema, lampara ambar
    inline const Theme vintageTheme { 0xff080706, 0xff100e0c, 0xff13110f, 0xff1c1915, 0xff3a342c, 0xff5a5144,
                                      0xffe6dcc4, 0xffb3a68b, 0xff7a6f5c, 0xffd9a441, 0xffd9a441, 0xff1a1206,
                                      0xff2a2624, 0xff050404, 0xffe6dcc4 };
    // Rojo y negro vintage
    inline const Theme redTheme  { 0xff0c0707, 0xff160b0a, 0xff140b0a, 0xff1f100e, 0xff3a1d19, 0xff5a2a24,
                                   0xfff1e4d0, 0xffa88b74, 0xff6a4a3e, 0xffd3322a, 0xffd3322a, 0xfff1e4d0,
                                   0xff2a1a17, 0xff0b0605, 0xfff1e4d0 };

    // Tipografias propias: Barlow Condensed (rotulos, estilo hardware) y Share Tech Mono (valores, estilo display)
    inline juce::Typeface::Ptr faceSemi()
    {
        static auto t = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize);
        return t;
    }
    inline juce::Typeface::Ptr faceMedium()
    {
        static auto t = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedMedium_ttf, BinaryData::BarlowCondensedMedium_ttfSize);
        return t;
    }
    inline juce::Typeface::Ptr faceMono()
    {
        static auto t = juce::Typeface::createSystemTypefaceFor (BinaryData::ShareTechMonoRegular_ttf, BinaryData::ShareTechMonoRegular_ttfSize);
        return t;
    }
    inline juce::Typeface::Ptr faceSerif (bool bold)
    {
        static auto b = juce::Typeface::createSystemTypefaceFor (BinaryData::CrimsonTextSemiBold_ttf, BinaryData::CrimsonTextSemiBold_ttfSize);
        static auto r = juce::Typeface::createSystemTypefaceFor (BinaryData::CrimsonTextRegular_ttf, BinaryData::CrimsonTextRegular_ttfSize);
        return bold ? b : r;
    }
    // serif elegante (MULTIPLEMODULE, LOUDMASTERZ)
    inline juce::Font serif (float h, bool bold = true, float kerning = 0.0f)
    {
        return juce::Font (juce::FontOptions (faceSerif (bold)).withHeight (h * 1.15f)).withExtraKerningFactor (kerning);
    }

    // las condensadas son mas angostas: se agrandan un poco para mantener la lectura
    inline juce::Font font (float h, bool bold = false, float kerning = 0.0f)
    {
        if (serifUI) return serif (h * 1.05f, bold, kerning * 0.6f);
        return juce::Font (juce::FontOptions (bold ? faceSemi() : faceMedium()).withHeight (h * 1.18f)).withExtraKerningFactor (kerning);
    }
    inline juce::Font mono (float h)
    {
        return juce::Font (juce::FontOptions (faceMono()).withHeight (h * 1.1f));
    }
}

class ZFLook : public juce::LookAndFeel_V4
{
public:
    ZFLook() { refresh(); }

    void refresh()
    {
        using namespace zfc;
        setColour (juce::ComboBox::backgroundColourId, bg);
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::outlineColourId, line);
        setColour (juce::ComboBox::arrowColourId, dim);
        setColour (juce::PopupMenu::backgroundColourId, panel);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, onFill);
        setColour (juce::PopupMenu::highlightedTextColourId, onText);
        setColour (juce::PopupMenu::headerTextColourId, dim);
        setColour (juce::TextButton::buttonColourId, bg);
        setColour (juce::TextButton::buttonOnColourId, text);
        setColour (juce::TextButton::textColourOffId, text);
        setColour (juce::TextButton::textColourOnId, bg);
        setColour (juce::Slider::textBoxTextColourId, text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, text.withAlpha (0.25f));
        setColour (juce::Label::textColourId, dim);
        setColour (juce::TextEditor::backgroundColourId, bg);
        setColour (juce::TextEditor::textColourId, text);
        setColour (juce::TextEditor::outlineColourId, line);
        setColour (juce::TextEditor::focusedOutlineColourId, text);
        setColour (juce::AlertWindow::backgroundColourId, panel);
        setColour (juce::AlertWindow::textColourId, text);
        setColour (juce::AlertWindow::outlineColourId, line);
        setColour (juce::TooltipWindow::backgroundColourId, text);
        setColour (juce::TooltipWindow::textColourId, bg);
        setColour (juce::TooltipWindow::outlineColourId, text);
    }

    // Perilla de baquelita negra con escala numerada 0-10 (consolas viejas)
    void drawBakelite (juce::Graphics& g, juce::Rectangle<float> b, float pos, float startA, float endA, juce::Slider& s)
    {
        using namespace zfc;
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float ang = startA + pos * (endA - startA);
        const float numR = r - 7.0f;
        g.setFont (serif (juce::jlimit (9.0f, 14.0f, r * 0.2f), true));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = startA + (endA - startA) * i / 10.0f;
            g.setColour (engrave.withAlpha (0.9f));
            g.drawText (juce::String (i), juce::Rectangle<float> (c.x + std::sin (a) * numR - 10, c.y - std::cos (a) * numR - 7, 20, 14), juce::Justification::centred);
            const float t1 = numR - 9.0f, t2 = numR - 14.0f;
            g.drawLine (c.x + std::sin (a) * t2, c.y - std::cos (a) * t2, c.x + std::sin (a) * t1, c.y - std::cos (a) * t1, 1.2f);
            if (i < 10)
                for (int k = 1; k < 2; ++k)
                {
                    const float am = a + (endA - startA) / 20.0f;
                    g.setColour (engrave.withAlpha (0.45f));
                    g.drawLine (c.x + std::sin (am) * (t2 + 2), c.y - std::cos (am) * (t2 + 2), c.x + std::sin (am) * t1, c.y - std::cos (am) * t1, 0.8f);
                }
        }
        const float kr = numR - 18.0f;
        for (int i = 7; i >= 1; --i)
        {
            g.setColour (juce::Colours::black.withAlpha (0.08f));
            g.fillEllipse (c.x - kr - i * 0.5f + 2.5f, c.y - kr - i * 0.5f + 5.0f, (kr + i * 0.5f) * 2, (kr + i * 0.5f) * 2);
        }
        // cuerpo estriado
        juce::Path body;
        const int flutes = 22;
        for (int i = 0; i <= flutes * 8; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * i / (flutes * 8) + ang;
            const float rr = kr * (0.94f + 0.06f * std::cos (a * flutes - ang * flutes));
            const auto pt = juce::Point<float> (c.x + std::sin (a) * rr, c.y - std::cos (a) * rr);
            if (i == 0) body.startNewSubPath (pt); else body.lineTo (pt);
        }
        body.closeSubPath();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3532), c.x - kr * 0.5f, c.y - kr, juce::Colour (0xff060504), c.x + kr * 0.4f, c.y + kr, false));
        g.fillPath (body);
        g.setColour (juce::Colours::black); g.strokePath (body, juce::PathStrokeType (1.0f));
        // tapa brillante
        const float cr = kr * 0.7f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2e2a27), c.x, c.y - cr, juce::Colour (0xff0b0a09), c.x, c.y + cr, false));
        g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.28f), c.x - cr * 0.3f, c.y - cr * 0.8f,
                                                 juce::Colours::white.withAlpha (0.0f), c.x - cr * 0.3f, c.y, false));
        g.fillEllipse (c.x - cr * 0.75f, c.y - cr * 0.92f, cr * 1.3f, cr * 0.85f);
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2, 1.0f);
        // indicador crema pintado
        const float p1 = cr * 0.2f, p2 = kr * 0.97f;
        g.setColour (engrave.withAlpha (s.isEnabled() ? 1.0f : 0.4f));
        g.drawLine (c.x + std::sin (ang) * p1, c.y - std::cos (ang) * p1, c.x + std::sin (ang) * p2, c.y - std::cos (ang) * p2, juce::jmax (2.4f, kr * 0.07f));
        if (s.isMouseOverOrDragging())
        {
            g.setColour (accent.withAlpha (0.18f));
            g.drawEllipse (c.x - kr - 3, c.y - kr - 3, kr * 2 + 6, kr * 2 + 6, 2.0f);
        }
    }

    // Perilla de hardware: sombra, falda con escala, moleteado, tapa metalica con brillo e indicador
    void drawRealKnob (juce::Graphics& g, juce::Rectangle<float> b, float pos, float startA, float endA, juce::Slider& s)
    {
        using namespace zfc;
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float ang = startA + pos * (endA - startA);
        const juce::String style = s.getProperties().getWithDefault ("knob", "").toString();
        const bool big = r > 38.0f;
        if (style == "bakelite") { drawBakelite (g, b, pos, startA, endA, s); return; }

        // escala serigrafiada en el panel
        const float scaleR = r - 1.0f;
        for (int i = 0; i <= 10; ++i)
        {
            const float a = startA + (endA - startA) * i / 10.0f;
            const float r1 = scaleR - (i % 5 == 0 ? 6.0f : 4.0f);
            g.setColour (engrave.withAlpha (i % 5 == 0 ? 0.85f : 0.55f));
            g.drawLine (c.x + std::sin (a) * r1, c.y - std::cos (a) * r1, c.x + std::sin (a) * scaleR, c.y - std::cos (a) * scaleR, i % 5 == 0 ? 1.6f : 1.0f);
        }
        // anillo de valor (LED fino) para no perder la lectura
        const bool bipolar = s.getProperties().getWithDefault ("bipolar", false);
        const float from = bipolar ? (startA + endA) * 0.5f : startA;
        const float arcR = scaleR - 9.0f;
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, arcR, arcR, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
        g.setColour (accent.withAlpha (0.25f));
        g.strokePath (arc, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (accent);
        g.strokePath (arc, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float kr = arcR - 6.0f;            // radio de la perilla
        // sombra proyectada (hacia abajo a la derecha)
        for (int i = 6; i >= 1; --i)
        {
            g.setColour (juce::Colours::black.withAlpha (0.07f));
            g.fillEllipse (c.x - kr - i * 0.4f + 2.0f, c.y - kr - i * 0.4f + 4.0f, (kr + i * 0.4f) * 2, (kr + i * 0.4f) * 2);
        }
        // colores segun estilo
        juce::Colour body1 (0xff3a3c40), body2 (0xff0c0d0f), cap1 (0xffcfd2d6), cap2 (0xff6d7177), ptr (0xff111111);
        if (style == "black")  { cap1 = juce::Colour (0xff4a4c50); cap2 = juce::Colour (0xff141518); ptr = engrave; }
        if (style == "white")  { body1 = juce::Colour (0xffe9e6df); body2 = juce::Colour (0xffa8a59e); cap1 = juce::Colour (0xfffbfaf6); cap2 = juce::Colour (0xffc8c5bd); }
        if (style == "accent") { body1 = accent.brighter (0.2f); body2 = accent.darker (0.8f); cap1 = juce::Colour (0xffd9dbde); cap2 = juce::Colour (0xff7a7e84); }
        // falda
        g.setGradientFill (juce::ColourGradient (body1, c.x, c.y - kr, body2, c.x, c.y + kr, false));
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        // moleteado del borde
        const int teeth = big ? 60 : 40;
        for (int i = 0; i < teeth; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * i / teeth + ang;
            const float light = 0.5f + 0.5f * std::cos (a + 2.4f);   // luz desde arriba a la izquierda
            g.setColour (juce::Colours::white.withAlpha (0.05f + 0.18f * light));
            g.drawLine (c.x + std::sin (a) * kr * 0.80f, c.y - std::cos (a) * kr * 0.80f, c.x + std::sin (a) * kr * 0.98f, c.y - std::cos (a) * kr * 0.98f, 1.0f);
        }
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.0f);
        // tapa metalica
        const float cr = kr * 0.74f;
        juce::ColourGradient cg (cap1, c.x - cr * 0.4f, c.y - cr * 0.6f, cap2, c.x + cr * 0.5f, c.y + cr * 0.8f, true);
        g.setGradientFill (cg);
        g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
        // cepillado concentrico de la tapa
        for (float rr = cr * 0.15f; rr < cr; rr += 1.6f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.025f));
            g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 0.6f);
        }
        // brillo especular
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.45f), c.x - cr * 0.35f, c.y - cr * 0.55f,
                                                 juce::Colours::white.withAlpha (0.0f), c.x - cr * 0.35f, c.y + cr * 0.1f, false));
        g.fillEllipse (c.x - cr * 0.8f, c.y - cr * 0.92f, cr * 1.3f, cr * 0.9f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2, 0.8f);
        // indicador (linea grabada que llega a la falda)
        const float p1 = cr * 0.25f, p2 = kr * 0.95f;
        const auto a1 = juce::Point<float> (c.x + std::sin (ang) * p1, c.y - std::cos (ang) * p1);
        const auto a2 = juce::Point<float> (c.x + std::sin (ang) * p2, c.y - std::cos (ang) * p2);
        g.setColour (ptr.withAlpha (s.isEnabled() ? 1.0f : 0.4f));
        g.drawLine ({ a1, a2 }, big ? 3.0f : 2.2f);
        if (s.isMouseOverOrDragging())
        {
            g.setColour (accent.withAlpha (0.12f));
            g.drawEllipse (c.x - kr - 2, c.y - kr - 2, kr * 2 + 4, kr * 2 + 4, 2.0f);
        }
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startA, float endA, juce::Slider& s) override
    {
        using namespace zfc;
        if (realStyle) { drawRealKnob (g, juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f), pos, startA, endA, s); return; }
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float ang = startA + pos * (endA - startA);
        const float ringR = r - 2.0f;
        const float stroke = juce::jlimit (1.6f, 3.0f, r * 0.06f);

        // pista
        juce::Path track;
        track.addCentredArc (c.x, c.y, ringR, ringR, 0, startA, endA, true);
        g.setColour (line);
        g.strokePath (track, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // marcas de escala
        for (int i = 0; i <= 10; ++i)
        {
            const float a = startA + (endA - startA) * (float) i / 10.0f;
            const float r1 = ringR + stroke + 2.0f, r2 = r1 + (i % 5 == 0 ? 3.0f : 1.6f);
            g.setColour (i % 5 == 0 ? faint.brighter (0.2f) : faint);
            g.drawLine (c.x + std::sin (a) * r1, c.y - std::cos (a) * r1,
                        c.x + std::sin (a) * r2, c.y - std::cos (a) * r2, 1.0f);
        }

        // arco de valor (bipolar arranca del centro)
        const bool bipolar = s.getProperties().getWithDefault ("bipolar", false);
        const float from = bipolar ? (startA + endA) * 0.5f : startA;
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, ringR, ringR, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
        g.setColour (s.isEnabled() ? accent : dim);
        g.strokePath (arc, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // cuerpo (estilo de la perilla: tema, "white" o "black")
        const juce::String style = s.getProperties().getWithDefault ("knob", "").toString();
        juce::Colour top = knobTop, bot = knobBot, ptr = knobPtr;
        if (style == "white") { top = juce::Colour (0xfffafafa); bot = juce::Colour (0xffc9c9c9); ptr = juce::Colour (0xff111111); }
        if (style == "black") { top = juce::Colour (0xff2a2a2a); bot = juce::Colour (0xff050505); ptr = juce::Colour (0xfff7f7f7); }
        const float kr = ringR - stroke * 2.6f - 2.0f;
        // sombra
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.x - kr + 1.5f, c.y - kr + 3.0f, kr * 2, kr * 2);
        g.setGradientFill (juce::ColourGradient (top, c.x, c.y - kr, bot, c.x, c.y + kr, false));
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        g.setColour (top.brighter (0.15f).withAlpha (0.6f));
        g.drawEllipse (c.x - kr + 0.5f, c.y - kr + 0.5f, kr * 2 - 1, kr * 2 - 1, 1.0f);

        // indicador
        const float pi1 = kr * 0.30f, pi2 = kr * 0.86f;
        g.setColour (s.isEnabled() ? ptr : dim);
        g.drawLine (c.x + std::sin (ang) * pi1, c.y - std::cos (ang) * pi1,
                    c.x + std::sin (ang) * pi2, c.y - std::cos (ang) * pi2, juce::jmax (1.6f, kr * 0.07f));

        if (s.isMouseOverOrDragging())
        {
            g.setColour (ptr.withAlpha (0.08f));
            g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        }
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        using namespace zfc;
        if (realStyle)
        {
            auto r = b.getLocalBounds().toFloat().reduced (1.0f);
            const bool onState = b.getToggleState();
            // sombra y cuerpo de la tecla
            g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r.translated (0, 1.5f), 4.0f);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3d4045).brighter (over ? 0.1f : 0.0f), r.getX(), r.getY(),
                                                     juce::Colour (0xff17181b), r.getX(), r.getBottom(), false));
            if (down) g.setColour (juce::Colour (0xff141518));
            g.fillRoundedRectangle (r, 4.0f);
            g.setColour (juce::Colours::white.withAlpha (0.12f)); g.drawLine (r.getX() + 3, r.getY() + 1, r.getRight() - 3, r.getY() + 1, 1.0f);
            g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawRoundedRectangle (r, 4.0f, 1.0f);
            // LED a la izquierda (si entra)
            if (r.getWidth() > 46)
            {
                const auto lc = juce::Point<float> (r.getX() + 9.0f, r.getCentreY());
                if (onState)
                {
                    g.setColour (led.withAlpha (0.35f)); g.fillEllipse (lc.x - 6, lc.y - 6, 12, 12);
                    g.setColour (led); g.fillEllipse (lc.x - 3, lc.y - 3, 6, 6);
                    g.setColour (juce::Colours::white.withAlpha (0.7f)); g.fillEllipse (lc.x - 1.5f, lc.y - 2, 2, 2);
                }
                else { g.setColour (led.darker (2.2f)); g.fillEllipse (lc.x - 3, lc.y - 3, 6, 6); }
            }
            else if (onState)
            {
                g.setColour (led.withAlpha (0.25f)); g.fillRoundedRectangle (r.reduced (2), 3.0f);
                g.setColour (led); g.drawRoundedRectangle (r.reduced (1.5f), 3.5f, 1.2f);
            }
            return;
        }
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const float rad = juce::jmin (r.getHeight() * 0.5f, 6.0f);
        const bool onState = b.getToggleState();
        g.setColour (onState ? onFill : (over ? panelHi : bg));
        if (down) g.setColour (onState ? onFill.darker (0.2f) : panel);
        g.fillRoundedRectangle (r, rad);
        g.setColour (onState ? onFill : (over ? lineHi : line));
        g.drawRoundedRectangle (r, rad, 1.0f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        using namespace zfc;
        if (realStyle)
        {
            auto r = b.getLocalBounds().reduced (4, 0);
            if (b.getWidth() > 46) r.removeFromLeft (12);
            g.setFont (zfc::font (juce::jmin (12.0f, b.getHeight() * 0.5f), true, 0.08f));
            g.setColour (b.getToggleState() ? engrave : engrave.withAlpha (0.7f));
            g.drawFittedText (b.getButtonText(), r, juce::Justification::centred, 1);
            return;
        }
        g.setFont (zfc::font (juce::jmin (11.5f, b.getHeight() * 0.48f), true, 0.08f));
        g.setColour (b.getToggleState() ? onText : (b.isEnabled() ? text : dim));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4, 0), juce::Justification::centred, 1);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& cb) override
    {
        using namespace zfc;
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        g.setColour (cb.isMouseOver (true) ? panelHi : bg);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (cb.isMouseOver (true) ? lineHi : line);
        g.drawRoundedRectangle (r, 6.0f, 1.0f);
        const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
        juce::Path p;
        p.startNewSubPath (ax - 4, ay - 2); p.lineTo (ax, ay + 2); p.lineTo (ax + 4, ay - 2);
        g.setColour (dim);
        g.strokePath (p, juce::PathStrokeType (1.4f));
    }

    void positionComboBoxText (juce::ComboBox& cb, juce::Label& l) override
    {
        l.setBounds (10, 0, cb.getWidth() - 30, cb.getHeight());
        l.setFont (getComboBoxFont (cb));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return zfc::font (13.0f, true, 0.04f); }
    juce::Font getPopupMenuFont() override { return zfc::font (13.5f); }
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }

    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        g.fillAll (zfc::panel);
        g.setColour (zfc::line);
        g.drawRect (0, 0, w, h, 1);
    }

    void drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) override
    {
        g.fillAll (zfc::text);
        g.setColour (zfc::bg);
        g.setFont (zfc::font (12.5f));
        g.drawFittedText (t, 8, 0, w - 16, h, juce::Justification::centredLeft, 3);
    }

    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (zfc::mono (12.0f));
        l->setColour (juce::Label::textColourId, zfc::text);
        l->setColour (juce::Label::outlineWhenEditingColourId, zfc::text);
        l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
        l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        return l;
    }
};
