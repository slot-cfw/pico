# Playing Games

## Inserting a cart

Press <kbd>A</kbd> on a cart, or tap it. DS games show a loading bar before they start.

Before a game starts, slot pico copies its save to `_slot/backups/`. It keeps the two latest versions of each save.

## Ejecting

Hold <kbd>L</kbd> + <kbd>R</kbd> + <kbd>Y</kbd> to eject and go back to the shelf. It works on every system, apart from [a few DS games](#games-that-cant-eject).

On GBC and GB, slot pico makes a save state on the way out and picks up from it next time. You can turn that off in [Settings](settings.md).

!!! warning "Save inside DS and GBA games before you eject"

    They don't make a save state when you eject. If you've turned on [DS save states](save-states.md#ds-save-states), you can also pick Save State from the menu first.

## Games that can't eject

DS games with DSi features, such as Pokémon Black and White, can't be ejected. Neither can a few others.

slot pico tells you before one starts for the first time. To leave it, save your game and turn the console off.

## The in-game menu

Press <kbd>L</kbd> + <kbd>R</kbd> + <kbd>X</kbd> in a DS, GBC or GB game. The game pauses on the top screen.

| Row | Does | DS | GBC and GB |
| --- | --- | --- | --- |
| Resume | Back to the game. <kbd>B</kbd> does the same | Yes | Yes |
| Save State | Opens the [save slots](save-states.md) | [If turned on](save-states.md#ds-save-states) | Yes |
| Load State | Opens the save slots | If turned on | Yes |
| Reset Game | Restarts the game, after asking | Yes | Yes |
| Exit Game | Ejects the cart | Yes | Yes |

DS games that can't eject don't have Reset Game or Exit Game.

GBA games don't have the menu yet.
