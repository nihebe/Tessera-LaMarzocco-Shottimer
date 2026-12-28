# Shot timer

Shows the seconds of the espresso shot that runs now. Home Assistant sends the start and the end of a shot; the screen
counts every second between them itself. After the shot its last count stays.

Made for the **Brewing start time** sensor of Home Assistant's La Marzocco integration. Any timestamp sensor works that
holds the start while something runs and is unavailable otherwise.

## Setup

1. Add the plugin to a screen and choose the sensor for **Brewing start time**.
2. Put the **Shot timer** tile on a page.
3. In the plugin's settings, **Wake the screen** lights a dimmed screen when a shot starts (off by default).

A count beyond ten minutes is taken for a shot whose end was never heard, and is not shown.
