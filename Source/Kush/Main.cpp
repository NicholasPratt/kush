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
            Kush::writeSnapshots(juce::File::getCurrentWorkingDirectory().getChildFile(args[i + 1].unquoted()));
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
            if (session.capturing())
            {
                session.finishLoopRecording(false);
                session.stop();
            }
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
            const auto message = view().getSession().reopenLastSong();
            if (message.isNotEmpty()) view().getCouch().say(message);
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

    std::unique_ptr<Window> window;
};

START_JUCE_APPLICATION(KushApplication)
