# Screen Switcher

A small Windows app for switching between a monitor and an LG TV.

![The switcher, shown with sample screens](docs/switcher.png)

> **For LG TVs only.** Turning the TV on and picking the right input uses LG's own system (webOS). Other TV brands are not supported.

- **Monitor only, TV only, or both** (with either one as the main screen)
- Shows what's on each screen, the refresh rate, picture size and HDR
- A small label on the taskbar showing what's on, such as "Monitor · 240 Hz". Drag it sideways to move it, or turn it off in Settings
- Hotkeys you can change, and an icon at the bottom right of the screen
- Turns the LG TV on by itself before switching
- Sizes itself to fit the screen it is on

## Will it work with my setup?
Made for **one monitor and one LG TV** connected to the same Windows PC.

- Any monitor should work. The app reads its size and refresh rate by itself.
- **Three or more screens:** not properly supported yet. The app uses one monitor and one TV, and switching turns the other screens off.
- Tested on real hardware with one setup so far, so please report anything odd.

## Use it
**[Download ScreenSwitcher.exe](https://github.com/picu555/screen-switcher/raw/main/download/ScreenSwitcher.exe)** and open it. Settings opens the first time.
Windows may show a warning because the app is new and unsigned.

| Keys | What they do |
|---|---|
| Ctrl + Alt + S | Open the switcher. Press again to move to the next choice, then stop to switch |
| Ctrl + Alt + M | Rescue: bring the monitor back |

Right-click the icon at the bottom right for Settings and Quit.

## Remove it
Turn off "Start with my computer" in Settings, choose Quit from the icon, then delete the file.
Your settings are kept in `%LOCALAPPDATA%\ScreenSwitcher`. That file has the TV's connection key, so don't share it.

## Build it
On Linux with `g++-mingw-w64-x86-64-posix`: run `./build.sh`. Add `--demo` when opening the app to try it with pretend screens.

The TV pairing message comes from [lgtv2](https://github.com/hobbyquaker/lgtv2) (MIT licence, see `third-party/lgtv2-LICENSE.txt`).
