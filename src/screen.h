// What the screen shows: the legends of the four keys down the left edge, and one
// vertical bar per fader of a page, with its name and level.
#pragma once
#include <stdint.h>
#include "icons.h"
#include "lcd.h"
#include "mixer.h"

class Screen {
public:
    // Shown as the value of a fader that is off.
    static constexpr char OFF_TEXT[] = "OFF";
    // Selection frame of a bar column: gap to the column edges, which keeps
    // neighbouring columns apart, and line width, readable on the small screen.
    static constexpr int FRAME_MARGIN = 1;
    static constexpr int FRAME_LINE = 2;
    // Width of the key legends: an icon and a 5 pixel margin on each side, which
    // leaves the bars 200 pixels, five of the narrowest columns.
    static constexpr int LEGEND_W = ICON_SIZE * TEXT_SCALE + 2 * 5;
    static constexpr int BARS_W = LCD_SIZE - LEGEND_W;
    // Narrowest column of a bar: OFF_TEXT inside the selection frame.
    static constexpr int MIN_COLUMN_W =
        (sizeof(OFF_TEXT) - 1) * CHAR_W - TEXT_SCALE + 2 * (FRAME_MARGIN + FRAME_LINE);
    static constexpr uint32_t MAX_BARS = BARS_W / MIN_COLUMN_W;

    // A page has at most MAX_BARS faders. All are dimmed while the master is off.
    explicit Screen(Mixer& mixer);

    // Sets up the display and draws everything. Blocks: call before audio starts.
    void init(
        const FaderPage& page,
        uint32_t selected
    );

    void set_light(bool on);

    // Redraws at most one changed bar. False when none changed. Unmeasured: by
    // the pixel count, about 20 ms for a bar of another page, less otherwise.
    bool update(
        const FaderPage& page,
        uint32_t selected
    );

private:
    // What a bar looks like.
    struct Look {
        const Fader* fader;
        int level;
        int playing; // the level playing now, 0 when off
        bool animated; // an animation acts on this bar
        bool on;
        bool audible; // on, and the master is on
        bool selected;
        bool operator==(const Look& o) const {
            return fader == o.fader && level == o.level && playing == o.playing && animated == o.animated
                && on == o.on && audible == o.audible && selected == o.selected;
        }
    };

    void draw_legends();
    // Draws look in column i of count, over what shown_[i] says is there.
    void draw_bar(
        uint32_t i,
        uint32_t count,
        const Look& look
    );

    Mixer& mixer_;
    Look shown_[MAX_BARS] = {};
};
