#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
    const juce::Colour blue (0xff19b4ff), deep (0xff0a3d8f), black (0xff02050c), text (0xffeaf6ff);
    constexpr int W = 1352, H = 1163;

    juce::Font font (float size) { return juce::Font (juce::FontOptions (size, juce::Font::bold | juce::Font::italic)); }

    void panel (juce::Graphics& g, juce::Rectangle<float> r, float corner = 14)
    {
        g.setGradientFill ({ juce::Colour (0xff0b1630), r.getX(), r.getY(), black, r.getX(), r.getBottom(), false });
        g.fillRoundedRectangle (r, corner);
        g.setColour (blue.withAlpha (0.22f));
        g.drawRoundedRectangle (r, corner, 6.0f);
        g.setColour (blue);
        g.drawRoundedRectangle (r, corner, 1.8f);
    }
}

DragonLook::DragonLook()
{
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, text);
    setColour (juce::ComboBox::backgroundColourId, black);
    setColour (juce::ComboBox::outlineColourId, blue);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::arrowColourId, blue);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff07112a));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, deep);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::ToggleButton::textColourId, text);
    setColour (juce::ToggleButton::tickColourId, blue);
    setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff07112a));
}

void DragonLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                   float start, float end, juce::Slider&)
{
    auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 4.0f;
    const auto c = area.getCentre();
    const float angle = start + pos * (end - start);

    g.setGradientFill ({ juce::Colour (0xff8aa6c8), c.x - radius, c.y - radius, black, c.x + radius * 0.5f, c.y + radius, false });
    g.fillEllipse (c.x - radius * 0.8f, c.y - radius * 0.8f, radius * 1.6f, radius * 1.6f);

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, radius, radius, 0, start, end, true);
    value.addCentredArc (c.x, c.y, radius, radius, 0, start, angle, true);
    g.setColour (deep);                  g.strokePath (track, juce::PathStrokeType (3.0f));
    g.setColour (blue.withAlpha (0.3f)); g.strokePath (value, juce::PathStrokeType (7.0f));
    g.setColour (blue);                  g.strokePath (value, juce::PathStrokeType (3.0f));
    g.setColour (juce::Colours::white);
    g.drawLine ({ c.getPointOnCircumference (radius * 0.25f, angle), c.getPointOnCircumference (radius * 0.72f, angle) }, 2.5f);
}

void DragonLook::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                   juce::Slider::SliderStyle, juce::Slider&)
{
    const float cy = y + h * 0.5f;
    g.setColour (deep);
    g.fillRoundedRectangle ((float) x, cy - 3, (float) w, 6, 3);
    g.setColour (blue.withAlpha (0.3f));
    g.fillRoundedRectangle ((float) x, cy - 6, pos - x, 12, 6);
    g.setColour (blue);
    g.fillRoundedRectangle ((float) x, cy - 3, pos - x, 6, 3);
    g.setGradientFill ({ juce::Colours::white, pos - 6, cy - 8, juce::Colour (0xff5d7da6), pos + 8, cy + 10, false });
    g.fillEllipse (pos - 11, cy - 11, 22, 22);
}

void DragonLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = b.getToggleState() || down;
    g.setGradientFill ({ on ? blue : juce::Colour (over ? 0xff12295a : 0xff0b1630), 0, r.getY(),
                         on ? deep : black, 0, r.getBottom(), false });
    g.fillRoundedRectangle (r, 9);
    g.setColour (blue.withAlpha (on ? 0.5f : 0.2f));
    g.drawRoundedRectangle (r, 9, 4.0f);
    g.setColour (blue);
    g.drawRoundedRectangle (r, 9, 1.4f);
}

juce::Font DragonLook::getTextButtonFont (juce::TextButton&, int height)
{
    return font (juce::jmin (22.0f, height * 0.52f));
}

