# Mega Man X4's controls

What the player does, and why each action sits where it does on keyboard, controller and touch screen. The keys are
`game/runtime/controls.cpp`; every one can be changed in the port's menu (Esc, Controls). Sources: the published button list
([psxdatacenter, SLUS-00561](https://psxdatacenter.com/games/U/M/SLUS-00561.html)) and the decomp (`player_common.c`).

## From moment to moment

X or Zero runs through a stage seen from the side. He jumps, clings to walls, dashes and shoots or slashes, most of it at once.

- **All the time:** run, jump and attack. X holds the attack to charge it while he runs, jumps and dashes, so the finger on it must be
  free of the ones on jump and dash.
- **Very often:** dash, on the ground, off a wall together with jump, and in the air. A dash lasts while the button is held.
- **Now and then:** the special weapon (X) or learned move (Zero), and changing the weapon before a boss.
- **Seldom:** the giga attack, once its meter is full; pause.

| action | button | held or tapped | with what |
|---|---|---|---|
| Jump, Confirm | Cross | held for height | running, dash, attack |
| Attack, Charge | Square | X: tapped or held and let go; Zero: tapped | everything |
| Dash | Circle | held for length | jump, attack |
| Special Weapon | Triangle | tapped, or held to charge once X has the arm for it | jump |
| Giga Attack | R2 | tapped | - |
| Next, Previous Weapon | R1, L1 | tapped | running |
| Pause, Skip | Start | tapped; held to skip talk | - |

The camera follows by itself. Menus use the directions, Cross or Start to choose and Triangle to go back.

## Keyboard

| action | keys | why there |
|---|---|---|
| Move, climb | W A S D, arrows | |
| Jump, Confirm | Space, K, Z | the thumb is free of every other action |
| Attack, Charge | J, X | held by the forefinger while the thumb jumps |
| Dash | Left Shift, L, C | the left little finger holds it beside W A S D; L lies next to K for a dash jump with one hand |
| Special Weapon | I, V | above Jump and Attack |
| Giga Attack | U, F | near, but not where a slip sets it off |
| Previous, Next Weapon | Q, E | either side of W |
| Pause, Skip | Enter, P | |
| Back | Backspace | |

Z, X, C and V are for a hand on the arrows. J, K, L, I, Q and E are where versions before had them.

## Controller

A jumps, X attacks, B dashes, Y is the special weapon, the bumpers change the weapon and Menu pauses, as on the original. **The left
trigger dashes too**, so the right thumb can hold a charge and jump during a dash. The right trigger is the giga attack, where R2 was.
The original did nothing with L2 and Select.

## Touch screen

A stick stands where the left thumb lands. Around the right thumb: Jump and Attack, large and side by side; Dash above Jump; Special Weapon above Attack; Next Weapon and the Giga Attack further in, small. Previous
Weapon is left out: Next goes round to it. A finger holds one button, so jumping with a held charge takes the forefinger too; the option
"X charges by himself" spares it. Pause and the port's menu are in the top right corner.

## The game's own button setup

The original has a screen that swaps its buttons. The port's Controls page replaces it: it does the same for keyboard, controller and
touch, and two places that swap the same buttons would make the names untrue ("Jump" would dash). The options menu has no Button setup
row any more, and the game's own map (`0x800EE430`) is kept as retail ships it before every frame. A save made with other buttons loads
with the usual ones; set them again in Controls.

## Two players

With co-op on, the second player needs a second controller, which works as the first one does. A second keyboard player gets nothing.

## The game's prompts

Prompts for Jump, Attack, Dash and the rest follow the device in use and show the first key of the action. Triangle is both Back and
Special Weapon; the game shows it only in menus, so it reads Backspace.
