#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "$PWD/build/check-game.XXXXXX")
echo "$out"
unzip -q build/mdk-mister.zip -d "$out"
cmp "$out/mdk/core/PinedraMDK.rbf" ".tools/pinedra-sdk-0.5.81/core/Pinedra SDK.rbf"
cmp "$out/mdk/mdk-mister" build/game/mdk-mister
if LC_ALL=C grep -aEq "libcurl|curl_easy_|Real-ESRGAN|download-test|upscale-textures|upscaler_url" "$out/mdk/mdk-mister"; then
    echo "Unexpected desktop download code in MDK" >&2
    exit 1
fi
test ! -e "$out/mdk/game-data"
test ! -e "$out/Scripts"
test ! -e "$out/mdk/launcher.sh"
test "$(find "$out/_Pinedra Collection" -iname '*.mgl' | wc -l)" -eq 2
test "$(find "$out/_Pinedra Collection" -type f | wc -l)" -eq 2
test -x "$out/mdk/start-game.sh"
for profile in HDMI CRT; do
    entry="$out/_Pinedra Collection/MDK $profile.mgl"
    mode=$(echo "$profile" | tr '[:upper:]' '[:lower:]')
    grep -qF '<rbf>pinedra/config/Pinedra Collection</rbf>' "$entry"
    grep -qF "<setname same_dir=\"1\">MDK $profile</setname>" "$entry"
    grep -qxF "MDK $profile|mdk/$mode.sh" "$out/pinedra/cores.d/mdk.txt"
    test -x "$out/mdk/$mode.sh"
    grep -qF '<rbf>mdk/core/PinedraMDK</rbf>' "$out/mdk/core/$mode.mgl"
    grep -qF "<setname same_dir=\"1\">MDK $profile</setname>" "$out/mdk/core/$mode.mgl"
