---
id: 79
title: A state loaded while the boot movie played kept the movie's 4:3 picture
status: resolved
created: 2026-12-22
updated: 2026-12-23
---

# 0079 — A state loaded while the boot movie played kept the movie's 4:3 picture

Found 2026-12-22 while loading the reports' states: a state loaded during the opening movie ran on, but the picture stayed
4:3 because the host half of the movie cleanup still said a movie held it, and its unfinished step waited.

## Resolution

`TitleState` carries whether a movie holds the picture (section version 5; 3 and 4 still load) and puts the movie cleanup
and the music transaction back to rest after a load. Shown 2026-12-23 on the Ally: report `20261221-220723` loaded in the middle of the
boot movie plays at 16:9.
