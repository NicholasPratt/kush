#include "CouchView.h"
#include "../Model/AppIdentity.h"
#include <juce_gui_extra/juce_gui_extra.h>

class KushApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override
    {
        const auto args = getCommandLineParameters();
        return args.contains("PluginScan") || args.contains("--snapshots");
    }

    void initialise(const juce::String& commandLine) override
    {
        if (te::PluginManager::startChildProcessPluginScan(commandLine))
            return;
        const auto args = getCommandLineParameterArray();
        if (const int i = args.indexOf("--snapshots"); i >= 0 && i + 1 < args.size())
        {
            writeSnapshots(juce::File::getCurrentWorkingDirectory().getChildFile(args[i + 1].unquoted()));
            quit();
            return;
        }
        window = std::make_unique<Window>();
        window->setFullScreenMode(args.contains("--fullscreen") || window->view().getSession().getSetting("KushFullScreen", "0") == "1");
    }

    void shutdown() override { window = nullptr; }

    void systemRequestedQuit() override
    {
        if (window != nullptr)
        {
            auto& session = window->view().getSession();
            juce::String error;
            if (session.needsSaving() && !session.save(error))
            {
                window->view().getCouch().say("Couldn't save, so still here: " + error);
                return;
            }
        }
        quit();
    }

private:
    class Window : public juce::DocumentWindow
    {
    public:
        Window() : DocumentWindow("Kush", juce::Colours::black, DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar(true);
            setContentOwned(new Kush::CouchView(), true);
            setResizable(true, true);
            setResizeLimits(854, 480, 10000, 10000);
            centreWithSize(getWidth(), getHeight());
            view().getCouch().onQuit = [] { JUCEApplication::getInstance()->systemRequestedQuit(); };
            view().getCouch().onToggleFullScreen = [this]
            {
                const bool full = juce::Desktop::getInstance().getKioskModeComponent() == nullptr;
                view().getSession().setSetting("KushFullScreen", full ? "1" : "0");
                setFullScreenMode(full);
            };
            setVisible(true);
            view().grabKeyboardFocus();
        }
        ~Window() override { setFullScreenMode(false); }

        Kush::CouchView& view() { return *static_cast<Kush::CouchView*>(getContentComponent()); }
        void setFullScreenMode(bool full)
        {
            auto& desktop = juce::Desktop::getInstance();
            if (full != (desktop.getKioskModeComponent() != nullptr))
                desktop.setKioskModeComponent(full ? this : nullptr, false);
        }
        void closeButtonPressed() override { JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    /** Dev aid: --snapshots <folder> draws each page to a PNG, using none of your songs or settings. */
    static void writeSnapshots(const juce::File& folder)
    {
        AppIdentity::testRoot() = juce::File::createTempFile("kush-snapshots");
        folder.createDirectory();
        {
            using namespace Kush;
            CouchView view;
            auto& couch = view.getCouch();
            const auto tap = [&](Button b) { couch.button(b, true); couch.button(b, false); };
            const auto write = [&](const juce::String& name)
            {
                couch.tick(5.0, {});   // lets messages fade
                const auto file = folder.getChildFile(name + ".png");
                file.deleteFile();
                juce::FileOutputStream stream(file);
                juce::PNGImageFormat().writeImageToStream(view.createComponentSnapshot(view.getLocalBounds()), stream);
            };
            juce::Random random(7);
            view.getSession().edit([&](Groove& g)
            {
                for (const int s : { 0, 1, 2, 3, 4 })
                    for (int t = 0; t < kTracks; ++t)
                        if ((s != 0 || t > 2) && random.nextInt(5) < 1 + s)
                            g.scenes[(size_t) s].patterns[(size_t) t] = rollOne(roleOf(t), g.key, s == 3 ? 32 : 16, random);
                g.scenes[1].repeats = 4;
                g.scenes[3].repeats = 2;
            });
            tap(Button::Right);
            write("1-scenes");
            tap(Button::RT);
            write("2-steps-drums");
            tap(Button::RB); tap(Button::RB);
            write("2-steps-notes");
            tap(Button::RT);
            write("3-jam");
            tap(Button::RT);
            for (int i = 0; i < 2; ++i) tap(Button::Down);
            write("4-sound");
            tap(Button::RT);
            write("5-mix");
            tap(Button::Back);
            write("6-menu");
        }
        AppIdentity::testRoot().deleteRecursively();
    }

    std::unique_ptr<Window> window;
};

START_JUCE_APPLICATION(KushApplication)