done
docker run --rm --ulimit core=0 --platform linux/arm/v7 --network none --tmpfs /tmp \
    -e TOUR="${TOUR:-0}" -e SEED="${SEED:-1}" -v "$out:/card:ro" -v "$PWD/build/game:/test:ro" \
    -v "${MDK_DATA_DIR:-$PWD/game-data}:/data:ro" -w /tmp \
    -e LD_LIBRARY_PATH=/card/mdk/lib -e LD_BIND_NOW=1 -e MDK_DATA_DIR=/data -e MDK_USER_DIR=/tmp/user \
    debian:bullseye-slim sh -ec '
    /test/mdk-test-pad
    /test/mdk-test-audio
    test "$(wc -c < /tmp/mono.wav)" -gt 44
    cmp /tmp/mono.wav /tmp/stereo.wav
    echo "Mono and stereo reference mixes match"
    for mode in hdmi crt; do
        /card/mdk/$mode.sh --check > /tmp/profile
        case "$mode" in
            hdmi) grep "^hdmi 800x600 " /tmp/profile ;;
            crt) grep "^crt 640x480 " /tmp/profile ;;
        esac
    done
    for mode in 640x480 720x540 800x600 960x720 640x360 960x540 1280x720; do
        MDK_HDMI_MODE=$mode PND_HZ=60 PND_VSYNC=1 /card/mdk/hdmi.sh --check > /tmp/profile
        grep "^hdmi $mode vsync=game " /tmp/profile
    done
    if MDK_HDMI_MODE=1920x1080 /card/mdk/hdmi.sh --check 2>/dev/null; then exit 1; fi
    export PND_MODE=800x600
    # Keep one settings folder across sessions to exercise the launch profiles.
    video_test() {
        timeout 60 /test/mdk-capture --hidden --original --mute --screenshot=/tmp/check.bmp "$@" > /tmp/video.log 2>&1 || { tail /tmp/video.log; exit 1; }
        grep -E "^Menu: |render target" /tmp/video.log
        grep -q "unsupported=0 dropped=0 overflow=0" /tmp/video.log
    }
    # Rebind the DS4 Cross (MiSTer B), sticks, and triggers through the actual menu.
    # Start cancels the last prompt. Keep these settings separate from the video tests.
    export MDK_USER_DIR=/tmp/pad-profile
    mkdir -p "$MDK_USER_DIR"
    printf "%s\n" pad.Jump=Y pad.Turbo=B pad.Fire=RB pad.Sniper=LB > "$MDK_USER_DIR/settings.cfg"
    pad_menu=Menu.Down@0.3,Menu.Down@0.4,Menu.Down@0.5,Menu.Accept@0.6
    jump_row=Menu.Down@0.7,Menu.Down@0.8,Menu.Accept@0.9
    bind_pad=Pad.B@1,Menu.Down@1.1,Menu.Accept@1.2,Pad.L3@1.3,Menu.Down@1.4,Menu.Accept@1.5,Pad.R3@1.6
    triggers=Menu.Down@1.7,Menu.Accept@1.8,Pad.RT@1.9,Menu.Down@2,Menu.Accept@2.1,Pad.LT@2.2
    video_test --menu --options --fps=60 --wait=3 \
        --press="$pad_menu,$jump_row,$bind_pad,$triggers,Menu.Accept@2.3,Pad.Start@2.4,Pad.B@2.6"
    for binding in Jump=B Turbo=L3 AlwaysRun=R3 Fire=RT Sniper=LT; do
        grep -Fxq "pad.$binding" "$MDK_USER_DIR/settings.cfg" || { grep "^pad" "$MDK_USER_DIR/settings.cfg"; exit 1; }
    done
    video_test --level=3 --fps=60 --wait=1.6 --press=Pad.B@0.6,Pad.L3@0.8,Pad.R3@1,Pad.LT@1.2,Pad.RT@1.4
    if grep -q "^Menu: Resume" /tmp/video.log; then exit 1; fi
    video_test --level=3 --fps=60 --wait=1.6 --press=Pad.Start@0.8,Pad.Start@1.2
    grep -q "^Menu: Resume" /tmp/video.log
    export MDK_USER_DIR=/tmp/user
    # Capture while the three projectile cameras and the clip are on screen.
    video_test --level=3 --at=0,120,138.2,75.5 --sniper=1,9 --fire --trace --fps=60 --wait=1.9
    for slot in 0 1 2; do
        grep -q "^blend round 1[.]900 $slot " /tmp/video.log
    done
    video_test --menu --options --press=Menu.Accept@0.3,Menu.Right@0.5,Menu.Right@0.6,Menu.Right@0.7,Menu.Right@0.8,Menu.Right@0.9,Menu.Right@1,Menu.Down@1.2,Menu.Accept@1.4,Menu.Down@1.5,Menu.Right@1.6,Menu.Down@1.8,Menu.Right@2,Menu.Down@2.2,Menu.Accept@2.4 --wait=2.7
    grep -Fqx "Menu: Resolution: 800x600 (4:3) | FPS cap: 60 | HUD scale: 1x | Bilinear: Off | Mipmaps: Off | MSAA: On | Back" /tmp/video.log
    for size in 800x600 960x720 640x360 960x540 1280x720 640x480 720x540; do
        grep -q "render target $size," /tmp/video.log
    done
    grep -qx "exclusive_size=720x540" "$MDK_USER_DIR/settings.cfg"
    grep -qx "frame_limit=30" "$MDK_USER_DIR/settings.cfg"
    grep -qx "hud_scale=2" "$MDK_USER_DIR/settings.cfg"
    grep -qx "bilinear=True" "$MDK_USER_DIR/settings.cfg"
    grep -qx "mipmaps=True" "$MDK_USER_DIR/settings.cfg"
    MDK_HDMI_MODE=800x600 video_test --menu --wait=0.5
    grep -q "render target 800x600" /tmp/video.log
    video_test --level=3 --wait=4 --press=Menu.Back@1,Menu.Down@1.2,Menu.Down@1.3,Menu.Accept@1.4,Menu.Accept@1.6,Menu.Left@1.8,Menu.Left@1.9,Menu.Left@2,Menu.Down@2.2,Menu.Down@2.4,Menu.Down@2.6,Menu.Left@2.8,Menu.Back@3,Menu.Back@3.2,Menu.Back@3.4
    grep -Fqx "Menu: Resolution: 720x540 (4:3) | FPS cap: 30 | HUD scale: 2x | Bilinear: On | Mipmaps: On | MSAA: On | Back" /tmp/video.log
    grep -q "render target 960x540" /tmp/video.log
    grep -qx "exclusive_size=960x540" "$MDK_USER_DIR/settings.cfg"
    MDK_PROFILE=crt PND_MODE=640x480 video_test --menu --options --press=Menu.Accept@0.3,Menu.Right@0.5,Menu.Down@0.6,Menu.Left@0.7,Menu.Down@0.9,Menu.Down@1.1,Menu.Accept@1.3 --wait=1.6
    grep -Fqx "Menu: CRT: 640x480 (fixed) | FPS cap: 30 | HUD scale: 2x | Bilinear: Off | Mipmaps: On | MSAA: On | Back" /tmp/video.log
    grep -q "render target 640x480" /tmp/video.log
    grep -qx "exclusive_size=960x540" "$MDK_USER_DIR/settings.cfg"
    grep -qx "frame_limit=60" "$MDK_USER_DIR/settings.cfg"
    grep -qx "hud_scale=1" "$MDK_USER_DIR/settings.cfg"
    grep -qx "bilinear=False" "$MDK_USER_DIR/settings.cfg"
    grep -qx "mipmaps=False" "$MDK_USER_DIR/settings.cfg"
    printf "bilinear=bad\nmipmaps=invalid\nhud_scale=1.5\nhud_scale=0\nhud_scale=999\n" >> "$MDK_USER_DIR/settings.cfg"
    video_test --menu --options --press=Menu.Accept@0.3 --wait=0.6
    grep -Fqx "Menu: Resolution: 960x540 (16:9) | FPS cap: 60 | HUD scale: 1x | Bilinear: Off | Mipmaps: Off | MSAA: On | Back" /tmp/video.log
    # Switch MSAA off in Video, then back on while paused after a relaunch.
    video_test --menu --options --wait=2 --press=Menu.Accept@0.3,Menu.Down@0.5,Menu.Down@0.7,Menu.Down@0.9,Menu.Down@1.1,Menu.Down@1.3,Menu.Accept@1.5
    grep -q "MSAA off," /tmp/video.log
    grep -qx "antialiasing=Off" "$MDK_USER_DIR/settings.cfg"
    video_test --level=3 --wait=4 --press=Menu.Back@1,Menu.Down@1.2,Menu.Down@1.3,Menu.Accept@1.4,Menu.Accept@1.6,Menu.Down@1.8,Menu.Down@2,Menu.Down@2.2,Menu.Down@2.4,Menu.Down@2.6,Menu.Right@2.8,Menu.Back@3,Menu.Back@3.2,Menu.Back@3.4
    grep -Fq "MSAA: Off | Back" /tmp/video.log
    grep -q "MSAA 2x," /tmp/video.log
    grep -qx "antialiasing=X2" "$MDK_USER_DIR/settings.cfg"
    # A launcher veto survives changing another setting, without losing the preference.
    PND_MSAA=0 video_test --menu --options --press=Menu.Accept@0.3,Menu.Down@0.5,Menu.Right@0.7 --wait=1
    grep -Fq "MSAA: Off (driver)" /tmp/video.log
    grep -q "MSAA off," /tmp/video.log
    grep -qx "antialiasing=X2" "$MDK_USER_DIR/settings.cfg"
    # Menu missions 1-5 have a briefing. Mission 6 is LEVEL5 on disk and
    # must start directly, without waiting on a blank page or reusing fall 5.
    for level in 7 6 3 4 8; do
        video_test --briefing="$level" --fps=60 --wait=1
        grep -qx "Statistics: Briefing" /tmp/video.log
        grep -Eq "^frame=6[0-9] draws=[1-9]" /tmp/video.log
    done
    MDK_HDMI_MODE=960x720 video_test --menu --fps=60 --wait=3 \
        --press=Menu.Down@0.4,Menu.Accept@0.6,Menu.Accept@0.8,Menu.Accept@1,Menu.Accept@1.2,Menu.Accept@1.4,Menu.Up@1.6,Menu.Accept@1.8
    grep -q "^Menu: .*Level: 6 " /tmp/video.log
    grep -q "^Level 5: .*arenas" /tmp/video.log
    if grep -Eq "^Statistics: Briefing|^Fall:" /tmp/video.log; then exit 1; fi
    scenes="menu options fall sniper keep 3 4 5 6 7 8"
    if [ "$TOUR" = 1 ]; then scenes="3 4 5 6 7 8"; fi
    for scene in $scenes; do
        case "$scene" in
            menu) set -- --menu ;;
            options) set -- --menu --options ;;
            fall) set -- --fall=7 ;;
            sniper) set -- --level=7 --sniper ;;
            keep) set -- --level=3 --at=3,1241,-931,96 --profile ;;
            *) set -- "--level=$scene" --walk=2 --fire ;;
        esac
        wait=2
        if [ "$scene" = fall ]; then wait=6; fi
        if [ "$TOUR" = 1 ]; then
            set -- "--level=$scene" --soak="$SEED" --tour
            wait=60
        fi
        echo "Testing $scene"
        export MDK_USER_DIR="/tmp/user-$scene"
        /test/mdk-capture --hidden --original --mute --wait="$wait" --screenshot=/tmp/check.bmp "$@" > /tmp/log 2>&1 || { tail /tmp/log; exit 1; }
        grep -E "Level [0-9]:|Kurt at|Soak end|Soak problem|^Kurt died|^Stream after|frame=" /tmp/log
        grep -q "render target $PND_MODE" /tmp/log
        if [ "$scene" = keep ]; then grep -F "(Keep)" /tmp/log; fi
        if [ "$TOUR" = 1 ]; then
            # Same end conditions as the upstream soak_test.sh.
            if grep -q "^Soak problem" /tmp/log; then exit 1; fi
            grep -Eq "^Soak end .*problems 0|^Kurt died|^Stream after" /tmp/log || { tail /tmp/log; exit 1; }
        fi
        grep -q "unsupported=0 dropped=0 overflow=0" /tmp/log
        if grep -Eq "(unsupported|dropped|overflow)=[1-9]" /tmp/log; then exit 1; fi
    done'
bash port/test-transition.sh