//==============================================================================
// Perilla, lista desplegable o interruptor enlazado a un parámetro (automatizable)
class Control : public juce::Component
{
public:
    Control (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& title, bool textBox = true)
        : caption (title)
    {
        auto* p = state.getParameter (id);
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p))
        {
            combo.addItemList (choice->choices, 1);
            addAndMakeVisible (combo);
            comboLink = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, id, combo);
        }
        else if (dynamic_cast<juce::AudioParameterBool*> (p) != nullptr)
        {
            toggle.setButtonText (title);
            caption.clear();
            addAndMakeVisible (toggle);
            toggleLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, id, toggle);
        }
        else
        {
            knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            knob.setTextBoxStyle (textBox ? juce::Slider::TextBoxBelow : juce::Slider::NoTextBox, false, 90, 18);
            knob.setPopupDisplayEnabled (! textBox, ! textBox, nullptr);
            addAndMakeVisible (knob);
            sliderLink = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, knob);
        }
    }

    void resized() override
    {
        auto r = getLocalBounds();
        if (caption.isNotEmpty()) r.removeFromTop (18);
        knob.setBounds (r);
        combo.setBounds (r.withSizeKeepingCentre (r.getWidth() - 8, 30));
        toggle.setBounds (r.withSizeKeepingCentre (r.getWidth() - 4, 30));
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (text);
        g.setFont (font (15));
        g.drawText (caption, getLocalBounds().removeFromTop (18), juce::Justification::centred);
    }

private:
    juce::String caption;
    juce::Slider knob;
    juce::ComboBox combo;
    juce::ToggleButton toggle;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderLink;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboLink;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> toggleLink;
};

// Ocho sliders principales
class MainPage : public juce::Component
{
public:
    explicit MainPage (juce::AudioProcessorValueTreeState& state)
    {
        const char* ids[8] = { "a", "d", "s", "r", "h1", "h2", "fm", "level" };
        for (int i = 0; i < 8; ++i)
        {
            auto& s = sliders[(size_t) i];
            s.setSliderStyle (juce::Slider::LinearHorizontal);
            s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 80, 26);
            addAndMakeVisible (s);
            links[(size_t) i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, ids[i], s);
        }
    }
    void resized() override
    {
        for (int i = 0; i < 8; ++i) sliders[(size_t) i].setBounds (180, i * 41, getWidth() - 180, 38);
    }
    void paint (juce::Graphics& g) override
    {
        const char* names[8] = { "Ataque", "Decay", "Sustain", "Release", "Frecuencia 1", "Frecuencia 2", "Modulación", "Nivel Total" };
        g.setFont (font (19));
        for (int i = 0; i < 8; ++i)
        {
            const float y = i * 41.0f + 3;
            g.setColour (blue);
            g.drawEllipse (4, y, 32, 32, 2);
            g.setColour (text);
            g.drawText (juce::String (i + 1), 4, (int) y, 32, 32, juce::Justification::centred);
            g.drawText (juce::String::fromUTF8 (names[i]), 46, (int) y, 132, 32, juce::Justification::centredLeft);
        }
    }
private:
    std::array<juce::Slider, 8> sliders;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 8> links;
};

// Página de controles en cuadrícula de 4 columnas
class GridPage : public juce::Component
{
public:
    GridPage (juce::AudioProcessorValueTreeState& state, std::initializer_list<std::pair<const char*, const char*>> items)
    {
        for (auto& [id, name] : items)
            addAndMakeVisible (controls.add (new Control (state, id, juce::String::fromUTF8 (name))));
    }
    void resized() override
    {
        const int rows = juce::jmax (2, (controls.size() + 3) / 4);
        const int cw = getWidth() / 4, ch = getHeight() / rows;
        for (int i = 0; i < controls.size(); ++i)
            controls[i]->setBounds ((i % 4) * cw, (i / 4) * ch, cw, juce::jmin (ch, 115));
    }
private:
    juce::OwnedArray<Control> controls;
};

// Pantalla digital redonda
class RoundDisplay : public juce::Component
{
public:
    juce::String value, detail;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (5);
        g.setGradientFill ({ juce::Colour (0xff10347a), r.getCentreX(), r.getCentreY(), black, r.getX(), r.getY(), true });
        g.fillEllipse (r);
        g.setColour (blue.withAlpha (0.35f)); g.drawEllipse (r, 9);
        g.setColour (juce::Colour (0xffb9d9ff)); g.drawEllipse (r, 3);
        g.setColour (juce::Colour (0xff7fe4ff));
        g.setFont (font (50));
        g.drawText (value, getLocalBounds(), juce::Justification::centred);
        g.setFont (font (14));
        g.drawText (detail, getLocalBounds().removeFromBottom (34), juce::Justification::centred);
    }
};

