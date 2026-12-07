# volume

I was working remote on my iMac and realized it was sitting at home chiming at an empty room every time Claude finished something. I just wanted to turn it down. From the terminal. That's it.

The official answer is `osascript -e 'set volume output volume 10'`. Which works, sure, but that's a lot of words for "quieter please," and I'm never going to remember the one for unmuting. It's also weirdly slow, about half a second per call, because every one of them spins up a whole AppleScript runtime just to move a number.

So this is a tiny C program that talks to CoreAudio directly. You type `volume 20` and it's at 20. Instantly.

Yours to use if you fancy.

```
$ volume
󰖀 ██████████░░░░░░░░░░  50%

$ volume mute
󰖁 ██████████░░░░░░░░░░  50%  muted
```

## Commands

```
volume                 show current volume
volume <0-100>         set volume (also unmutes)
volume +N | -N         raise / lower by N
volume up [N]          raise by N (default 10)
volume down [N]        lower by N (default 10)
volume mute            mute output
volume unmute          unmute output
volume toggle          flip mute on/off
volume max             set to 100
```

- `-q`, `--quiet` sets without printing anything
- `-r`, `--raw` prints just the number, or `muted`, for scripts
- `-h`, `--help` prints all of the above

It controls whatever the current output device is. If that's something macOS can't set the volume on (HDMI and DisplayPort usually), it says so and exits with 2.

The icons are Nerd Font glyphs. Ghostty ships with them built in, so they show up even if your font isn't a Nerd Font. Other terminals may need one installed.

## Install

Needs the Xcode command line tools (`xcode-select --install`).

```sh
git clone https://github.com/JaimeOrtegaxyz/volume.git ~/Documents/GitHub/volume
cd ~/Documents/GitHub/volume
make install
```

That builds it and drops the binary in `~/.local/bin/volume`. Make sure `~/.local/bin` is on your PATH. Use `make install PREFIX=/usr/local` if you'd rather put it somewhere else.

## Uninstall

```sh
rm ~/.local/bin/volume
```

## License

MIT, see [LICENSE](LICENSE).
