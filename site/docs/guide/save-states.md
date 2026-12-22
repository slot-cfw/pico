# Save States

A save state is a snapshot of the whole game at one moment. It's separate from the game's own save, which lives in a `.sav` file.

## Which games have them

| System | Save states |
| --- | --- |
| DS | Experimental, and off until you [turn them on](#ds-save-states) |
| GBA | Not yet |
| GBC and GB | Yes |

## DS save states

DS states work, but they're still being tested. To turn them on:

1. Press <kbd>START</kbd> on the shelf and open Experimental Settings.
2. Set NDS States to On.
3. Start a DS game. Its menu now has Save State and Load State.

**A state only loads on the kind of console that made it.** One from a DS Lite won't load on a New 2DS XL, and the menu says so if you try. The game's own save isn't tied to a console.

**Games in DSi mode can't have states.** On a DSi or 3DS, that's any game with DSi features. Save State and Load State stay out of the menu for those.

Turning the setting off hides the rows again but keeps the states you've made.

## Saving and loading

Press <kbd>L</kbd> + <kbd>R</kbd> + <kbd>X</kbd> in a game and pick Save State or Load State.

Each game has four slots. A used slot shows a picture, the date and the time.

| Button | Does |
| --- | --- |
| D-pad | Choose a slot |
| <kbd>A</kbd> | Save to it, on the Save State page |
| <kbd>X</kbd> | Load it, on the Load State page |
| <kbd>B</kbd> | Go back |

Saving over a used slot asks first. Loading doesn't, which is why it has its own button.

DS states are big, so they take a while to save and load. Don't turn the console off while the bar is moving.

!!! warning "Loading a state can bring back an old save"

    The state includes the game's save from that moment. If the game writes its save again after you load, the older progress replaces the newer.

## The automatic state

Ejecting a GBC or GB game makes one more state, apart from your four slots. The next launch loads it and then removes it.

To start without it, hold <kbd>A</kbd> from the shelf until the game appears. The state isn't deleted, so it loads on the next launch unless ejecting has replaced it.

Turn it off per system in [Settings](settings.md). DS games don't have one.
