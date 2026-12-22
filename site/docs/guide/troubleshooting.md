# Troubleshooting

## A game is missing from the shelf

- Is it unzipped? slot pico doesn't read `.zip` or `.7z`.
- Is it in the right folder with the right extension? See [Storage Reference](storage.md#games).
- Is it in a subfolder? Move it out.

## Messages on the shelf

| It says | Do this |
| --- | --- |
| No games yet | Put games in the folders it names. |
| Missing file | Put the file it names back on the card. `GBARunner3.nds` comes from the [Builder](../builder.md) and `bios.bin` is your own GBA BIOS. The rest are in the release zip. |
| No eject | You can't eject this DS game. Save and turn the console off to leave it. |
| No backup | The save couldn't be copied. Check that the card isn't full. |
| Could not start | If the path is too long, shorten the game's file name. Otherwise copy the release onto the card again. |
| No card | Turn the console off, reseat the card and try again. |
| Too many games | The list doesn't fit in memory. Take some games off the card. |

## Messages about save states

| It says | Do this |
| --- | --- |
| Can't write to SD card | The state wasn't saved. Check that the card isn't full. |
| State not saved | The game was busy. Wait a moment and save again. |
| It was created on another console | Load it on the kind of console that made it. |
| It is damaged, or was made by another version of this menu | Try another slot. |
| The SD card could not be read | Turn the console off and on. |

## Every cart is plain

Run the `labels` tool with the card in your computer. See [Customization](customizing.md#getting-them-onto-your-ds).

## A DS game has no Save State

[Turn on DS save states](save-states.md#ds-save-states). If they're already on, the game has DSi features and can't have them.

## Pico Launcher opens at startup

`_picoboot.nds` is still the original. Go through [Installing](../installing.md) again.
