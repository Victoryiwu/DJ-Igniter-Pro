#include <JuceHeader.h>
#include <array>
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
    class MainComponent final : public juce::AudioAppComponent
    {
    public:
        MainComponent()
        {
            formats.registerBasicFormats();
            setSize(1180, 760);
            setAudioChannels(0, 2);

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

                stop[i].setButtonText("STOP");
                stop[i].onClick = [this, i] { transports[i].stop(); };
                addAndMakeVisible(stop[i]);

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
            status.setText("Ready — load a local audio file to begin.", juce::dontSendNotification);
            status.setColour(juce::Label::textColourId, juce::Colour(0xffb8c2d1));
            addAndMakeVisible(status);
        }

        ~MainComponent() override
        {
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
                const auto gain = gains[i].load() * masterGain.load();
                const int channels = juce::jmin(info.buffer->getNumChannels(), temp.getNumChannels());
                for (int ch = 0; ch < channels; ++ch)
                    info.buffer->addFrom(ch, info.startSample, temp, ch, 0, info.numSamples, gain);
            }
        }

        void releaseResources() override
        {
            for (auto& transport : transports) transport.releaseResources();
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
            status.setBounds(footer.removeFromBottom(24));
            masterLabel.setBounds(footer.removeFromTop(24).removeFromLeft(100));
            master.setBounds(footer.removeFromTop(35).removeFromLeft(420));
            a.removeFromTop(12);
            const int gap = 18, w = (a.getWidth() - gap) / 2, h = (a.getHeight() - gap) / 2;
            for (int i = 0; i < 4; ++i)
            {
                auto r = juce::Rectangle<int>(a.getX() + (i % 2) * (w + gap), a.getY() + (i / 2) * (h + gap), w, h).reduced(18);
                deckTitle[i].setBounds(r.removeFromTop(32)); r.removeFromTop(6);
                trackName[i].setBounds(r.removeFromTop(28)); r.removeFromTop(8);
                auto controls = r.removeFromTop(34);
                load[i].setBounds(controls.removeFromLeft(112)); controls.removeFromLeft(8);
                play[i].setBounds(controls.removeFromLeft(82)); controls.removeFromLeft(8);
                stop[i].setBounds(controls.removeFromLeft(82)); r.removeFromTop(8);
                levelLabel[i].setBounds(r.removeFromTop(18)); level[i].setBounds(r.removeFromTop(28));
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
                    fileChoosers[index].reset();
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
        std::atomic<float> masterGain { 0.85f };
        juce::Label brand, subtitle, masterLabel, status;
        std::array<juce::Label, 4> deckTitle, trackName, levelLabel;
        std::array<juce::TextButton, 4> load, play, stop;
        std::array<juce::Slider, 4> level;
        juce::Slider master;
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
