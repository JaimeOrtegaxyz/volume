# volume

I like that the computers in the studio play sounds every time Claude finishes something. Although sometimes I want to turn the volume down without going into the other room.

The official answer is `osascript -e 'set volume output volume 10'`. Which works, ofc, but that’s a lot of words to say “quieter, please,” and I’ll never remember those commands. Plus, it’s strangely slow because each one launches an entire AppleScript execution environment just to change a number.

So here’s a little C program that communicates directly with CoreAudio. You type “volume 20,” and it stays at 20. Instantly. That's it.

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