// Lista de presets: 3 columnas, rueda del ratón para desplazar
class PresetGrid : public juce::Component
{
public:
    explicit PresetGrid (PresetManager& m) : manager (m) {}
    void setCategory (const juce::String& c) { category = c; offset = 0; repaint(); }

    void paint (juce::Graphics& g) override
    {
        const auto items = visible();
        const auto current = manager.currentName();
        offset = juce::jlimit (0, maxOffset (items.size()), offset);
        for (int slot = 0; slot < 30 && slot + offset < (int) items.size(); ++slot)
        {
            const auto& p = manager.all()[(size_t) items[(size_t) (slot + offset)]];
            auto r = cell (slot);
            if (p.name == current) { g.setColour (deep); g.fillRoundedRectangle (r.toFloat().reduced (2, 1), 6); }
            g.setFont (font (16));
            g.setColour (blue);
            g.drawText (juce::String (items[(size_t) (slot + offset)] + 1).paddedLeft ('0', 2),
                        r.removeFromLeft (32), juce::Justification::centred);
            g.setColour (manager.isFavourite (p.name) ? juce::Colour (0xffffd34d) : blue.withAlpha (0.35f));
            g.drawText (juce::String::charToString (manager.isFavourite (p.name) ? 0x2605 : 0x2606),
                        r.removeFromRight (24), juce::Justification::centred);
            g.setColour (text);
            g.drawFittedText (p.name, r.reduced (3, 0), juce::Justification::centredLeft, 1, 0.75f);
        }
        if (items.empty())
        {
            g.setColour (text);
            g.drawText ("Sin presets en esta categoria", getLocalBounds(), juce::Justification::centred);
        }
        else if ((int) items.size() > 30)
        {
            const float h = (float) getHeight() * 30.0f / (float) items.size();
            const float y = ((float) getHeight() - h) * (float) offset / (float) juce::jmax (1, maxOffset (items.size()));
            g.setColour (blue);
            g.fillRoundedRectangle ((float) getWidth() - 5, y, 4, h, 2);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto items = visible();
        for (int slot = 0; slot < 30 && slot + offset < (int) items.size(); ++slot)
        {
            const auto r = cell (slot);
            if (! r.contains (e.getPosition())) continue;
            const int index = items[(size_t) (slot + offset)];
            if (e.x > r.getRight() - 26) manager.toggleFavourite (manager.all()[(size_t) index].name);
            else manager.load (index);
            repaint();
            return;
        }
    }

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        offset = juce::jlimit (0, maxOffset (visible().size()), offset + (w.deltaY < 0 ? 10 : -10));
        repaint();
    }

private:
    static int maxOffset (size_t n) { return n > 30 ? (((int) n - 30 + 9) / 10) * 10 : 0; }
    juce::Rectangle<int> cell (int slot) const
    {
        const int cw = (getWidth() - 8) / 3, rh = getHeight() / 10;
        return { (slot / 10) * cw, (slot % 10) * rh, cw, rh };
    }
    std::vector<int> visible() const
    {
        std::vector<int> result;
        for (size_t i = 0; i < manager.all().size(); ++i)
        {
            const auto& p = manager.all()[i];
            if (category == "Todos" || p.category == category
                || (category == "Favoritos" && manager.isFavourite (p.name)))
                result.push_back ((int) i);
        }
        return result;
    }
    PresetManager& manager;
    juce::String category { "Todos" };
    int offset = 0;
};

// Teclado de cristal
class CrystalKeyboard : public juce::MidiKeyboardComponent
{
public:
    explicit CrystalKeyboard (juce::MidiKeyboardState& s)
        : MidiKeyboardComponent (s, horizontalKeyboard) {}

