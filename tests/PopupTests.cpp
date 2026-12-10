#include "helpers/test_helpers.h"

#include <ui/ExportPanel.h>
#include <ui/PluginLookAndFeel.h>

#include <catch2/catch_test_macros.hpp>

/*
    The export call-out, rendered in the look its window gives it and written out as a picture to
    look at. LEAN's own windows -- About, the theme editor, the prompts -- are rendered by the kit's
    tests (CelineUI/tests/Lean/WindowTests.cpp).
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

TEST_CASE ("The export call-out draws in the page's look", "[ui][windows]")
{
    Shown<ExportPanel> panel (false);
    WARN (save (render (panel.page), "window-export.png").getFullPathName());
}
