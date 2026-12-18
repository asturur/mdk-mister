# MDK SDL source backup

`mdk-sdl/` is a pristine export of the engine and its MiSTer build inputs from
[nautilusbits/mdk-sdl at 367cc6fc](https://github.com/nautilusbits/mdk-sdl/tree/367cc6fcddf34de3195a0ece71a010deb06820fd).
The full commit ID and the Git tree ID of this subset are in [versions.sh](../scripts/versions.sh).
The upstream licence and third-party notices are preserved. No retail data is needed to restore it.

This snapshot contains all of `src/`, the build helpers, tests, shaders, the embedded icon
and the libraries needed by this port. It omits the separate SDL3 tree, desktop SDL binaries,
Android packaging, screenshots and unrelated media. MiSTer uses Pinedra's SDL2.

To recover the working engine without fetching it, start from a clean checkout and run
`bash scripts/restore-mdk.sh`. This verifies the tree, creates a local base commit in
`mdk-sdl/`, applies the port changes and verifies the result. It refuses to overwrite an
existing checkout. To also fetch the remaining Pinedra dependencies and SDK use
`bash scripts/setup.sh --snapshot`. The usual setup still fetches the official sources.

To reproduce the snapshot in an empty directory from the official checkout, from the repo root run

```bash
source scripts/versions.sh
dest=$(mktemp -d)
git -C mdk-sdl archive "$MDK_REV" src cmake tools tests third_party/{miniz,libdeflate,nlohmann,doctest} \
    shaders assets/icon.png CMakeLists.txt LICENSE README.md build.sh | tar -xf - -C "$dest"
diff -qr upstream/mdk-sdl "$dest"
```

Keep edits in the working checkout and export them to the patch. Only update this directory
when moving the official pin. Keep it out of the Pinedra Collection contribution.