    void drawWhiteNote (int, juce::Graphics& g, juce::Rectangle<float> r, bool down, bool over, juce::Colour, juce::Colour) override
    {
        g.setGradientFill ({ down ? juce::Colour (0xff0a5cd0) : juce::Colours::white, 0, r.getY(),
                             down ? juce::Colour (0xff6fe0ff) : juce::Colour (over ? 0xff8fd4ff : 0xffc4ddf7), 0, r.getBottom(), false });
        g.fillRoundedRectangle (r.reduced (1, 0), 3);
        // Llama azul en la base
        juce::Path flame;
        const float b = r.getBottom(), x = r.getX(), w = r.getWidth();
        flame.startNewSubPath (x, b);
        flame.cubicTo (x + w * 0.1f, b - 38, x + w * 0.7f, b - 30, x + w * 0.45f, b - 62);
        flame.cubicTo (x + w * 1.1f, b - 40, x + w * 0.75f, b - 25, x + w, b - 14);
        flame.lineTo (x + w, b);
        flame.closeSubPath();
        g.setGradientFill ({ blue.withAlpha (0.15f), 0, b - 60, deep.withAlpha (0.85f), 0, b, false });
        g.fillPath (flame);
        g.setColour (blue);
        g.fillRect (x + 1, b - 4, w - 2, 4.0f);
    }

    void drawBlackNote (int, juce::Graphics& g, juce::Rectangle<float> r, bool down, bool over, juce::Colour) override
    {
        g.setGradientFill ({ down ? blue : juce::Colour (over ? 0xff34507c : 0xff1c2740), r.getX(), r.getY(),
                             black, r.getRight(), r.getBottom(), false });
        g.fillRoundedRectangle (r, 3);
        g.setColour (blue.withAlpha (0.7f));
        g.drawRoundedRectangle (r, 3, 1.2f);
    }
};

