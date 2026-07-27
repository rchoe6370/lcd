# Spotify Lyrics LCD Display (v1)

A real-time lyrics display for a standard character LCD, synced to whatever's currently playing on Spotify. A Python script polls Spotify for playback position and streams parsed `.lrc` lyric data to an Arduino over USB serial, which displays the current line on a 16x2 LCD.

This is **v1**: line-level LRC only (standard `[mm:ss.xx]Lyric text` format). Word-level ("advanced" LRC) parsing is planned for a future version.

## How it works

1. A Python script authenticates with Spotify and polls the currently-playing track once per second.
2. When a new track starts, Python looks for a matching `.lrc` file in a local folder, parses it into `(timestamp, text)` pairs, and streams that data to the Arduino over serial.
3. The Arduino stores the lyric lines in arrays and tracks Spotify's reported playback position.
4. Between polls, the Arduino extrapolates the current position using its own clock, so the display updates smoothly every loop instead of jumping once per second.
5. If Spotify reports a position that doesn't match the extrapolation (a seek, skip, or pause), the Arduino resyncs immediately rather than drifting.

```
Spotify  →  Python (spotipy)  →  USB Serial  →  Arduino  →  16x2 LCD
```

## Hardware

- Arduino (Uno or similar; tested with a standard 16x2 character LCD)
- 16x2 LCD wired via the standard 6-pin `LiquidCrystal` interface (RS, EN, D4–D7)
- USB cable to your computer

No SD card, WiFi module, or additional hardware is required for v1 — everything file-related happens on the PC side.

## Software requirements

- Python 3.8+
- [`spotipy`](https://spotipy.readthedocs.io/) (`pip install spotipy`)
- [`pyserial`](https://pyserial.readthedocs.io/) (`pip install pyserial`)
- Arduino IDE (for uploading the sketch)
- A Spotify Premium or Free account with a registered [Spotify Developer app](https://developer.spotify.com/dashboard)

## Setup

### 1. Spotify Developer app

1. Go to the [Spotify Developer Dashboard](https://developer.spotify.com/dashboard) and create an app.
2. Set the Redirect URI to `http://127.0.0.1:8080`.
3. Note your **Client ID** and **Client Secret** from the app's Settings page.

### 2. Configure the Python script

Edit `spotify_bridge.py`:

```python
SPOTIPY_CLIENT_ID = "your_client_id"
SPOTIPY_CLIENT_SECRET = "your_client_secret"
SPOTIPY_REDIRECT_URI = "http://127.0.0.1:8080"
```

Set the correct serial port for your Arduino:

```python
ser = serial.Serial('COM3', 115200, timeout=1)  # Windows example
# ser = serial.Serial('/dev/ttyACM0', 115200, timeout=1)  # Linux/Mac example
```

### 3. Add lyric files

Create a `lyrics/` folder next to the Python script. Add `.lrc` files named to match the track and artist exactly:

```
lyrics/
  Bohemian Rhapsody - Queen.lrc
  Numb - Linkin Park.lrc
```

Only standard line-level LRC format is supported in v1:

```
[00:18.08]Do you need to judge?
[00:25.22]When your life is down
[00:32.08]You call it your conviction
```

### 4. Upload the Arduino sketch

Open `lyrics_display.ino` in the Arduino IDE, adjust the `LiquidCrystal` pin numbers to match your wiring, and upload it to the board.

### 5. Run it

Close the Arduino IDE's Serial Monitor (only one program can hold the serial port at a time), then run:

```
python spotify_bridge.py
```

Play a song on Spotify — if a matching `.lrc` file is found, lyrics should start appearing on the LCD in sync with playback.

## Project structure

```
.
├── spotify_bridge.py      # Polls Spotify, parses LRC, sends data over serial
├── lyrics_display.ino     # Receives serial data, displays synced lyrics on LCD
└── lyrics/                # Your .lrc files, named "Track - Artist.lrc"
```

## Known limitations (v1)

- **Line-level only.** Long lyric lines are truncated to fit the 16-character display width.
- **Filename matching only.** Track-to-lyric matching relies on exact `"Track - Artist.lrc"` naming; no fuzzy matching or ID3-tag lookup.
- **No SD card support.** All lyric files must live on the PC running the Python script; the Arduino has no persistent storage of its own.
- **Single serial connection.** The Arduino IDE Serial Monitor and the Python script can't be open at the same time.
- **~1 second polling interval.** This is a Spotify API-friendly default; extrapolation smooths the display between polls, but actual sync accuracy is bounded by this interval plus network latency.

## Roadmap

- [ ] Word-level ("advanced" LRC) parsing and karaoke-style word highlighting
- [ ] Horizontal scrolling for lines longer than 16 characters
- [ ] Instrumental-break detection (custom "music note" glyph during long gaps)
- [ ] Optional ESP32 port for standalone WiFi operation (no PC required)
- [ ] SD card support for a local lyric library

## License

MIT — do whatever you want with this.
