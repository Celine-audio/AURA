#pragma once

#include <CelineUI/Lean/LookAndFeel.h>

/**
    AURA's look for everything JUCE draws for it -- menus, fields, buttons, scrollbars, tooltips,
    call-outs -- which is LEAN's (CelineUI/Lean/LookAndFeel.h), unchanged. The kit reaches this
    class by name for the windows it opens, so anything only AURA were to draw differently would
    be overridden here.
*/
class PluginLookAndFeel : public Celine::Lean::LeanLookAndFeel
{
};
