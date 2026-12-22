# Save States

A save state is a snapshot of the whole game. It's separate from the game's own save, which is a `.sav` file.

GBC and GB games have them. DS games can too, once you [turn them on](#ds-save-states). GBA games don't yet.

## Saving and loading

Press <kbd>L</kbd> + <kbd>R</kbd> + <kbd>X</kbd> in a game and pick Save State or Load State. Choose one of the four slots, then press <kbd>A</kbd> to save or <kbd>X</kbd> to load.

Saving over a used slot asks first. Loading doesn't.

!!! warning "Loading a state can bring back an old save"

    The state includes the game's save from that moment. If the game writes its save again after you load, the older progress replaces the newer.

## The automatic state

Ejecting a GBC or GB game makes one more state, apart from your four slots. The next launch loads it and then removes it.

To start without it, hold <kbd>A</kbd> from the shelf until the game appears. The state is kept for the next launch, unless you eject and replace it.

You can turn this off for each system in [Settings](settings.md).

## DS save states

These are still experimental. Press <kbd>START</kbd> on the shelf, open Experimental Settings and set NDS States to On. The rows show up in the menu the next time you start a DS game.

A state only loads on the kind of console that made it, so one from a DS Lite won't load on a New 2DS XL. The game's own save works on both.

DS games with DSi features can't have states on a DSi or 3DS.

DS states are big and take a while to save and load. Don't turn the console off while the bar is moving.
