#pragma once
#include "ZFDsp.h"
#include <map>

// ============================================================
//  zerofive — base de procesador: parametros, presets de fabrica,
//  presets de usuario, comparacion A/B y escala de la interfaz
// ============================================================
namespace zf
{
    struct FactoryPreset
    {
        juce::String category, name;
        std::vector<std::pair<juce::String, float>> values;   // id -> valor real (no normalizado)
    };

    class ProcessorBase : public juce::AudioProcessor
    {
    public:
        ProcessorBase (const BusesProperties& buses, juce::AudioProcessorValueTreeState::ParameterLayout layout,
                       const juce::String& pluginId)
            : juce::AudioProcessor (buses),
              apvts (*this, &undo, "STATE", std::move (layout)),
              id (pluginId)
        {
            for (auto* p : getParameters())
                if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
                    defaults[rp->getParameterID()] = rp->getDefaultValue();
        }

        juce::UndoManager undo { 30000, 30 };
        juce::AudioProcessorValueTreeState apvts;
        std::vector<FactoryPreset> factory;
        std::atomic<float> uiScale { 1.0f };

        // ------------------------------------------------ parametros
        float val (const juce::String& pid) const
        {
            if (auto* v = apvts.getRawParameterValue (pid)) return v->load();
            jassertfalse; return 0.0f;
        }
        bool on (const juce::String& pid) const { return val (pid) > 0.5f; }
        int  idx (const juce::String& pid) const { return (int) std::lround (val (pid)); }

        void setParam (const juce::String& pid, float realValue)
        {
            if (auto* p = apvts.getParameter (pid))
                p->setValueNotifyingHost (p->convertTo0to1 (realValue));
        }

        // ------------------------------------------------ presets de fabrica
        juce::StringArray keepOnPreset { "theme", "power", "skin" };
        void applyFactory (int i)
        {
            if (! juce::isPositiveAndBelow (i, (int) factory.size())) return;
            // primero todo a default, despues los valores del preset
            for (auto& [pid, d] : defaults)
                if (! keepOnPreset.contains (pid))   // el tema de color y el encendido no cambian con el preset
                    if (auto* p = apvts.getParameter (pid)) p->setValueNotifyingHost (d);
            for (auto& [pid, v] : factory[(size_t) i].values) setParam (pid, v);
            currentName = factory[(size_t) i].name;
            currentProgram = i;
        }

        // ------------------------------------------------ presets de usuario
        juce::File userDir() const
        {
            auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                        .getChildFile ("zerofive").getChildFile (id).getChildFile ("Presets");
            d.createDirectory();
            return d;
        }

        juce::StringArray userPresets() const
        {
            juce::StringArray names;
            for (auto& f : userDir().findChildFiles (juce::File::findFiles, false, "*.zfp"))
                names.add (f.getFileNameWithoutExtension());
            names.sortNatural();
            return names;
        }

        bool saveUser (const juce::String& name)
        {
            const auto clean = juce::File::createLegalFileName (name.trim());
            if (clean.isEmpty()) return false;
            auto xml = apvts.copyState().createXml();
            if (xml == nullptr) return false;
            currentName = clean;
            return xml->writeTo (userDir().getChildFile (clean + ".zfp"));
        }

        bool loadUser (const juce::String& name)
        {
            auto f = userDir().getChildFile (name + ".zfp");
            if (auto xml = juce::XmlDocument::parse (f))
                if (xml->hasTagName (apvts.state.getType()))
                {
                    apvts.replaceState (juce::ValueTree::fromXml (*xml));
                    currentName = name;
                    return true;
                }
            return false;
        }

        bool deleteUser (const juce::String& name) { return userDir().getChildFile (name + ".zfp").deleteFile(); }

        // ------------------------------------------------ A/B
        int abSlot = 0;                 // 0 = A, 1 = B
        juce::ValueTree abStore[2];

        void switchAB()
        {
            abStore[abSlot] = apvts.copyState();
            abSlot = 1 - abSlot;
            if (abStore[abSlot].isValid()) apvts.replaceState (abStore[abSlot].createCopy());
        }

        void copyToOther() { abStore[1 - abSlot] = apvts.copyState(); }

        juce::String currentName { "Default" };

