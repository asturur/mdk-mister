# Add MDK SDL for Pinedra

I’d appreciate an early review of the build recipe, install rules and how the in-game video menu shares settings with Collection. In particular, is using pinned Zig inside pinedra-arm acceptable for C++20 support?

This adds Shiny Entertainment's MDK through [our public MDK SDL fork](https://github.com/asturur/mdk-sdl)
at `367cc6fc`, with the Pinedra renderer and SDL2 platform changes applied during
the build. Collection uses its existing launcher and shared driver. The game
data comes from the player's own GOG offline installer or installed copy.

The tile links to the same fork. The recipe clones it with `--no-upstream` and applies the MiSTer patches in this PR.

The installer checks all six missions. Config reads and writes MDK's saved
resolution, loads the player's picture and offers a music preview from each
mission. The installer update guard recognises the running game.

MDK uses Pinedra's first SDL2 controller for single-player play. All four face
buttons can be rebound. Start pauses the game. Start or Esc cancels rebinding.

When exactly one physical gamepad is present, MDK also reads L2, R2, L3 and R3
through read-only Linux input queries to cover missing MiSTer assignments.
With multiple physical pads, MDK relies on Pinedra alone. I'd welcome feedback
on whether to keep this fallback or rely on MiSTer's per-core mapping.

## Verification

- All 12 host tests passed, including a mixed-case MDK install, incomplete
  mission data and a saved-resolution round trip.
- Built the ARM title with runtime 0.5.81 and linked the ARM Config executable.
  Checked the launcher in an ARMv7 container. Confirmed both data layouts give
  the same 71-file plan and checked artwork decoding and six music entries.
- Local secret scan and prohibited-file checks passed.
- The ARM menu test saved simulated B, L2, R2, L3 and R3 assignments and
  checked that only Start paused among the tested buttons. On MiSTer the
  reader detected a USB DualShock 4 alongside a virtual pad and read the
  controls at rest. Physical presses in MDK still need testing.
- Hardware testing is pending. On a DE10-Nano with Pinedra 1.6.3 and driver
  0.5.81 the board restarted before the first frame could be verified.
  The cause is unknown. Keep this PR in draft until the hardware retest.

## Remaining checks

- [ ] Install and launch from Collection, return to the menu and resume.
- [ ] Check the sixth mission from New Game, HDMI resolution and cap changes,
      controller input, saves, music playback and 480i on CRT.
- [ ] Report the tested build and Pinedra versions, pass CI and obtain maintainer review.
