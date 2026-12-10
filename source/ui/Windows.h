#pragma once

#include "Controls.h"
#include "PluginLookAndFeel.h"
#include "Style.h"

#include <juce_gui_extra/juce_gui_extra.h>   // the colour picker

#include <functional>
#include <memory>
#include <vector>

/**
    The windows the plugin opens over itself -- About, the theme editor, and every question it
    asks -- drawn as the page is drawn, so a window reads as more of the plugin and not as a
    dialog about it.

    **Every window is one frame.** At the top, the toolbar's masthead: the house mark, a hairline,
    the product's name in Inter ExtraBold spaced capitals, and a rule under it. Under that, the
    page: `phPage`, ten pixels in from the window's edges, its contents `Space::outer` in. On the
    page, the window's section title in the page's section face ("ABOUT", "THEME") with anything
    it reports on the same line at the right, then the window's own content, then a footer of
    buttons at the bottom right.

    **A button is a square of `phControl` with its words in capitals**, as the toolbar's are. The
    one Return would press is a step lighter, `phTrack`, with its words in ink; the others carry
    theirs in the secondary grey. Neither is filled with the accent: on the page the accent says
    what is selected or being touched, and a button is neither until it is pressed.

    **Editable and information are drawn differently**, as on the page: a value that can be typed
    is a field with a rule round it; a figure the window only reports is plain mono text.

    The native title bar is kept: dragging, closing and the window menu behave as every other
    window on the machine does, which a plugin's own title bar never quite manages.

    This file is the same in every plugin wearing this look (AURA and PHONICS) and depends on
    nothing either does not have -- `Style`, `Controls`' fields and headings, `PluginLookAndFeel`
    and the `ph*` roles -- so it can move into CelineUI as it is, replacing the kit's `AboutPanel`
    and `ThemePanel`, when the look does.
*/
namespace Ui
{
    //==========================================================================
    /** A window's button: a square of the control grey, its words in capitals. `primary` is the
        one Return presses, drawn a step lighter with its words in ink. */
    class WindowButton : public juce::Button
    {
    public:
        WindowButton (const juce::String& words, bool primary = false);

        void setPrimary (bool shouldBePrimary);
        bool isPrimary() const noexcept { return primary; }

        /** As wide as its words need, and never narrower than a short word's button. */
        int idealWidth() const;

        void paintButton (juce::Graphics&, bool hovered, bool down) override;

        static constexpr int height = 24;

    private:
        bool primary = false;
    };

    //==========================================================================
    /** What every window holds: the masthead, the page, the section title and the footer. A
        window's content derives from this, lays itself out in `layoutContent` and paints in
        `paintContent`; the frame round it is drawn here. */
    class WindowPage : public juce::Component
    {
    public:
        explicit WindowPage (const juce::String& sectionTitle);
        ~WindowPage() override;

        /** Asked before the window closes, by every way out -- the footer, Escape and the title
            bar's own button. Calls back with true to close. The default always closes. */
        virtual void confirmClose (std::function<void (bool)> decided) { decided (true); }

        /** Closes the window this page is in, through `confirmClose`. */
        void closeWindow();

        void paint (juce::Graphics&) override;
        void resized() override;
        void lookAndFeelChanged() override;

        /** Return presses the primary button. */
        bool keyPressed (const juce::KeyPress&) override;

        /** The masthead's height, the toolbar's. */
        static int mastheadHeight();

        /** The window's height for content of `contentHeight`, and its width for content of
            `contentWidth`: what the frame adds round it. */
        static int heightFor (int contentHeight);
        static int widthFor (int contentWidth);

    protected:
        /** A button in the footer, placed right to left in the order they are added, so the
            first added is the rightmost. */
        WindowButton& addFooterButton (const juce::String& words, bool primary, std::function<void()> onClick);

        /** Something reported beside the section title, in the label grey, or in ink when it
            wants noticing. */
        void setAside (const juce::String& words, bool emphasised = false);

        /** Lays the content out in `area`, which is inside the page, under the section title
            and over the footer. `footerLeft` is what the buttons leave of the footer's row. */
        virtual void layoutContent (juce::Rectangle<int> area, juce::Rectangle<int> footerLeft) = 0;

        /** Paints whatever the content draws itself, over the page. */
        virtual void paintContent (juce::Graphics&) {}

    private:
        juce::String sectionTitle, aside;
        bool asideEmphasised = false;

        std::vector<std::unique_ptr<WindowButton>> footer;

