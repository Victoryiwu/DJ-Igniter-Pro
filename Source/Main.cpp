#include <JuceHeader.h>
#include <array>
#include <cmath>
#include <memory>

class DJIgniterProApp final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "DJ Igniter Pro"; }
    const juce::String getApplicationVersion() override { return "0.1.0"; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void initialise(const juce::String&) override { window = std::make_unique<MainWindow>(); }
    void shutdown() override { window.reset(); }
    void systemRequestedQuit() override { quit(); }

private:
    class MainComponent final : public juce::AudioAppComponent, private juce::Timer
    {
    public:
        MainComponent()
        {
            formats.registerBasicFormats();
            setSize(1180, 760);
            setAudioChannels(0, 2);
            startTimerHz(10);

            for (int i = 0; i < 4; ++i)
            {
                deckTitle[i].setText("DECK " + juce::String(i + 1), juce::dontSendNotification);
                deckTitle[i].setFont(juce::Font(22.0f, juce::Font::bold));
                deckTitle[i].setColour(juce::Label::textColourId, juce::Colour(0xffffc857));
                addAndMakeVisible(deckTitle[i]);

                trackName[i].setText("No track loaded", juce::dontSendNotification);
                trackName[i].setColour(juce::Label::textColourId, juce::Colours::white);
                addAndMakeVisible(trackName[i]);

                load[i].setButtonText("LOAD TRACK");
                load[i].onClick = [this, i] { loadFile(i); };
                addAndMakeVisible(load[i]);

                play[i].setButtonText("PLAY");
                play[i].onClick = [this, i] { if (sources[i]) transports[i].start(); };
                addAndMakeVisible(play[i]);

                for (int cue = 0; cue < 3; ++cue)
                {
                    hotCues[i][cue].setButtonText("CUE " + juce::String(cue + 1));
                    hotCues[i][cue].onClick = [this, i, cue]
                    {
                        if (cueTimes[i][cue] >= 0.0)
                            transports[i].setPosition(cueTimes[i][cue]);
                        else
                            cueTimes[i][cue] = transports[i].getCurrentPosition();
                    };
                    addAndMakeVisible(hotCues[i][cue]);
                }

                loop[i].setButtonText("4s LOOP");
                loop[i].setClickingTogglesState(true);
                loop[i].onClick = [this, i]
                {
                    if (loop[i].getToggleState())
                    {
                        loopStart[i] = transports[i].getCurrentPosition();
                        loopEnd[i] = juce::jmin(transports[i].getLengthInSeconds(), loopStart[i] + 4.0);
                        if (loopEnd[i] - loopStart[i] < 0.25)
                            loop[i].setToggleState(false, juce::dontSendNotification);
                    }
                };
                addAndMakeVisible(loop[i]);

                stop[i].setButtonText("STOP");
                stop[i].onClick = [this, i] { transports[i].stop(); };
                addAndMakeVisible(stop[i]);

                position[i].setRange(0.0, 1.0, 0.001);
                position[i].setSliderStyle(juce::Slider::LinearHorizontal);
                position[i].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
                position[i].onValueChange = [this, i]
                {
                    if (position[i].isMouseButtonDown() && transports[i].getLengthInSeconds() > 0.0)
                        transports[i].setPosition(position[i].getValue() * transports[i].getLengthInSeconds());
                };
                addAndMakeVisible(position[i]);
                timeLabel[i].setText("00:00 / 00:00", juce::dontSendNotification);
                timeLabel[i].setColour(juce::Label::textColourId, juce::Colours::lightgrey);
                addAndMakeVisible(timeLabel[i]);

                levelLabel[i].setText("LEVEL", juce::dontSendNotification);
                levelLabel[i].setColour(juce::Label::textColourId, juce::Colours::lightgrey);
                addAndMakeVisible(levelLabel[i]);

                level[i].setRange(0.0, 1.0, 0.01);
                level[i].setValue(0.8, juce::dontSendNotification);
                level[i].setSliderStyle(juce::Slider::LinearHorizontal);
                level[i].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
                level[i].onValueChange = [this, i] { gains[i].store((float) level[i].getValue()); };
                addAndMakeVisible(level[i]);
                gains[i].store(0.8f);

                const juce::StringArray eqNames { "LOW", "MID", "HIGH" };
                for (int band = 0; band < 3; ++band)
                {
                    eqLabels[i][band].setText(eqNames[band], juce::dontSendNotification);
                    eqLabels[i][band].setColour(juce::Label::textColourId, juce::Colours::lightgrey);
                    eqLabels[i][band].setFont(juce::Font(11.0f, juce::Font::bold));
                    addAndMakeVisible(eqLabels[i][band]);
                    eq[i][band].setRange(0.0, 2.0, 0.01);
                    eq[i][band].setValue(1.0, juce::dontSendNotification);
                    eq[i][band].setSliderStyle(juce::Slider::LinearHorizontal);
                    eq[i][band].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
                    eq[i][band].onValueChange = [this, i, band]
                    {
                        eqGains[i][band].store((float) eq[i][band].getValue());
                    };
                    addAndMakeVisible(eq[i][band]);
                    eqGains[i][band].store(1.0f);
                }
            }

            brand.setText("DJ IGNITER PRO", juce::dontSendNotification);
            brand.setFont(juce::Font(30.0f, juce::Font::bold));
            brand.setColour(juce::Label::textColourId, juce::Colour(0xffffc857));
            addAndMakeVisible(brand);
            subtitle.setText("FOUR-DECK AUDIO WORKSTATION  |  EARLY ACCESS 0.1.0", juce::dontSendNotification);
            subtitle.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
            addAndMakeVisible(subtitle);
            masterLabel.setText("MASTER", juce::dontSendNotification);
            masterLabel.setColour(juce::Label::textColourId, juce::Colours::white);
            addAndMakeVisible(masterLabel);
            master.setRange(0.0, 1.0, 0.01);
            master.setValue(0.85);
            master.setSliderStyle(juce::Slider::LinearHorizontal);
            master.setTextBoxStyle(juce::Slider::TextBoxRight, false, 55, 22);
            master.onValueChange = [this] { masterGain.store((float) master.getValue()); };
            addAndMakeVisible(master);
            crossfaderLabel.setText("CROSSFADER", juce::dontSendNotification);
            crossfaderLabel.setColour(juce::Label::textColourId, juce::Colours::white);
            addAndMakeVisible(crossfaderLabel);
            crossfader.setRange(0.0, 1.0, 0.001);
            crossfader.setValue(0.5, juce::dontSendNotification);
            crossfade.store(0.5f);
            crossfader.onValueChange = [this] { crossfade.store((float) crossfader.getValue()); };
            crossfader.setSliderStyle(juce::Slider::LinearHorizontal);
            crossfader.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            addAndMakeVisible(crossfader);
            status.setText("Ready — load local audio files to begin.", juce::dontSendNotification);
            status.setColour(juce::Label::textColourId, juce::Colour(0xffb8c2d1));
            addAndMakeVisible(status);
        }

        ~MainComponent() override
        {
            stopTimer();
            shutdownAudio();
            for (auto& transport : transports) transport.setSource(nullptr);
        }

        void prepareToPlay(int blockSize, double sampleRate) override
        {
            for (int i = 0; i < 4; ++i)
            {
                buffers[i].setSize(2, blockSize);
                transports[i].prepareToPlay(blockSize, sampleRate);
            }
        }

        void getNextAudioBlock(const juce::AudioSourceChannelInfo& info) override
        {
            if (info.buffer == nullptr) return;
            info.clearActiveBufferRegion();
            for (int i = 0; i < 4; ++i)
            {
                auto& temp = buffers[i];
                if (temp.getNumSamples() < info.numSamples)
                    temp.setSize(2, info.numSamples, false, false, true);
                temp.clear(0, info.numSamples);
                transports[i].getNextAudioBlock({ &temp, 0, info.numSamples });
                const float x = crossfade.load();
                const float sideGain = i < 2 ? std::cos(x * juce::MathConstants<float>::halfPi)
                                             : std::sin(x * juce::MathConstants<float>::halfPi);
                const auto gain = gains[i].load() * masterGain.load() * sideGain;
                const int channels = juce::jmin(info.buffer->getNumChannels(), temp.getNumChannels());
                const float lowGain = eqGains[i][0].load();
                const float midGain = eqGains[i][1].load();
                const float highGain = eqGains[i][2].load();
                for (int ch = 0; ch < channels; ++ch)
                {
                    auto* input = temp.getWritePointer(ch);
                    auto* output = info.buffer->getWritePointer(ch, info.startSample);
                    float lowState = lowStateMemory[i][ch];
                    float midState = midStateMemory[i][ch];
                    for (int n = 0; n < info.numSamples; ++n)
                    {
                        const float sample = input[n];
                        lowState += 0.035f * (sample - lowState);
                        midState += 0.28f * (sample - midState);
                        const float lowBand = lowState;
                        const float midBand = midState - lowState;
                        const float highBand = sample - midState;
                        output[n] += (lowBand * lowGain + midBand * midGain + highBand * highGain) * gain;
                    }
                    lowStateMemory[i][ch] = lowState;
                    midStateMemory[i][ch] = midState;
                }
            }
        }

        void releaseResources() override
        {
            for (auto& transport : transports) transport.releaseResources();
        }

        void timerCallback() override
        {
            for (int i = 0; i < 4; ++i)
            {
                const double length = transports[i].getLengthInSeconds();
                double positionSeconds = transports[i].getCurrentPosition();
                if (loop[i].getToggleState() && loopEnd[i] > loopStart[i]
                    && positionSeconds >= loopEnd[i])
                {
                    transports[i].setPosition(loopStart[i]);
                    positionSeconds = loopStart[i];
                }
                if (!position[i].isMouseButtonDown())
                    position[i].setValue(length > 0.0 ? positionSeconds / length : 0.0, juce::dontSendNotification);
                timeLabel[i].setText(formatTime(positionSeconds) + " / " + formatTime(length), juce::dontSendNotification);
            }
        }

        static juce::String formatTime(double seconds)
        {
            const int total = juce::jmax(0, (int) seconds);
            return juce::String(total / 60).paddedLeft('0', 2) + ":" + juce::String(total % 60).paddedLeft('0', 2);
        }

        void paint(juce::Graphics& g) override
        {
            g.fillAll(juce::Colour(0xff101521));
            auto outer = getLocalBounds().toFloat().reduced(18.0f);
            g.setColour(juce::Colour(0xff202a3a)); g.fillRoundedRectangle(outer, 14.0f);
            g.setColour(juce::Colour(0xff344158)); g.drawRoundedRectangle(outer, 14.0f, 1.0f);
            auto a = getLocalBounds().reduced(32); a.removeFromTop(105); a.removeFromBottom(125);
            const int gap = 18, w = (a.getWidth() - gap) / 2, h = (a.getHeight() - gap) / 2;
            for (int i = 0; i < 4; ++i)
            {
                juce::Rectangle<int> r(a.getX() + (i % 2) * (w + gap), a.getY() + (i / 2) * (h + gap), w, h);
                g.setColour(juce::Colour(0xff182131)); g.fillRoundedRectangle(r.toFloat(), 10.0f);
                g.setColour(juce::Colour(0xff3b4960)); g.drawRoundedRectangle(r.toFloat(), 10.0f, 1.0f);
            }
        }

        void resized() override
        {
            auto a = getLocalBounds().reduced(34);
            auto header = a.removeFromTop(78);
            brand.setBounds(header.removeFromTop(40)); subtitle.setBounds(header);
            auto footer = a.removeFromBottom(105);
            status.setBounds(footer.removeFromBottom(22));
            auto mixRow = footer.removeFromTop(34);
            crossfaderLabel.setBounds(mixRow.removeFromLeft(105));
            crossfader.setBounds(mixRow.removeFromLeft(300));
            mixRow.removeFromLeft(24);
            masterLabel.setBounds(mixRow.removeFromLeft(70));
            master.setBounds(mixRow.removeFromLeft(220));
            a.removeFromTop(12);
            const int gap = 18, w = (a.getWidth() - gap) / 2, h = (a.getHeight() - gap) / 2;
            for (int i = 0; i < 4; ++i)
            {
                auto r = juce::Rectangle<int>(a.getX() + (i % 2) * (w + gap), a.getY() + (i / 2) * (h + gap), w, h).reduced(18);
                deckTitle[i].setBounds(r.removeFromTop(32)); r.removeFromTop(6);
                trackName[i].setBounds(r.removeFromTop(28)); r.removeFromTop(8);
                auto controls = r.removeFromTop(34);
                load[i].setBounds(controls.removeFromLeft(90)); controls.removeFromLeft(5);
                play[i].setBounds(controls.removeFromLeft(54)); controls.removeFromLeft(3);
                stop[i].setBounds(controls.removeFromLeft(54)); controls.removeFromLeft(3);
                for (int cue = 0; cue < 3; ++cue)
                {
                    hotCues[i][cue].setBounds(controls.removeFromLeft(48));
                    controls.removeFromLeft(2);
                }
                loop[i].setBounds(controls.removeFromLeft(65)); r.removeFromTop(5);
                position[i].setBounds(r.removeFromTop(20));
                timeLabel[i].setBounds(r.removeFromTop(18));
                levelLabel[i].setBounds(r.removeFromTop(16));
                level[i].setBounds(r.removeFromTop(22));
                auto eqRow = r.removeFromTop(30);
                for (int band = 0; band < 3; ++band)
                {
                    auto cell = eqRow.removeFromLeft(eqRow.getWidth() / (3 - band));
                    eqLabels[i][band].setBounds(cell.removeFromTop(13));
                    eq[i][band].setBounds(cell);
                }
            }
        }

    private:
        void loadFile(int index)
        {
            fileChoosers[index] = std::make_unique<juce::FileChooser>(
                "Choose an audio file", juce::File{}, formats.getWildcardForAllFormats());

            fileChoosers[index]->launchAsync(
                juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                [this, index](const juce::FileChooser& chooser)
                {
                    const auto file = chooser.getResult();
                    if (file == juce::File{})
                        return;

                    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
                    if (reader == nullptr)
                    {
                        status.setText("Could not open that audio file.", juce::dontSendNotification);
                        return;
                    }

                    transports[index].stop();
                    transports[index].setSource(nullptr);
                    sources[index].reset();
                    const auto rate = reader->sampleRate;
                    sources[index] = std::make_unique<juce::AudioFormatReaderSource>(reader.release(), true);
                    transports[index].setSource(sources[index].get(), 0, nullptr, rate);
                    cueTimes[index].fill(-1.0);
                    loop[index].setToggleState(false, juce::dontSendNotification);
                    loopStart[index] = loopEnd[index] = 0.0;
                    trackName[index].setText(file.getFileName(), juce::dontSendNotification);
                    status.setText("Loaded: " + file.getFileName(), juce::dontSendNotification);
                });
        }

        std::array<std::unique_ptr<juce::FileChooser>, 4> fileChoosers;
        juce::AudioFormatManager formats;
        std::array<juce::AudioTransportSource, 4> transports;
        std::array<std::unique_ptr<juce::AudioFormatReaderSource>, 4> sources;
        std::array<juce::AudioBuffer<float>, 4> buffers;
        std::array<std::atomic<float>, 4> gains;
        std::array<std::array<std::atomic<float>, 3>, 4> eqGains;
        std::array<std::array<float, 2>, 4> lowStateMemory {};
        std::array<std::array<float, 2>, 4> midStateMemory {};
        std::atomic<float> masterGain { 0.85f };
        std::atomic<float> crossfade { 0.5f };
        juce::Label brand, subtitle, masterLabel, status;
        std::array<juce::Label, 4> deckTitle, trackName, levelLabel, timeLabel;
        std::array<juce::TextButton, 4> load, play, stop, loop;
        std::array<std::array<juce::TextButton, 3>, 4> hotCues;
        std::array<std::array<double, 3>, 4> cueTimes {{
            {{ -1.0, -1.0, -1.0 }}, {{ -1.0, -1.0, -1.0 }},
            {{ -1.0, -1.0, -1.0 }}, {{ -1.0, -1.0, -1.0 }}
        }};
        std::array<double, 4> loopStart {{ 0.0, 0.0, 0.0, 0.0 }};
        std::array<double, 4> loopEnd {{ 0.0, 0.0, 0.0, 0.0 }};
        std::array<juce::Slider, 4> level, position;
        std::array<std::array<juce::Slider, 3>, 4> eq;
        std::array<std::array<juce::Label, 3>, 4> eqLabels;
        juce::Label crossfaderLabel;
        juce::Slider crossfader, master;
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
    };

    class MainWindow final : public juce::DocumentWindow
    {
    public:
        MainWindow() : DocumentWindow("DJ Igniter Pro", juce::Colour(0xff101521), allButtons)
        {
            setUsingNativeTitleBar(true);
            setContentOwned(new MainComponent(), true);
            setResizable(true, true);
            centreWithSize(getWidth(), getHeight());
            setVisible(true);
        }
        void closeButtonPressed() override { JUCEApplication::getInstance()->systemRequestedQuit(); }
    };
    std::unique_ptr<MainWindow> window;
};
START_JUCE_APPLICATION(DJIgniterProApp)