        // ------------------------------------------------ AudioProcessor
        const juce::String getName() const override { return JucePlugin_Name; }
        bool acceptsMidi() const override { return false; }
        bool producesMidi() const override { return false; }
        bool isMidiEffect() const override { return false; }
        double getTailLengthSeconds() const override { return 0.0; }
        bool hasEditor() const override { return true; }

        int getNumPrograms() override { return juce::jmax (1, (int) factory.size()); }
        int getCurrentProgram() override { return currentProgram; }
        void setCurrentProgram (int i) override { applyFactory (i); }
        const juce::String getProgramName (int i) override
        {
            return juce::isPositiveAndBelow (i, (int) factory.size()) ? factory[(size_t) i].name : juce::String ("Default");
        }
        void changeProgramName (int, const juce::String&) override {}

        void getStateInformation (juce::MemoryBlock& dest) override
        {
            auto st = apvts.copyState();
            st.setProperty ("presetName", currentName, nullptr);
            st.setProperty ("uiScale", uiScale.load(), nullptr);
            if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
        }

        void setStateInformation (const void* data, int size) override
        {
            if (auto xml = getXmlFromBinary (data, size))
                if (xml->hasTagName (apvts.state.getType()))
                {
                    auto st = juce::ValueTree::fromXml (*xml);
                    currentName = st.getProperty ("presetName", "Default").toString();
                    uiScale = (float) st.getProperty ("uiScale", 1.0f);
                    apvts.replaceState (st);
                }
        }

        bool isBusesLayoutSupported (const BusesLayout& l) const override
        {
            const auto out = l.getMainOutputChannelSet();
            if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
            if (l.getMainInputChannelSet() != out) return false;
            if (l.inputBuses.size() > 1)
            {
                const auto sc = l.getChannelSet (true, 1);
                if (! sc.isDisabled() && sc != juce::AudioChannelSet::mono() && sc != juce::AudioChannelSet::stereo())
                    return false;
            }
            return true;
        }

    protected:
        juce::String id;
        int currentProgram = 0;
        std::map<juce::String, float> defaults;   // normalizados
    };

    // ------------------------------------------------ helpers para declarar parametros
    using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;
    using APF = juce::AudioParameterFloat;
    using APC = juce::AudioParameterChoice;
    using APB = juce::AudioParameterBool;

    inline juce::NormalisableRange<float> rangeSkew (float lo, float hi, float centre)
    {
        juce::NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    }

    inline std::unique_ptr<APF> pFloat (const juce::String& pid, const juce::String& name,
                                        juce::NormalisableRange<float> r, float def, const juce::String& unit,
                                        int decimals = 1)
    {
        return std::make_unique<APF> (juce::ParameterID { pid, 1 }, name, r, def,
            juce::AudioParameterFloatAttributes()
                .withLabel (unit)
                .withStringFromValueFunction ([decimals, unit] (float v, int)
                {
                    if (unit == "Hz" && v >= 1000.0f) return juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz";
                    if (unit == "ms" && v >= 1000.0f) return juce::String (v / 1000.0f, 2) + " s";
                    return juce::String (v, decimals) + (unit.isEmpty() ? "" : " " + unit);
                }));
    }

    inline std::unique_ptr<APF> pRatio (const juce::String& pid, const juce::String& name, float lo, float hi,
                                        float def, float infAbove)
    {
        return std::make_unique<APF> (juce::ParameterID { pid, 1 }, name, rangeSkew (lo, hi, juce::jmin (hi, 4.0f)), def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([infAbove] (float v, int)
            {
                return v >= infAbove ? juce::String (juce::CharPointer_UTF8 ("\xe2\x88\x9e : 1")) : juce::String (v, 1) + " : 1";
            }));
    }

    inline std::unique_ptr<APC> pChoice (const juce::String& pid, const juce::String& name,
                                         const juce::StringArray& items, int def)
    {
        return std::make_unique<APC> (juce::ParameterID { pid, 1 }, name, items, def);
    }

    inline std::unique_ptr<APB> pBool (const juce::String& pid, const juce::String& name, bool def)
    {
        return std::make_unique<APB> (juce::ParameterID { pid, 1 }, name, def);
    }
}
