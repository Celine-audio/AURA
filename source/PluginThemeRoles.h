#pragma once

#include <CelineUI/Lean/LeanThemeRoles.h>

/*
    AURA's own themeable colours, added to the house list in CelineUI/ThemeRoles.h.

    Two families. The first is LEAN's (CelineUI/Lean/LeanThemeRoles.h): the neutral greys the
    page is drawn in, listed in the theme editor under Page. Every LEAN plugin has the same
    ones, so a theme written in any of them loads into the others and moves the same greys.

    The second is what only this plugin draws.

    The curve colours are the clearest case there is: the whole window is a comparison
    between two spectra and the correction between them, so telling those three apart
    *is* the plugin. They are chosen as a set, and the set is the point: blue and red are
    what mix to violet, so the colour of the thing the plugin builds says where it came
    from. A theme is free to break that; the shipped values keep it.

    The fourth is the one state only this plugin has: a match that no longer reflects what
    has been learned since. Orange rather than the house's red, because red here already
    means "armed, capturing now" and the two would read as the same thing.

    The band furniture is here for the same reason: only this plugin draws a *band* on its
    graph, a stretch of the spectrum with two edges you take hold of and move.

    Capture is the last. Only this plugin listens and keeps what it hears.

    See CelineUI/ThemeRoles.h for the shape of an entry and for the warning about renaming.
*/
#define CELINE_PLUGIN_THEME_ROLES(X)                                                    \
    CELINE_LEAN_THEME_ROLES (X, "Page")                                                 \
                                                                                        \
    X (current,    "Current signal",    "Curves", 0xff4fc9e8)                           \
    X (reference,  "Reference",         "Curves", 0xfff2545b)                           \
    X (correction, "Correction",        "Curves", 0xff9761dc)                           \
    X (stale,      "Match out of date", "Curves", 0xffe8913f)                           \
                                                                                        \
    X (graphLine,  "Band edge",         "Band",   0xff8a8a8a)                           \
    X (graphShade, "Outside the band",  "Band",   0xff0a0a0a)                           \
                                                                                        \
    X (record,     "Recording",         "Capture", 0xffff3b6b)

/** LEAN's values for the house's shared roles, so the kit's drawing wears the page's greys. */
#define CELINE_PLUGIN_SHARED_ROLE_VALUES(X) CELINE_LEAN_SHARED_ROLE_VALUES (X)
