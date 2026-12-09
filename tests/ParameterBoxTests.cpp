#include "helpers/test_helpers.h"
#include "ui/Controls.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

namespace
{
    // Opens the box for typing, types, and ends it with Return or Escape.
    void typeInto (Ui::ParameterBox& box, const juce::String& text, bool keep = true)
    {
        box.beginTyping();
        REQUIRE (box.isTyping());

        auto* editor = dynamic_cast<juce::TextEditor*> (box.getChildComponent (0));
        REQUIRE (editor != nullptr);

        editor->setText (text, false);

        if (keep)
            editor->onReturnKey();
        else
            editor->onEscapeKey();

        CHECK_FALSE (box.isTyping());
    }
}

TEST_CASE ("A value field takes a typed value", "[ui][parameterbox]")
{
    PluginProcessor plugin;
    auto& apvts = plugin.getAPVTS();

    auto& amount = *apvts.getParameter (ParamID::amount);
    auto& smoothing = *apvts.getParameter (ParamID::smoothing);

    Ui::ParameterBox amountBox (amount, "%");
    Ui::ParameterBox smoothingBox (smoothing, "oct");
    amountBox.setBounds (0, 0, 120, 20);
    smoothingBox.setBounds (0, 0, 120, 20);

    SECTION ("in the parameter's own words, unit or not")
    {
        typeInto (amountBox, "-40");
        CHECK (amount.convertFrom0to1 (amount.getValue()) == Catch::Approx (-0.4f).margin (1e-4));

        typeInto (amountBox, "+25 %");
        CHECK (amount.convertFrom0to1 (amount.getValue()) == Catch::Approx (0.25f).margin (1e-4));

        typeInto (smoothingBox, "0.5 oct");
        CHECK (smoothing.convertFrom0to1 (smoothing.getValue()) == Catch::Approx (0.5f).margin (1e-3));

        typeInto (smoothingBox, "off");
        CHECK (smoothing.getValue() == Catch::Approx (0.0f).margin (1e-6));
    }

    SECTION ("clamped to the range")
    {
        typeInto (amountBox, "500");
        CHECK (amount.getValue() == Catch::Approx (1.0f));
    }

    SECTION ("and left alone by Escape or by text that is not a value")
    {
        const auto before = amount.getValue();

        typeInto (amountBox, "-80", false);
        CHECK (amount.getValue() == Catch::Approx (before));

        typeInto (amountBox, "loud");
        CHECK (amount.getValue() == Catch::Approx (before));
    }

    // The editors are deleted on the message loop once their own handlers have unwound.
    juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
}
