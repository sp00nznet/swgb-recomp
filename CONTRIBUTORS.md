# Contributors

Thank you to everyone who has contributed code, fixes, testing, or a hard-won
debugging insight. This file is the canonical record of who did what; the
CHANGELOG tells the story release by release, but credit lives here.

If you've contributed and aren't listed (or a line is wrong), open a PR against
this file. We want every name right.

---

## Maintainer

### Ned Heller ([@sp00nznet](https://github.com/sp00nznet))
Project creator and maintainer. The lift driver, the host, the setup scripts,
and the pcrecomp toolkit it is built with.

---

## Contributors

### CodaLilitari ([@CodaLilitari](https://github.com/CodaLilitari))
Brought up Clone Campaigns as its own build (#8): its entry points, blitter
seeds and host calls, the staging and the checks that keep the two editions
apart, and scripted campaign and skirmish runs. Fixed the nearly black text in
both games (GDI drew with the palette of the day each surface was made), with
a native test for it, and seeded the functions the catalog drops.

### Michael4d45 ([@Michael4d45](https://github.com/Michael4d45))
Found the functions the catalog drops in both games, one of which ended the
game when a builder was told to move, and what Clone Campaigns looks for on
its disc ([fork](https://github.com/Michael4d45/swgb-recomp)).
