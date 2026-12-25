---
id: 0094
title: Lights and thin glowing outlines on sprites
status: planned
created: 2026-12-26
---

# 0094: Lights and thin glowing outlines on sprites

The user's thought, 2026-12-26: ambient occlusion (psxport 0252) needs depth and does nothing in a 2D game, but X4 could get other effects that
make it prettier, such as light falling on the sprites and small glowing outlines. Not started; it comes after defects and speed.

## Design to start from

- **Lights.** Bright things (buster shots, charge, sabre, explosions, thrusters) light the sprites and tiles near them in their colour,
  softly and only for as long as they are on screen. The port knows each object's place and kind, so a light comes from the object, not from
  guessing at bright pixels. It is added in the record rasterizer after the world layers and before the HUD, like psxport's sun shadow pass.
- **Outlines.** A thin line in a chosen colour around X, Zero, bosses and charge states, made from the sprite's own transparent edge at the output
  resolution. An object is several sprites, so the edge is taken from the whole object, never from each piece.
- Light by a sprite's shape (a lit and a dark side) needs a direction per pixel, which the art does not have. One made from the
  sprite's outline can look puffy; try it on X first and leave it out if it does.
- HUD, text, menus, movies and still pictures take nothing. In-between frames move the lights with their objects.
- Two rows in Mods (Lights, Outlines), both off by default until looked at in several stages. The light part belongs in psxport if another
  title wants it.
