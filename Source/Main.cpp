#include <JuceHeader.h>
#include <array>
#include <cmath>
#include <memory>

class WaveformDisplay final : public juce::Component
{
public:
    void setPeaks(const std::vector<float>& values)
    {
        peaks = values;
        repaint();
    }

    void setPlayhead(float value)
    {
        playhead = juce::jlimit(0.0f, 1.0f, value);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto area = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff0b111b));
        g.fillRoundedRectangle(area, 5.0f);
        if (peaks.empty())
        {
            g.setColour(juce::Colour(0xff536176));
            g.drawFittedText("WAVEFORM", getLocalBounds(), juce::Justification::centred, 1);
            return;
        }

        const float mid = area.getCentreY();
        const float half = juce::jmax(1.0f, area.getHeight() * 0.43f);
        const float step = area.getWidth() / (float) peaks.size();
        g.setColour(juce::Colour(0xff36c6c8));
        for (size_t i = 0; i < peaks.size(); ++i)
        {
            const float magnitude = juce::jlimit(0.025f, 1.0f, peaks[i]) * half;
            const float x = area.getX() + (float) i * step;
            g.drawLine(x, mid - magnitude, x, mid + magnitude, juce::jmax(1.0f, step * 0.72f));
        }
        const float markerX = area.getX() + playhead * area.getWidth();
        g.setColour(juce::Colour(0xffffc857));
        g.drawLine(markerX, area.getY(), markerX, area.getBottom(), 1.5f);
    }

