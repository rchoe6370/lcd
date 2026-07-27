from dotenv import load_dotenv
import spotipy
from spotipy.oauth2 import SpotifyOAuth
import serial
import time
import re
import os

SPOTIPY_CLIENT_ID = os.getenv("SPOTIPY_CLIENT_ID")
SPOTIPY_CLIENT_SECRET = os.getenv("SPOTIPY_CLIENT_SECRET")
SPOTIPY_REDIRECT_URI = os.getenv("SPOTIFY_REDIRECT_URI")

sp = spotipy.Spotify(auth_manager=SpotifyOAuth(
    client_id=SPOTIPY_CLIENT_ID,
    client_secret=SPOTIPY_CLIENT_SECRET,
    redirect_uri=SPOTIPY_REDIRECT_URI,
    scope="user-read-currently-playing user-read-playback-state"
))

# --- Serial connection to Arduino ---
ser = serial.Serial('COM3', 115200, timeout=1)
time.sleep(2)  # give Arduino time to reset after serial connects

# --- Where your .lrc files live ---
LRC_FOLDER = "./lyrics"

last_track_id = None


def find_lrc_file(track_name, artist_name):
    """Look for a .lrc file matching the track. You control naming,
    e.g. 'lyrics/Bohemian Rhapsody - Queen.lrc'"""
    expected_name = f"{artist_name} - {track_name}.lrc"
    path = os.path.join(LRC_FOLDER, expected_name)
    if os.path.exists(path):
        return path
    return None


def parse_lrc(path):
    """Reads an LRC file and returns a list of (ms_timestamp, text) tuples."""
    lyrics = []
    # LRC line format: [mm:ss.xx]Some lyric text
    pattern = re.compile(r"\[(\d+):(\d+)\.(\d+)\](.*)")

    with open(path, "r", encoding="utf-8") as f:
        for line in f:
            match = pattern.match(line.strip())
            if match:
                minutes = int(match.group(1))
                seconds = int(match.group(2))
                hundredths = int(match.group(3))
                text = match.group(4).strip()

                total_ms = (minutes * 60 * 1000) + (seconds * 1000) + (hundredths * 10)
                lyrics.append((total_ms, text))

    return lyrics


def send_lyrics_to_arduino(lyrics):
    """Streams parsed lyric lines to Arduino as a batch."""
    ser.write(b"LRCSTART\n")
    time.sleep(0.05)  # tiny pause so Arduino isn't overwhelmed

    for timestamp_ms, text in lyrics:
        # Strip any pipe characters from lyric text so they don't
        # break our '|' delimiter
        safe_text = text.replace("|", "")
        line = f"LYRIC:{timestamp_ms}|{safe_text}\n"
        ser.write(line.encode())
        time.sleep(0.02)  # small delay avoids overflowing Arduino's serial buffer

    ser.write(b"LRCEND\n")
    print(f"Sent {len(lyrics)} lyric lines to Arduino")


while True:
    try:
        playback = sp.current_playback()

        if playback and playback['is_playing']:
            track_id = playback['item']['id']
            progress_ms = playback['progress_ms']

            if track_id != last_track_id:
                track_name = playback['item']['name']
                artist_name = playback['item']['artists'][0]['name']

                lrc_path = find_lrc_file(track_name, artist_name)
                if lrc_path:
                    lyrics = parse_lrc(lrc_path)
                    send_lyrics_to_arduino(lyrics)
                else:
                    print(f"No LRC file found for {track_name} - {artist_name}")
                    ser.write(b"NOLRC\n")

                last_track_id = track_id

            ser.write(f"POS:{progress_ms}\n".encode())

        else:
            ser.write(b"PAUSED\n")

    except Exception as e:
        print(f"Error: {e}")

    time.sleep(1)