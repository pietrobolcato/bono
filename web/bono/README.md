# FM-1 browser panel

The Pages workflow builds fm1-emu and the SynthKit controls from pinned upstream revisions. Each site ships the latest published firmware for its own instrument. A new release also runs the workflow. For a panel-only change, run the Pages workflow on main.

- stage.py stages one site and connects the controls to the pinned emulator. It checks the source fragments it adapts. Recheck the display, save and audio paths when updating the emulator.
- bundle.mjs resolves the SynthKit registry from a separate checkout and bundles the local dependencies, styles and licence notices. Run npm ci in this directory. The site has no runtime dependency on a component CDN.
- panel.jsx translates the FM-1 matrix, encoders, pot, display and LEDs. A cold Play waits for the end of the signature and a steady Play lamp. Check this timing if a firmware changes its boot screen. The browser listening level sits after the emulated output. Direct bypasses the added gain and peak control.
- print.js draws only the initial display. The FM-1 supplies every screen after boot.

The two instruments share the adapter. Each repository can deploy on its own. The directory name selects the instrument, release and links. Keep the catalog identifier stable for a given release so browser saves continue to work.

## Checking changes

Serve staged files over localhost or HTTPS. Test a clean session and a returning one. Click the opening screen, wait for the signature and listen past it. Check Space, Shift+Space, HOME + EDIT, a chord, a slide between notes, preset recall and dragging each dial. Verify browser mute, Direct, save and export, the enlarged screen and both phone orientations. Repeat on the public URLs after deployment.
