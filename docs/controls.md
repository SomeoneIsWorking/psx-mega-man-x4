# Mega Man X4's controls

What the player does, and why each action sits where it does on keyboard, controller and touch screen. The keys are
`game/runtime/controls.cpp`; every one can be changed in the port's menu (Options, Controls). Sources: the published button list
([psxdatacenter, SLUS-00561](https://psxdatacenter.com/games/U/M/SLUS-00561.html)) and the decomp (`player_common.c`).

## From moment to moment

X or Zero runs through a stage seen from the side. He jumps, clings to walls, dashes and shoots or slashes, most of it at once.

- **All the time:** run, jump and attack. X holds the attack to charge it while he runs, jumps and dashes, so the finger on it must be
  free of the ones on jump and dash.
- **Very often:** dash, on the ground, off a wall together with jump, and in the air. A dash lasts while the button is held, and a jump
  out of it is a dash jump.
- **Now and then:** the X-Buster while a special weapon is chosen (X) or a learned move (Zero), and changing the weapon before a boss.
- **Seldom:** the giga attack, once its meter is full; pause.

| action | button | held or tapped | with what |
|---|---|---|---|
| Jump, Confirm | Cross | held for height | running, dash, attack |
| Attack, Charge | Square | X: tapped or held and let go; Zero: tapped | everything |
| Dash | Circle | held, most of the time | jump, attack |
| X-Buster, Learned Move | Triangle | X: the buster while a special weapon is chosen, which Attack fires; Zero: a move he has learned | jump |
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
| X-Buster, Learned Move | I, V | above Jump and Attack |
| Giga Attack | U, F | near, but not where a slip sets it off |
| Previous, Next Weapon | Q, E | either side of W |
| Pause | Esc, Enter, P | Esc also closes the pause menu |
| Skip a movie or a talk | Esc, Enter, Space | a talk ends while the key is held; A, B or Start on a controller too; the corner names Enter while one begins |
| Back | Backspace | |
| Speed Up | Tab, the key left of 1 | held, or on and off if the options say so |
| Quick Save, Quick Load | F5, F9 | apart from the game's own saves; also on the menu's Saves page |

Z, X, C and V are for a hand on the arrows. J, K, L, I, Q and E are where versions before had them.

## Controller

A jumps, X attacks, Y is the X-Buster beside a chosen special weapon, or a learned move, and Menu pauses, as on the original. **The right bumper dashes**, and so does B: a player holds the
dash nearly all the time, because a jump out of a dash goes further, and lets go only for the small wall jumps that climb faster. The
forefinger holds it while the thumb jumps, attacks and charges. What stood there moves: the triggers change the weapon, left for the previous and
right for the next, and the left bumper is the giga attack. The original did nothing with L2 and Select.

## Touch screen

A stick stands where the left thumb lands. Around the right thumb: **Dash Jump**, the largest, which presses both, with the small Jump
beside it for climbing walls; Attack above Jump and Dash above Dash Jump. A button shows only while it does something:

- X-Buster or learned move, above Attack, while a weapon other than the X-Buster is chosen, or once Zero has learned a move;
- Next Weapon, beside Pause, once X has a weapon to change to (it goes round to the ones before);
- the Giga Attack, when X has the body part and its meter is full.

Outside a stage and in the pause menu, Confirm and Back stand where Dash Jump and Jump were. A finger holds one button, so jumping with a
held charge takes the forefinger too; the option "X charges by himself" spares it.

The controls stand in the margins beside the 4:3 picture of a wide phone, and the game's gauges stay at their 4:3 place while the controls
show, so neither covers the other.

## The game's own button setup

The original has a screen that swaps its buttons. The port's Controls page replaces it: it does the same for keyboard, controller and
touch, and two places that swap the same buttons would make the names untrue ("Jump" would dash). The options menu has no Button setup
row any more, and the game's own map (`0x800EE430`) is kept as retail ships it before every frame. A save made with other buttons loads
with the usual ones; set them again in Controls.

## Two players

With co-op on, the second player needs a second controller, which works as the first one does. A second keyboard player gets nothing.

## The game's prompts

Prompts for Jump, Attack, Dash and the rest follow the device in use and show the first key of the action. Triangle is both Back and
Special Weapon; the game shows it only in menus, so it reads Backspace. All eight button pictures
are letters of the game's own font, so there are no others.
