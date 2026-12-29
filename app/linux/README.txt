Tugboat Editor for Linux (x86-64)

1. It needs WebKitGTK 4.1 and ALSA. Debian, Ubuntu:
     sudo apt install libwebkit2gtk-4.1-0 libasound2 zenity
2. Run ./tugboat-editor
3. To repair an FM-1 in download mode without root, once:
     sudo cp 70-tugboat-flasher.rules /etc/udev/rules.d/ && sudo udevadm control --reload
   then connect the FM-1 again.

Something wrong? https://github.com/tugboat-synth/tugboat-fm1/issues
Source: https://github.com/tugboat-synth/tugboat-fm1 (GPL-3.0). Flasher: MIT, github.com/tugboat-synth/tugboat-flasher
