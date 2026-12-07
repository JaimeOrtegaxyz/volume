// volume — read and set macOS output volume from the terminal, via CoreAudio.
//
// Build:
//   make install    (builds and copies to ~/.local/bin/volume)

#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/CoreAudio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define STEP 10
#define WIDTH 20

static AudioObjectID dev;

static const char *USAGE =
  "volume — control macOS output volume\n"
  "\n"
  "Usage:\n"
  "  volume                 show current volume\n"
  "  volume <0-100>         set volume (also unmutes)\n"
  "  volume +N | -N         raise / lower by N\n"
  "  volume up [N]          raise by N (default 10)\n"
  "  volume down [N]        lower by N (default 10)\n"
  "  volume mute            mute output\n"
  "  volume unmute          unmute output\n"
  "  volume toggle          flip mute on/off\n"
  "  volume max             set to 100\n"
  "\n"
  "Options:\n"
  "  -q, --quiet            set without printing anything\n"
  "  -r, --raw              print just the number (or \"muted\")\n"
  "  -h, --help             show this help\n"
  "\n"
  "Examples:\n"
  "  volume 20      volume +5      volume mute      volume -r\n";

static void die(const char *fmt, const char *arg) {
  fprintf(stderr, "volume: ");
  fprintf(stderr, fmt, arg);
  fprintf(stderr, "\nTry 'volume -h'.\n");
  exit(1);
}

static AudioObjectPropertyAddress out_prop(AudioObjectPropertySelector sel,
                                           AudioObjectPropertyElement el) {
  AudioObjectPropertyAddress a = {sel, kAudioDevicePropertyScopeOutput, el};
  return a;
}

static int open_device(void) {
  AudioObjectPropertyAddress a = {kAudioHardwarePropertyDefaultOutputDevice,
                                  kAudioObjectPropertyScopeGlobal,
                                  kAudioObjectPropertyElementMain};
  UInt32 size = sizeof dev;
  if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &a, 0, NULL, &size,
                                 &dev) != noErr || dev == kAudioObjectUnknown)
    return 0;
  AudioObjectPropertyAddress v =
      out_prop(kAudioHardwareServiceDeviceProperty_VirtualMainVolume,
               kAudioObjectPropertyElementMain);
  return AudioObjectHasProperty(dev, &v);
}

static int get_level(void) {
  AudioObjectPropertyAddress a =
      out_prop(kAudioHardwareServiceDeviceProperty_VirtualMainVolume,
               kAudioObjectPropertyElementMain);
  Float32 v = 0;
  UInt32 size = sizeof v;
  AudioObjectGetPropertyData(dev, &a, 0, NULL, &size, &v);
  return (int)(v * 100.0f + 0.5f);
}

// Mute lives on the main element for most devices; some only expose it per
// channel, so fall back to channels 1 and 2.
static int get_muted(void) {
  AudioObjectPropertyElement els[] = {kAudioObjectPropertyElementMain, 1, 2};
  for (size_t i = 0; i < 3; i++) {
    AudioObjectPropertyAddress a = out_prop(kAudioDevicePropertyMute, els[i]);
    if (!AudioObjectHasProperty(dev, &a)) continue;
    UInt32 m = 0, size = sizeof m;
    if (AudioObjectGetPropertyData(dev, &a, 0, NULL, &size, &m) == noErr)
      return m != 0;
  }
  return 0;
}

static void set_muted(int on) {
  UInt32 m = on ? 1 : 0;
  AudioObjectPropertyAddress main =
      out_prop(kAudioDevicePropertyMute, kAudioObjectPropertyElementMain);
  if (AudioObjectHasProperty(dev, &main)) {
    AudioObjectSetPropertyData(dev, &main, 0, NULL, sizeof m, &m);
    return;
  }
  for (AudioObjectPropertyElement ch = 1; ch <= 2; ch++) {
    AudioObjectPropertyAddress a = out_prop(kAudioDevicePropertyMute, ch);
    if (AudioObjectHasProperty(dev, &a))
      AudioObjectSetPropertyData(dev, &a, 0, NULL, sizeof m, &m);
  }
}