//==============================================================================
class DragonContent : public juce::Component, private juce::Timer
{
public:
    explicit DragonContent (DragonProcessor& p)
        : proc (p), grid (p.presets), keys (p.keyboard)
    {
        header = juce::ImageCache::getFromMemory (BinaryData::header_jpg, BinaryData::header_jpgSize);
        leftDragon = juce::ImageCache::getFromMemory (BinaryData::dragon_izq_jpg, BinaryData::dragon_izq_jpgSize);
        rightDragon = juce::ImageCache::getFromMemory (BinaryData::dragon_der_jpg, BinaryData::dragon_der_jpgSize);
        auto& s = p.apvts;

        // Voces y octava
        addAndMakeVisible (voicesDisplay);  voicesDisplay.setBounds (718, 42, 130, 130);
        addAndMakeVisible (octaveDisplay);  octaveDisplay.setBounds (1038, 42, 130, 130);
        stepper (voicesMinus, "-", { 862, 78, 64, 64 }, "voices", -1);
        stepper (voicesPlus,  "+", { 930, 78, 64, 64 }, "voices", 1);
        stepper (octaveMinus, "-", { 1188, 78, 64, 64 }, "octave", -1);
        stepper (octavePlus,  "+", { 1256, 78, 64, 64 }, "octave", 1);

        // Categorías en dos filas
        const auto cats = PresetManager::categories();
        for (int i = 0; i < cats.size(); ++i)
        {
            auto* b = tabs.add (new juce::TextButton (cats[i]));
            b->setClickingTogglesState (true);
            b->setRadioGroupId (1);
            b->setBounds (26 + (i % 6) * 136, 336 + (i / 6) * 36, 132, 34);
            b->onClick = [this, b] { grid.setCategory (b->getButtonText()); };
            addAndMakeVisible (b);
        }
        tabs[0]->setToggleState (true, juce::dontSendNotification);
        addAndMakeVisible (grid);
        grid.setBounds (26, 416, 816, 278);

        // Gestión de presets
        const char* names[8] = { "<", ">", "Guardar", "Guardar como", "Renombrar", "Eliminar", "Restaurar", "Favorito" };
        const int widths[8] = { 44, 44, 92, 130, 108, 92, 100, 92 };
        int x = 26;
        for (int i = 0; i < 8; ++i)
        {
            auto* b = actions.add (new juce::TextButton (names[i]));
            b->setBounds (x, 702, widths[i], 34);
            x += widths[i] + 6;
            b->onClick = [this, i] { action (i); };
            addAndMakeVisible (b);
        }
        setupVelocity();

        // Panel derecho: Panel, Edit y los cinco efectos
        pages.add (new MainPage (s));
        pages.add (new GridPage (s, { {"w1","Onda 1"}, {"w2","Onda 2"}, {"mix","Mezcla"}, {"fine","Fine"},
                                      {"uni","Unison"}, {"det","Detune"}, {"spread","Estéreo"}, {"pw","Pulso"},
                                      {"phase","Fase"}, {"noise","Ruido"}, {"famt","Intensidad"}, {"fdec","Decay filtro"} }));
        pages.add (new GridPage (s, { {"vibOn","Activado"}, {"vibRate","Rate"}, {"vibDepth","Depth"}, {"vibDelay","Delay"}, {"vibInt","Intensity"} }));
        pages.add (new GridPage (s, { {"susOn","Activado"}, {"susAmt","Amount"}, {"susTime","Time"}, {"susRel","Release"} }));
        pages.add (new GridPage (s, { {"revOn","Activado"}, {"revSize","Room Size"}, {"revDecay","Decay"}, {"revPre","Pre Delay"},
                                      {"revDamp","Damping"}, {"revWet","Wet"}, {"revDry","Dry"} }));
        pages.add (new GridPage (s, { {"porOn","Activado"}, {"porTime","Glide Time"}, {"porMode","Glide Mode"}, {"porLeg","Legato"}, {"porAmt","Amount"} }));
        pages.add (new GridPage (s, { {"subOn","Activado"}, {"sublv","Sub Level"}, {"subfc","Frecuencia"}, {"subw","Onda"}, {"suboct","Octava"} }));
        for (auto* page : pages) { addChildComponent (page); page->setBounds (874, 390, 452, 340); }

        const char* pageNames[2] = { "Panel", "Edit" };
        for (int i = 0; i < 2; ++i)
        {
            auto* b = pageButtons.add (new juce::TextButton (pageNames[i]));
            b->setBounds (1150 + i * 90, 338, 86, 40);
            b->onClick = [this, i] { showPage (i); };
            addAndMakeVisible (b);
        }
        const char* fx[5] = { "Vibrato", "Sustain", "Reverberación", "Portamento", "Sub" };
        for (int i = 0; i < 5; ++i)
        {
            auto* b = effects.add (new juce::TextButton (juce::String::fromUTF8 (fx[i])));
            b->setBounds (14 + i * 168, 756, 164, 90);
            b->onClick = [this, i] { showPage (i + 2); };
            addAndMakeVisible (b);
        }

        // Nivel, afinación y filtro
        const std::pair<const char*, const char*> levels[4] = { {"sublv","Sub Nivel"}, {"tune","Afinación"}, {"desb","Desb"}, {"volume","Volumen"} };
        for (int i = 0; i < 4; ++i)
            place (s, levels[i].first, levels[i].second, { 866 + i * 118, 752, 114, 98 });
        place (s, "ftype", "Tipo", { 250, 858, 130, 70 });
        place (s, "cutoff", "Corte", { 400, 855, 130, 78 });
        place (s, "res", "Resonancia", { 545, 855, 130, 78 });
        place (s, "fenv", "Mod. ENV", { 690, 855, 130, 78 });
        place (s, "drive", "Drive", { 835, 855, 130, 78 });
        place (s, "slope", "Pendiente", { 985, 858, 160, 70 });
        place (s, "velsens", "Sens. Vel.", { 1170, 855, 130, 78 });

        addAndMakeVisible (keys);
        keys.setBounds (122, 946, 1112, 190);
        keys.setAvailableRange (36, 84);              // C2 - C6
        keys.setKeyWidth (1112.0f / 29.0f);
        keys.setScrollButtonsVisible (false);

        showPage (0);
        setSize (W, H);
        startTimerHz (20);
        timerCallback();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (black);
        g.drawImage (header, juce::Rectangle<float> (0, 0, (float) W, 325));
        g.setColour (text);
        g.setFont (font (24));
        // Se cubren los controles dibujados en la imagen con los reales
        g.setColour (black.withAlpha (0.93f));
        g.fillRoundedRectangle (706, 4, 310, 178, 30);
        g.fillRoundedRectangle (1026, 4, 308, 178, 30);
        g.setColour (text);
        g.drawText ("VOCES", 718, 10, 130, 28, juce::Justification::centred);
        g.drawText ("OCTAVA", 1038, 10, 130, 28, juce::Justification::centred);

        panel (g, { 12, 326, 842, 420 });
        panel (g, { 862, 326, 478, 420 });
        panel (g, { 862, 752, 478, 98 });
        panel (g, { 12, 854, 1328, 82 });
        panel (g, { 12, 940, 1328, 212 });

        g.setColour (text);
        g.setFont (font (21));
        g.drawText ("Vel.", 776, 702, 32, 34, juce::Justification::centredRight);
        g.drawText ("SINTETIZADOR DIGITAL", 882, 338, 260, 40, juce::Justification::centredLeft);
        g.drawText ("Filtro Vintage", 30, 866, 200, 30, juce::Justification::centred);
        g.setFont (font (15));
        g.drawText (juce::String::fromUTF8 ("Corte · Resonancia"), 30, 896, 200, 24, juce::Justification::centred);

        g.drawImage (leftDragon, juce::Rectangle<float> (20, 946, 102, 190));
        g.drawImage (rightDragon, juce::Rectangle<float> (1234, 946, 98, 190));
        g.setColour (blue.withAlpha (0.5f));
        g.fillRoundedRectangle (122, 1138, 1112, 7, 3);
    }

private:
    void stepper (juce::TextButton& b, const char* label, juce::Rectangle<int> r, const char* id, int delta)
    {
        b.setButtonText (label);
        b.setBounds (r);
        b.onClick = [this, id, delta]
        {
            auto* p = proc.apvts.getParameter (id);
            const float v = p->convertFrom0to1 (p->getValue()) + (float) delta;
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (v));
            p->endChangeGesture();
            timerCallback();
        };
        addAndMakeVisible (b);
    }

    void place (juce::AudioProcessorValueTreeState& s, const char* id, const char* name, juce::Rectangle<int> r)
    {
        auto* c = fixed.add (new Control (s, id, juce::String::fromUTF8 (name)));
        c->setBounds (r);
        addAndMakeVisible (c);
    }

    void setupVelocity()
    {
        velocity.setSliderStyle (juce::Slider::LinearHorizontal);
        velocity.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        velocity.setPopupDisplayEnabled (true, false, this);
        velocity.setTooltip ("Velocity del teclado");
        velocity.setBounds (806, 702, 44, 34);
        addAndMakeVisible (velocity);
        velocityLink = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "kbvel", velocity);
    }

    void showPage (int index)
    {
        for (int i = 0; i < pages.size(); ++i) pages[i]->setVisible (i == index);
        for (int i = 0; i < 2; ++i) pageButtons[i]->setToggleState (i == index, juce::dontSendNotification);
        repaint();
    }

    void askName (const juce::String& heading, const juce::String& initial, std::function<bool (juce::String)> apply)
    {
        dialog = std::make_unique<juce::AlertWindow> (heading, "Nombre del preset:", juce::MessageBoxIconType::NoIcon, this);
        dialog->addTextEditor ("name", initial);
        dialog->addButton ("Aceptar", 1, juce::KeyPress (juce::KeyPress::returnKey));
        dialog->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        addAndMakeVisible (*dialog);
        dialog->setCentrePosition (W / 2, H / 2);
        dialog->enterModalState (true, juce::ModalCallbackFunction::create (
            [safe = juce::Component::SafePointer<DragonContent> (this), apply] (int result)
            {
                if (safe == nullptr || safe->dialog == nullptr) return;
                const auto name = safe->dialog->getTextEditorContents ("name");
                safe->dialog.reset();
                if (result == 1 && ! apply (name))
                    safe->message ("No se pudo guardar: nombre vacio, repetido o de fabrica.");
                safe->grid.repaint();
            }), false);
    }

    void message (const juce::String& m) { status = m; statusTicks = 80; }

    void action (int i)
    {
        auto& pm = proc.presets;
        const bool factory = pm.all()[(size_t) pm.currentIndex()].factory;
        auto saveAs = [this] (juce::String n) { return proc.presets.saveAs (n); };
        switch (i)
        {
            case 0: pm.step (-1); break;
            case 1: pm.step (1); break;
            case 2: if (factory) askName ("Guardar como", pm.currentName() + " 2", saveAs);
                    else message (pm.save() ? "Preset guardado" : "Error al guardar");
                    break;
            case 3: askName ("Guardar como", pm.currentName() + " 2", saveAs); break;
            case 4: if (factory) message ("Los presets de fabrica no se renombran");
                    else askName ("Renombrar", pm.currentName(), [this] (juce::String n) { return proc.presets.rename (n); });
                    break;
            case 5: if (factory) message ("Los presets de fabrica no se eliminan");
                    else if (deleteArmed != pm.currentName()) { deleteArmed = pm.currentName(); message ("Pulsa Eliminar otra vez para borrar"); }
                    else { pm.remove(); deleteArmed.clear(); }
                    break;
            case 6: pm.restore(); break;
            case 7: pm.toggleFavourite (pm.currentName()); break;
            default: break;
        }
        grid.repaint();
    }

    void timerCallback() override
    {
        auto value = [this] (const char* id) { return juce::roundToInt (proc.apvts.getRawParameterValue (id)->load()); };
        voicesDisplay.value = juce::String (value ("voices")).paddedLeft ('0', 2);
        voicesDisplay.detail = "activas " + juce::String (proc.engine.activeVoices());
        const int oct = value ("octave");
        octaveDisplay.value = (oct > 0 ? "+" : "") + juce::String (oct);
        voicesDisplay.repaint();
        octaveDisplay.repaint();

        const char* on[5] = { "vibOn", "susOn", "revOn", "porOn", "subOn" };
        for (int i = 0; i < 5; ++i) effects[i]->setToggleState (value (on[i]) != 0, juce::dontSendNotification);

        keys.setVelocity (proc.apvts.getRawParameterValue ("kbvel")->load(), false);

        const auto name = proc.presets.currentName();
        if (name != lastName) { lastName = name; grid.repaint(); }

        if (statusTicks > 0 && --statusTicks == 0) deleteArmed.clear();
        const auto shownText = statusTicks > 0 ? status : name;
        if (shownText != title.getText())
            title.setText (shownText, juce::dontSendNotification);
        if (title.getParentComponent() == nullptr)
        {
            title.setBounds (300, 300, 560, 26);
            title.setJustificationType (juce::Justification::centred);
            title.setFont (font (18));
            title.setColour (juce::Label::backgroundColourId, black.withAlpha (0.85f));
            addAndMakeVisible (title);
        }
    }

    DragonProcessor& proc;
    juce::Image header, leftDragon, rightDragon;
    RoundDisplay voicesDisplay, octaveDisplay;
    juce::TextButton voicesMinus, voicesPlus, octaveMinus, octavePlus;
    juce::OwnedArray<juce::TextButton> tabs, actions, pageButtons, effects;
    juce::OwnedArray<juce::Component> pages;
    juce::OwnedArray<Control> fixed;
    PresetGrid grid;
    CrystalKeyboard keys;
    juce::Slider velocity;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> velocityLink;
    std::unique_ptr<juce::AlertWindow> dialog;
    juce::Label title;
    juce::String status, lastName, deleteArmed;
    int statusTicks = 0;
};

//==============================================================================
DragonEditor::DragonEditor (DragonProcessor& p) : AudioProcessorEditor (p), processor (p)
{
    setLookAndFeel (&look);
    content = std::make_unique<DragonContent> (p);
    addAndMakeVisible (*content);

    const int width = juce::jlimit (676, 2028, (int) p.apvts.state.getProperty ("uiWidth", 946));
    setResizable (true, true);
    setResizeLimits (676, 676 * H / W, 2028, 2028 * H / W);
    getConstrainer()->setFixedAspectRatio ((double) W / H);
    setSize (width, width * H / W);
}

DragonEditor::~DragonEditor()
{
    content.reset();
    setLookAndFeel (nullptr);
}

void DragonEditor::resized()
{
    if (content == nullptr) return;
    content->setTransform (juce::AffineTransform::scale ((float) getWidth() / W));
    processor.apvts.state.setProperty ("uiWidth", getWidth(), nullptr);
}