private:
    std::vector<float> peaks;
    float playhead = 0.0f;
};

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
            for (int i = 0; i < 4; ++i)
                resamplers[i] = std::make_unique<juce::ResamplingAudioSource>(&transports[i], false, 2);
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
                waveform[i].setPeaks({});
                addAndMakeVisible(waveform[i]);
                bpmLabel[i].setText("BPM --", juce::dontSendNotification);
                bpmLabel[i].setColour(juce::Label::textColourId, juce::Colour(0xffffc857));
                bpmLabel[i].setFont(juce::Font(13.0f, juce::Font::bold));
                addAndMakeVisible(bpmLabel[i]);
                beatBack[i].setButtonText("-4 BEATS");
                beatBack[i].onClick = [this, i] { jumpBeats(i, -4); };
                addAndMakeVisible(beatBack[i]);
                beatForward[i].setButtonText("+4 BEATS");
                beatForward[i].onClick = [this, i] { jumpBeats(i, 4); };
                addAndMakeVisible(beatForward[i]);
                bpmDown[i].setButtonText("BPM -");
                bpmDown[i].onClick = [this, i] { adjustBpm(i, -1.0); };
                addAndMakeVisible(bpmDown[i]);
                bpmUp[i].setButtonText("BPM +");
                bpmUp[i].onClick = [this, i] { adjustBpm(i, 1.0); };
                addAndMakeVisible(bpmUp[i]);
                syncButton[i].setButtonText("SYNC");
                syncButton[i].onClick = [this, i] { syncDeck(i); };
                addAndMakeVisible(syncButton[i]);
                masterButton[i].setButtonText(i == 0 ? "MASTER" : "SET MASTER");
                masterButton[i].onClick = [this, i]
                {
                    masterDeck = i;
                    updateMasterButtons();
                    status.setText("Deck " + juce::String(i + 1) + " is now the BPM master.",
                                   juce::dontSendNotification);
                };
                addAndMakeVisible(masterButton[i]);
                pitchReset[i].setButtonText("PITCH 0");
                pitchReset[i].onClick = [this, i] { resetPitch(i); };
                addAndMakeVisible(pitchReset[i]);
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
            updateMasterButtons();
        }

        ~MainComponent() override
        {
            stopTimer();
            shutdownAudio();
            for (auto& transport : transports) transport.setSource(nullptr);
            for (auto& resampler : resamplers) resampler.reset();
            for (auto& source : sources) source.reset();
        }

        void prepareToPlay(int blockSize, double sampleRate) override
        {
            for (int i = 0; i < 4; ++i)
            {
                buffers[i].setSize(2, blockSize);
                transports[i].prepareToPlay(blockSize, sampleRate);
                resamplers[i]->prepareToPlay(blockSize, sampleRate);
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
                resamplers[i]->getNextAudioBlock({ &temp, 0, info.numSamples });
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
            for (auto& resampler : resamplers) if (resampler) resampler->releaseResources();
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
                waveform[i].setPlayhead(length > 0.0 ? (float) (positionSeconds / length) : 0.0f);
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
                waveform[i].setBounds(r.removeFromTop(46)); r.removeFromTop(3);
                auto analysisRow = r.removeFromTop(22);
                bpmLabel[i].setBounds(analysisRow.removeFromLeft(70));
                bpmDown[i].setBounds(analysisRow.removeFromLeft(44));
                bpmUp[i].setBounds(analysisRow.removeFromLeft(44));
                beatBack[i].setBounds(analysisRow.removeFromLeft(64));
                beatForward[i].setBounds(analysisRow.removeFromLeft(64));
                syncButton[i].setBounds(analysisRow.removeFromLeft(54));
                masterButton[i].setBounds(analysisRow.removeFromLeft(76));
                pitchReset[i].setBounds(analysisRow.removeFromLeft(54));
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
        void jumpBeats(int index, int beats)
        {
            if (!sources[index] || deckBpm[index] < 1.0)
            {
                status.setText("Load a track with a detected BPM before using beat jump.", juce::dontSendNotification);
                return;
            }
            const double beatDuration = 60.0 / deckBpm[index];
            const double target = juce::jlimit(0.0, transports[index].getLengthInSeconds(),
                transports[index].getCurrentPosition() + beats * beatDuration);
            transports[index].setPosition(target);
        }

        void updatePitchLabel(int index, const juce::String& suffix = {})
        {
            if (baseBpm[index] <= 0.0)
            {
                bpmLabel[index].setText("BPM --", juce::dontSendNotification);
                return;
            }
            const double percent = (deckBpm[index] / baseBpm[index] - 1.0) * 100.0;
            bpmLabel[index].setText("BPM " + juce::String(deckBpm[index], 1)
                + " (" + juce::String(percent, 1) + "%)" + suffix, juce::dontSendNotification);
        }

        void resetPitch(int index)
        {
            if (baseBpm[index] <= 0.0 || !resamplers[index])
            {
                status.setText("Load a track with a BPM estimate before resetting pitch.",
                               juce::dontSendNotification);
                return;
            }
            deckBpm[index] = baseBpm[index];
            resamplers[index]->setResamplingRatio(1.0);
            updatePitchLabel(index);
            status.setText("Deck " + juce::String(index + 1) + " pitch reset to original tempo.",
                           juce::dontSendNotification);
        }

        void adjustBpm(int index, double amount)
        {
            if (deckBpm[index] < 1.0)
            {
                status.setText("No BPM estimate available for this deck.", juce::dontSendNotification);
                return;
            }
            deckBpm[index] = juce::jlimit(baseBpm[index] * 0.84, baseBpm[index] * 1.16,
                                          deckBpm[index] + amount);
            if (resamplers[index] && baseBpm[index] > 0.0)
                resamplers[index]->setResamplingRatio(deckBpm[index] / baseBpm[index]);
            updatePitchLabel(index);
        }

        void updateMasterButtons()
        {
            for (int i = 0; i < 4; ++i)
            {
                const bool selected = (i == masterDeck);
                masterButton[i].setButtonText(selected ? "MASTER" : "SET MASTER");
                masterButton[i].setColour(juce::TextButton::buttonColourId,
                    selected ? juce::Colour(0xff176b62) : juce::Colour(0xff303b4d));
            }
        }

        void syncDeck(int index)
        {
            if (!sources[index] || baseBpm[index] <= 0.0 || !resamplers[index])
            {
                status.setText("Load a track with a usable BPM estimate on this deck first.",
                               juce::dontSendNotification);
                return;
            }

            const int reference = masterDeck;
            if (reference == index)
            {
                status.setText("This deck is the BPM master. Choose another deck to sync to it.",
                               juce::dontSendNotification);
                return;
            }
            if (!sources[reference] || deckBpm[reference] <= 0.0)
            {
                status.setText("Load a track with a detected BPM on the selected MASTER deck first.",
                               juce::dontSendNotification);
                return;
            }

            const double targetBpm = deckBpm[reference];
            const double minimumBpm = baseBpm[index] * 0.84;
            const double maximumBpm = baseBpm[index] * 1.16;
            deckBpm[index] = juce::jlimit(minimumBpm, maximumBpm, targetBpm);
            const double ratio = deckBpm[index] / baseBpm[index];
            resamplers[index]->setResamplingRatio(ratio);
            updatePitchLabel(index, " SYNC");

            if (std::abs(deckBpm[index] - targetBpm) > 0.05)
                status.setText("SYNC applied within the deck's +/-16% pitch range; reference BPM is outside that range.",
                               juce::dontSendNotification);
            else
                status.setText("Deck " + juce::String(index + 1) + " BPM synced to Deck "
                               + juce::String(reference + 1) + " (MASTER). Beat phase is not aligned yet.",
                               juce::dontSendNotification);
        }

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

                    // Analyse a short opening section for a visual overview and an estimated tempo.
                    const int peakCount = 240;
                    std::vector<float> peaks((size_t) peakCount, 0.0f);
                    const int analysisSamples = (int) juce::jmin((juce::int64) (reader->sampleRate * 90.0),
                                                                  reader->lengthInSamples);
                    const int analysisChannels = juce::jmin(2, (int) reader->numChannels);
                    juce::AudioBuffer<float> analysisBuffer(analysisChannels, analysisSamples);
                    if (analysisSamples > 0 && analysisChannels > 0
                        && reader->read(&analysisBuffer, 0, analysisSamples, 0, true, true))
                    {
                        const int samplesPerPeak = juce::jmax(1, analysisSamples / peakCount);
                        for (int p = 0; p < peakCount; ++p)
                        {
                            const int start = p * samplesPerPeak;
                            const int end = juce::jmin(analysisSamples, start + samplesPerPeak);
                            float peak = 0.0f;
                            for (int ch = 0; ch < analysisChannels; ++ch)
                                for (int n = start; n < end; ++n)
                                    peak = juce::jmax(peak, std::abs(analysisBuffer.getSample(ch, n)));
                            peaks[(size_t) p] = peak;
                        }
                    }

                    double estimatedBpm = 0.0;
                    if (analysisSamples > 0 && reader->sampleRate > 0.0)
                    {
                        const int window = juce::jmax(1, (int) (reader->sampleRate * 0.01));
                        const int frameCount = analysisSamples / window;
                        std::vector<float> energy((size_t) frameCount, 0.0f);
                        for (int frame = 0; frame < frameCount; ++frame)
                        {
                            double sum = 0.0;
                            const int start = frame * window;
                            for (int ch = 0; ch < analysisChannels; ++ch)
                                for (int n = start; n < start + window; ++n)
                                {
                                    const float sample = analysisBuffer.getSample(ch, n);
                                    sum += sample * sample;
                                }
                            energy[(size_t) frame] = (float) std::sqrt(sum / juce::jmax(1, window * analysisChannels));
                        }
                        std::vector<float> onset(energy.size(), 0.0f);
                        for (size_t n = 1; n < energy.size(); ++n)
                            onset[n] = juce::jmax(0.0f, energy[n] - energy[n - 1]);
                        double bestScore = 0.0;
                        int bestLag = 0;
                        for (int lag = 33; lag <= 100 && lag < (int) onset.size(); ++lag)
                        {
                            double score = 0.0;
                            for (int n = lag; n < (int) onset.size(); ++n)
                                score += onset[(size_t) n] * onset[(size_t) (n - lag)];
                            if (score > bestScore) { bestScore = score; bestLag = lag; }
                        }
                        if (bestLag > 0 && bestScore > 0.0001)
                            estimatedBpm = 6000.0 / bestLag;
                    }

                    transports[index].stop();
                    transports[index].setSource(nullptr);
                    sources[index].reset();
                    const auto rate = reader->sampleRate;
                    sources[index] = std::make_unique<juce::AudioFormatReaderSource>(reader.release(), true);
                    transports[index].setSource(sources[index].get(), 0, nullptr, rate);
                    resamplers[index]->setResamplingRatio(1.0);
                    cueTimes[index].fill(-1.0);
                    loop[index].setToggleState(false, juce::dontSendNotification);
                    loopStart[index] = loopEnd[index] = 0.0;
                    waveform[index].setPeaks(peaks);
                    baseBpm[index] = estimatedBpm;
                    deckBpm[index] = estimatedBpm;
                    bpmLabel[index].setText(estimatedBpm > 0.0
                        ? "BPM ~" + juce::String(estimatedBpm, 1) : "BPM --",
                        juce::dontSendNotification);
                    trackName[index].setText(file.getFileName(), juce::dontSendNotification);
                    status.setText("Loaded: " + file.getFileName(), juce::dontSendNotification);
                });
        }

        std::array<std::unique_ptr<juce::FileChooser>, 4> fileChoosers;
        juce::AudioFormatManager formats;
        std::array<juce::AudioTransportSource, 4> transports;
        std::array<std::unique_ptr<juce::AudioFormatReaderSource>, 4> sources;
        std::array<std::unique_ptr<juce::ResamplingAudioSource>, 4> resamplers;
        std::array<juce::AudioBuffer<float>, 4> buffers;
        std::array<std::atomic<float>, 4> gains;
        std::array<std::array<std::atomic<float>, 3>, 4> eqGains;
        std::array<std::array<float, 2>, 4> lowStateMemory {};
        std::array<std::array<float, 2>, 4> midStateMemory {};
        std::atomic<float> masterGain { 0.85f };
        std::atomic<float> crossfade { 0.5f };
        juce::Label brand, subtitle, masterLabel, status;
        std::array<juce::Label, 4> deckTitle, trackName, levelLabel, timeLabel, bpmLabel;
        std::array<WaveformDisplay, 4> waveform;
        std::array<juce::TextButton, 4> load, play, stop, loop;
        std::array<juce::TextButton, 4> beatBack, beatForward, bpmDown, bpmUp;
        std::array<juce::TextButton, 4> syncButton, masterButton, pitchReset;
        int masterDeck = 0;
        std::array<double, 4> deckBpm {{ 0.0, 0.0, 0.0, 0.0 }};
        std::array<double, 4> baseBpm {{ 0.0, 0.0, 0.0, 0.0 }};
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
