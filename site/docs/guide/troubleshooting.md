# Troubleshooting

## A game is missing from the shelf

- Is it unzipped? slot pico doesn't read `.zip` or `.7z`.
- Is it right in `Games/NDS`, `Games/GBA`, `Games/GBC` or `Games/GB`, and not in a subfolder?
- Does it have the right extension? See [Storage Reference](storage.md#games).

## Messages

| It says | Do this |
| --- | --- |
| No games yet | Put games in the folders it names. |
| Missing file | Put the file it names back on the card. For `_slot/GBARunner3.nds` use the [Builder](../builder.md). `_gba/bios.bin` is your own GBA BIOS. The rest are in the release zip. |
| No eject | This DS game can't be ejected. Save and turn the console off to leave it. |
| No backup | The save couldn't be copied. Check that the card isn't full. |
| Can't write to SD card | The state wasn't saved. Check that the card isn't full. |
| Can't load state | It gives the reason. If the state was created on another console, load it on the kind of console that made it. If it's damaged or from another version, try another slot. If the SD card couldn't be read, turn the console off and on. |
| State not saved | The game was busy. Go back to it, wait a moment and save again. |
| Could not start | If the path is too long, shorten the game's file name. Otherwise copy the release onto the card again. |
| No card | The SD card couldn't be read. Turn the console off, reseat the card and try again. |
| Too many games | The list doesn't fit in memory. Take some games off the card. |

## Every cart is plain

Run the `labels` tool with the card in your computer. See [Customization](customizing.md#getting-them-onto-your-ds).

## The DS menu has no Save State

DS save states are off until you turn on NDS States in Experimental Settings. If it's already on, the game is running in DSi mode, which can't have them. See [DS save states](save-states.md#ds-save-states).

## Pico Launcher opens at startup

`_picoboot.nds` is still the original. Go through [Installing](../installing.md) again.
