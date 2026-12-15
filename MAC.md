# KeySoft emulator on macOS

## Run the KeySoft emulator natively on the Mac

The repository's original release is Windows only. The source build and run scripts here also support macOS. Install QEMU build requirements and clone QEMU 11.1.0:

```sh
brew install qemu ninja glib pixman libusb pkg-config p7zip
git clone --depth 1 --branch v11.1.0 https://gitlab.com/qemu-project/qemu.git ~/qemu-everest/qemu
QEMU_BUILD="$HOME/qemu-everest/qemu/build" bash scripts/build_qemu.sh ~/qemu-everest/qemu
```

Obtain a KeySoft 9.5 update file as described in [the main readme](readme.md). The 9.5.1 file with SHA-256 `d387d8ebe15a7b284883b6c398e2e02f199899b7eb3a519a3b11c363e3bb1269` was tested here. Extract it, replacing the filename as needed:

```sh
mkdir -p firmware
7z x 'KeySoft 9 5 1 Build 1285.hwi' -ofirmware
python3 scripts/extract_firmware.py firmware extracted
QEMU_BUILD="$HOME/qemu-everest/qemu/build" bash scripts/run.sh
```

In a second terminal, render the emulated 32-cell display as Unicode braille:

```sh
python3 tools/emu_display.py
```

In another terminal, enter braille keyboard chords into the emulator:

```sh
python3 tools/emu_keys.py
```

Type one chord per line, such as `145`, `space`, `enter`, or `space+123456` for the main menu. Type `quit` to leave the keyboard. You can also send chords as arguments, for example `python3 tools/emu_keys.py space+123456`. Before stopping QEMU, send `python3 tools/emu_keys.py power-off` so KeySoft can save its settings.

The emulated braille output is captured from the guest's CSPI3 display transfers, reordered, and converted back to standard braille dot bits. This reflects the emulated KeySoft apps and does not require KeyView or Visual Display.
