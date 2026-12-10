#include "helpers/test_helpers.h"

#include <CelineUI/ThemePalette.h>
#include <ui/ExportPanel.h>
#include <ui/PluginLookAndFeel.h>
#include <ui/Windows.h>

#include <catch2/catch_test_macros.hpp>

#include <map>

/*
    The windows the plugin opens over itself, drawn without opening them: a desktop window is not
    something a test runner on a build machine can be relied on to have. Each is rendered in the
    look its window gives it, written out as a picture to look at, and held to the same rule the
    kit's ThemeReachTests holds the editor to -- every colour on it follows the theme.
*/
namespace
{
    juce::Image render (juce::Component& c)
    {
        return c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f);
    }

    juce::File save (const juce::Image& image, const juce::String& name)
    {
        const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (name);
        file.deleteFile();

        if (auto stream = std::unique_ptr<juce::FileOutputStream> (file.createOutputStream()))
            juce::PNGImageFormat().writeImageToStream (image, *stream);

        return file;
    }

    /** As ThemeReachTests moves a colour: somewhere no role ships and no two roles collide. */
    juce::Colour movedFrom (juce::Colour c)
    {
        return juce::Colour (c.getGreen(), c.getBlue(), (juce::uint8) (255 - c.getRed()));
    }

    /** The shipped colours still on screen once every role has been moved, by name. Only roles
        that cover a few pixels count: one pixel of a shipped grey is an anti-aliased edge between
        two moved ones, not a colour somebody forgot. */
    juce::StringArray stuckColours (juce::Component& c)
    {
        using namespace Celine::Theme;

        for (size_t i = 0; i < numRoles; ++i)
            palette().set ((Role) i, movedFrom (juce::Colour (info()[i].shipped)));

        palette().sendSynchronousChangeMessage();
        c.sendLookAndFeelChange();

        const auto shot = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);

        std::map<juce::uint32, int> counts;
        {
            const juce::Image::BitmapData data (shot, juce::Image::BitmapData::readOnly);

            for (int y = 0; y < shot.getHeight(); ++y)
                for (int x = 0; x < shot.getWidth(); ++x)
                    ++counts[data.getPixelColour (x, y).getARGB()];
        }

        juce::StringArray stuck;

        for (size_t i = 0; i < numRoles; ++i)
            if (auto it = counts.find (juce::Colour (info()[i].shipped).getARGB()); it != counts.end() && it->second > 20)
                stuck.add (info()[i].key);

        palette().reset();
        palette().sendSynchronousChangeMessage();

        return stuck;
    }

    /** A page in the look its window gives it. */
    template <typename Page>
    struct Shown
    {
        template <typename... Args>
        explicit Shown (Args&&... args) : page (std::forward<Args> (args)...) { page.setLookAndFeel (&look); }
        ~Shown() { page.setLookAndFeel (nullptr); }

        PluginLookAndFeel look;
        Page page;
    };
}

TEST_CASE ("The windows draw in the page's look", "[ui][windows]")
{
    SECTION ("About")
    {
        Shown<Ui::AboutPage> about;
        WARN (save (render (about.page), "window-about.png").getFullPathName());
        CHECK (stuckColours (about.page).isEmpty());
    }

    SECTION ("Theme")
    {
        Shown<Ui::ThemePage> theme;
        WARN (save (render (theme.page), "window-theme.png").getFullPathName());
        CHECK (stuckColours (theme.page).joinIntoString (", ") == "");
    }

    SECTION ("A question")
    {
        Shown<Ui::PromptPage> prompt ("Unsaved theme",
                                      "The theme has been changed and not saved. Closing without saving will discard the changes.",
                                      juce::StringArray { "Save", "Discard", "Cancel" });
        WARN (save (render (prompt.page), "window-prompt.png").getFullPathName());
        CHECK (stuckColours (prompt.page).joinIntoString (", ") == "");
    }

    SECTION ("The update question")
    {
        Shown<Ui::PromptPage> prompt ("Check for updates?",
                                      "Check for a newer version of AURA when it starts?\n\n"
                                      "You can change this later in the settings menu.",
                                      juce::StringArray { "Check for updates", "No thanks" });
        WARN (save (render (prompt.page), "window-updates.png").getFullPathName());
    }

    SECTION ("The export call-out")
    {
        Shown<ExportPanel> panel (false);
        WARN (save (render (panel.page), "window-export.png").getFullPathName());
    }
}

TEST_CASE ("A question is answered once, and closing it is an answer", "[ui][windows]")
{
    Ui::PromptPage prompt ("Question", "Words.", { "Yes", "No" });

    juce::Array<int> answers;
    prompt.onChoice = [&] (int choice) { answers.add (choice); };

    // Not in a window, so nothing closes; the page still says what was chosen, once.
    bool closed = false;
    prompt.confirmClose ([&] (bool allowed) { closed = allowed; });
    prompt.confirmClose ([&] (bool allowed) { closed = allowed; });

    CHECK (closed);
    CHECK (answers == juce::Array<int> { -1 });
}
