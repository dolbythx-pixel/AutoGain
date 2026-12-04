#include <juce_audio_utils/juce_audio_utils.h>

constexpr float targetDb = -6.0f;   // hedef tepe seviyesi (dBFS)

class AutoGain : public juce::AudioProcessor
{
public:
    AutoGain()
        : AudioProcessor (BusesProperties()
              .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
              .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
    {
        addParameter (gainDb = new juce::AudioParameterFloat (
            juce::ParameterID { "gain", 1 }, "Gain (dB)", -48.0f, 48.0f, 0.0f));
    }

    void prepareToPlay (double sampleRate, int) override
    {
        smooth.reset (sampleRate, 0.05);
        smooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (gainDb->get()));
    }
    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        auto out = l.getMainOutputChannelSet();
        return out == l.getMainInputChannelSet()
            && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;

        // Kazanc uygulanmadan ONCEKI tepe degerini olc
        if (listening.load())
            peak.store (juce::jmax (peak.load(), buffer.getMagnitude (0, buffer.getNumSamples())));

        smooth.setTargetValue (juce::Decibels::decibelsToGain (gainDb->get()));
        smooth.applyGain (buffer, buffer.getNumSamples());
    }

    void startListening() { peak = 0.0f; listening = true; }

    // Dinlemeyi bitirir ve kazanci ayarlar. Sinyal yoksa false doner.
    bool stopAndApply()
    {
        listening = false;
        const float p = peak.load();
        if (p < 0.001f) return false;   // -60 dB alti: sessizlik say

        const float needed = targetDb - juce::Decibels::gainToDecibels (p);
        gainDb->beginChangeGesture();
        *gainDb = juce::jlimit (-48.0f, 48.0f, needed);
        gainDb->endChangeGesture();
        return true;
    }

    float getGain() const    { return gainDb->get(); }
    bool isListening() const { return listening.load(); }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                      { return true; }
    const juce::String getName() const override          { return "AutoGain"; }
    bool acceptsMidi() const override                    { return false; }
    bool producesMidi() const override                   { return false; }
    double getTailLengthSeconds() const override         { return 0.0; }
    int getNumPrograms() override                        { return 1; }
    int getCurrentProgram() override                     { return 0; }
    void setCurrentProgram (int) override                {}
    const juce::String getProgramName (int) override     { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& data) override
    {
        juce::MemoryOutputStream (data, false).writeFloat (gainDb->get());
    }
    void setStateInformation (const void* data, int size) override
    {
        if (size >= (int) sizeof (float))
            *gainDb = juce::MemoryInputStream (data, (size_t) size, false).readFloat();
    }

private:
    juce::AudioParameterFloat* gainDb;
    juce::SmoothedValue<float> smooth;
    std::atomic<bool> listening { false };
    std::atomic<float> peak { 0.0f };
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (AutoGain& p) : AudioProcessorEditor (p), proc (p)
    {
        addAndMakeVisible (button);
        addAndMakeVisible (label);
        label.setJustificationType (juce::Justification::centred);

        button.onClick = [this]
        {
            if (proc.isListening()) silent = ! proc.stopAndApply();
            else                    { silent = false; proc.startListening(); }
            timerCallback();
        };

        setSize (260, 130);
        startTimerHz (10);
        timerCallback();
    }

    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff202328)); }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16);
        button.setBounds (area.removeFromTop (60));
        label.setBounds (area);
    }

private:
    void timerCallback() override
    {
        button.setButtonText (proc.isListening() ? "UYGULA" : "DINLE (-6 dB)");
        label.setText (proc.isListening() ? juce::String ("Dinliyor...")
                       : silent ? juce::String ("Sinyal yok")
                       : "Gain: " + juce::String (proc.getGain(), 1) + " dB",
                       juce::dontSendNotification);
    }

    AutoGain& proc;
    juce::TextButton button;
    juce::Label label;
    bool silent = false;
};

juce::AudioProcessorEditor* AutoGain::createEditor()      { return new Editor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()  { return new AutoGain(); }
