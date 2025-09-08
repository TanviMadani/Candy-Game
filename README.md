# Candy Fall Frenzy (Web + C)

A neon-arcade mini game where you slide a bucket to catch falling candies. This repo includes:

- A classic C version (`CANDY.C`)
- A modern web version inside `web/` (HTML/CSS/JS, no build tools needed)

## Play the Web Version

1. Open the `web/` folder.
2. Double‑click `index.html` to launch in your browser.

### Recommended (serve locally)

For best results and quick reloads:

- VS Code: install "Live Server" → right‑click `web/index.html` → "Open with Live Server".
- Python (any OS):

```bash
cd web
python -m http.server 5500
# visit http://localhost:5500/
```

## Controls

- A / Left Arrow: move left
- D / Right Arrow: move right
- X: exit/pause
- R: restart (after Game Over)

## Features (Web)

- Smooth canvas gameplay and juicy POP/CRASH feedback
- Levels scale difficulty (spawn rate, speed, bucket width)
- Neon CRT presentation: scanlines, grid floor, glow
- Responsive layout and pixel fonts

## Project Structure

```
Candy-Game/
├─ CANDY.C           # Original C game source
├─ CANDY.EXE         # Built binary (Windows, if present)
└─ web/
   ├─ index.html     # Page shell + HUD
   ├─ styles.css     # Neon theme
   └─ game.js        # Canvas loop & mechanics
```

## Customize

- Difficulty: tweak `spawnIntervalMs`, `fallSpeed`, level scaling in `web/game.js`.
- Colors/Glow: edit `:root` variables in `web/styles.css`.
- Canvas size: change `width/height` on `<canvas id="game">` in `web/index.html`.

## Troubleshooting

- Blank screen: check DevTools Console for 404s; ensure all three files exist in `web/`.
- Controls not working: focus the browser tab/canvas; try A/D or Arrow keys.
- Slow performance: lower canvas resolution or reduce shadow blur in `game.js`.