static void set_level(int v) {
  if (v < 0) v = 0;
  if (v > 100) v = 100;
  Float32 f = v / 100.0f;
  AudioObjectPropertyAddress a =
      out_prop(kAudioHardwareServiceDeviceProperty_VirtualMainVolume,
               kAudioObjectPropertyElementMain);
  AudioObjectSetPropertyData(dev, &a, 0, NULL, sizeof f, &f);
  set_muted(0);
}

// Non-empty, digits only, at most 4 digits. Returns -1 otherwise.
static int parse_int(const char *s) {
  size_t n = strlen(s);
  if (n == 0 || n > 4) return -1;
  for (size_t i = 0; i < n; i++)
    if (s[i] < '0' || s[i] > '9') return -1;
  return atoi(s);
}

static void show(int quiet, int raw) {
  int level = get_level(), muted = get_muted();

  if (raw) {
    if (muted) puts("muted");
    else printf("%d\n", level);
    return;
  }
  if (quiet) return;

  const char *icon = muted        ? "\U000F0581"
                     : level < 34 ? "\U000F057F"
                     : level < 67 ? "\U000F0580"
                                  : "\U000F057E";

  char bar[WIDTH * 3 + 1], *p = bar;
  int filled = (level * WIDTH + 50) / 100;
  for (int i = 0; i < WIDTH; i++) {
    const char *c = i < filled ? "█" : "░";
    memcpy(p, c, 3);
    p += 3;
  }
  *p = 0;

  if (muted && isatty(STDOUT_FILENO))
    printf("%s \033[2m%s %3d%%\033[0m  muted\n", icon, bar, level);
  else if (muted)
    printf("%s %s %3d%%  muted\n", icon, bar, level);
  else
    printf("%s %s %3d%%\n", icon, bar, level);

  // Breathing room before the next prompt, only on a terminal.
  if (isatty(STDOUT_FILENO)) putchar('\n');
}

int main(int argc, char **argv) {
  int quiet = 0, raw = 0, nargs = 0;
  const char *args[2] = {NULL, NULL};

  for (int i = 1; i < argc; i++) {
    const char *a = argv[i];
    if (!strcmp(a, "-h") || !strcmp(a, "--help")) {
      fputs(USAGE, stdout);
      return 0;
    } else if (!strcmp(a, "-q") || !strcmp(a, "--quiet")) {
      quiet = 1;
    } else if (!strcmp(a, "-r") || !strcmp(a, "--raw")) {
      raw = 1;
    } else {
      if (nargs == 2) die("too many arguments%s", "");
      args[nargs++] = a;
    }
  }

  if (!open_device()) {
    fprintf(stderr, "volume: the current output device doesn't support "
                    "software volume (HDMI/DisplayPort?)\n");
    return 2;
  }

  const char *cmd = args[0], *arg = args[1];

  if (!cmd) {
    // just show
  } else if (!strcmp(cmd, "mute")) {
    set_muted(1);
  } else if (!strcmp(cmd, "unmute")) {
    set_muted(0);
  } else if (!strcmp(cmd, "toggle")) {
    set_muted(!get_muted());
  } else if (!strcmp(cmd, "max")) {
    set_level(100);
  } else if (!strcmp(cmd, "up") || !strcmp(cmd, "down")) {
    int n = arg ? parse_int(arg) : STEP;
    if (n < 0) die("step must be a number, got '%s'", arg);
    set_level(get_level() + (cmd[0] == 'u' ? n : -n));
  } else if (cmd[0] == '+' || cmd[0] == '-') {
    int n = parse_int(cmd + 1);
    if (n < 0) die("unknown option '%s'", cmd);
    set_level(get_level() + (cmd[0] == '+' ? n : -n));
  } else {
    int n = parse_int(cmd);
    if (n < 0) die("unknown command '%s'", cmd);
    if (n > 100) die("volume must be 0-100, got %s", cmd);
    set_level(n);
  }

  show(quiet, raw);
  return 0;
}