        // Re-read and re-tinted whenever the ink it was tinted with is no longer the ink in force:
        // tinting writes the colour into the drawable, so it is a snapshot otherwise.
        std::unique_ptr<juce::Drawable> logo;
        juce::Colour logoInk;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WindowPage)
    };

    //==========================================================================
    /** A question, or a thing to know: a few lines of words and a row of answers, the first of
        them the one Return presses. */
    class PromptPage : public WindowPage
    {
    public:
        PromptPage (const juce::String& title, const juce::String& message, const juce::StringArray& choices);

        /** The index of the answer chosen, or -1 when the window was closed without one. */
        std::function<void (int)> onChoice;

        /** Closing the window is an answer too: -1. */
        void confirmClose (std::function<void (bool)> decided) override;

        static constexpr int width = 460;

    protected:
        void layoutContent (juce::Rectangle<int>, juce::Rectangle<int>) override;
        void paintContent (juce::Graphics&) override;

    private:
        juce::TextLayout layoutMessage (float width) const;
        void choose (int);

        juce::String message;
        juce::Rectangle<int> messageArea;
        bool answered = false;
    };

    //==========================================================================
    /** What this is, which build, who made it and under what terms. Inside a host this is the only
        route to the licence notice, so it carries the whole thing rather than a trimmed summary. */
    class AboutPage : public WindowPage
    {
    public:
        AboutPage();

        enum { defaultWidth = 880, defaultHeight = 600, minimumWidth = 820, minimumHeight = 480 };

    protected:
        void layoutContent (juce::Rectangle<int>, juce::Rectangle<int>) override;
        void paintContent (juce::Graphics&) override;
        void lookAndFeelChanged() override;

    private:
        void applyColours();

        struct Readout { juce::String label, value; };
        std::vector<Readout> build, maker;

        juce::Rectangle<int> buildArea, makerArea, noticesHeading;

        // Other people's marks, shown as supplied.
        struct Mark { std::unique_ptr<juce::Drawable> art; juce::Rectangle<int> bounds; };
        std::vector<Mark> marks;

        juce::TextEditor notices;
    };

    //==========================================================================
    /** The theme editor: every colour the interface uses, in the groups `ThemeRoles.h` puts them
        in, and a file to carry them between machines. Live: a colour changed here reaches the
        window behind it on the next repaint, so there is no Apply to forget. Nothing is written
        until SAVE. */
    class ThemePage : public WindowPage,
                      private juce::ChangeListener
    {
    public:
        ThemePage();
        ~ThemePage() override;

        enum { fixedWidth = 560, defaultHeight = 720, minimumHeight = 460, maximumHeight = 1600 };

        /** Asks first if there are colours that have not been saved. */
        void confirmClose (std::function<void (bool)> decided) override;

    protected:
        void layoutContent (juce::Rectangle<int>, juce::Rectangle<int>) override;

    private:
        class Row;
        class List;

        void openPickerFor (Celine::Theme::Role, juce::Rectangle<int> swatchOnScreen);
        void importTheme();
        void exportTheme();
        bool saveTheme();
        void resetTheme();

        void refreshRows();
        void report (const juce::String& message);
        void changeListenerCallback (juce::ChangeBroadcaster*) override;

        std::unique_ptr<List> list;
        juce::Viewport scroller;

        WindowButton* saveButton = nullptr;

        Celine::Theme::Role picking = Celine::Theme::Role::count;
        juce::Component::SafePointer<juce::CallOutBox> picker;
        std::unique_ptr<juce::FileChooser> chooser;

        // The picker is a desktop window of its own and inherits no look; it borrows this one.
        PluginLookAndFeel pickerLook;

        /** True while this page is the one writing to the palette, so its own change does not
            send it round rebuilding the rows it has just edited. */
        bool editing = false;

        friend class Row;
    };

    //==========================================================================
    /** Opens `page` in a window of its own, titled `title` in the title bar, centred on
        `around`. Self-deleting; every way out goes through the page's `confirmClose`. A window
        that can be resized is given its limits by the caller. */
    juce::DocumentWindow* openWindow (const juce::String& title, std::unique_ptr<WindowPage> page,
                                      juce::Component* around, bool resizable);

    void showAboutWindow (juce::Component* around);
    void showThemeWindow (juce::Component* around);

    /** A question with `choices` for answers, the first the one Return presses. `onChoice` is
        called with the index chosen, or -1 when the window is closed without an answer. */
    juce::DocumentWindow* showPrompt (juce::Component* around, const juce::String& windowTitle,
                                      const juce::String& sectionTitle, const juce::String& message,
                                      const juce::StringArray& choices, std::function<void (int)> onChoice = {});
}
