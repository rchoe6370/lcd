#include <LiquidCrystal.h>

LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

const int MAX_LINES = 100;
unsigned long lyricTimes[MAX_LINES];
String lyricText[MAX_LINES];
int numLines = 0;
int currentLyricIndex = 0;

unsigned long lastKnownProgress = 0;
unsigned long lastPollMillis = 0;
bool isPlaying = false;
bool receivingLyrics = false;  // true while between LRCSTART and LRCEND

String inputLine = "";

byte musicNote[8] = {
  0b00010,
  0b00011,
  0b00010,
  0b00010,
  0b00010,
  0b11110,
  0b11110,
  0b00000
};

void setup() {
  Serial.begin(115200);
  lcd.begin(16, 2);
  lcd.print("Waiting for");
  lcd.setCursor(0, 1);
  lcd.print("Spotify...");

  lcd.createChar(0, musicNote);
}

void loop() {
  readSerial();

  if (isPlaying && !receivingLyrics) {
    unsigned long estimatedPos = lastKnownProgress + (millis() - lastPollMillis);
    updateLyricDisplay(estimatedPos);
  }
}

void readSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      handleLine(inputLine);
      inputLine = "";
    } else if (c != '\r') {
      inputLine += c;
    }
  }
}

void handleLine(String line) {
  if (line == "LRCSTART") {
    // Fresh song incoming — wipe old data before filling
    numLines = 0;
    currentLyricIndex = 0;
    receivingLyrics = true;
    lcd.clear();
    lcd.print("Loading lyrics...");

  } else if (line == "LRCEND") {
    receivingLyrics = false;
    currentLyricIndex = 0;
    lcd.clear();

  } else if (line.startsWith("LYRIC:")) {
    if (numLines < MAX_LINES) {
      String payload = line.substring(6);
      int sep = payload.indexOf('|');
      unsigned long timestamp = payload.substring(0, sep).toInt();
      String text = payload.substring(sep + 1);

      lyricTimes[numLines] = timestamp;
      lyricText[numLines] = text;
      numLines++;
    }

  } else if (line == "NOLRC") {
    numLines = 0;
    lcd.clear();
    lcd.print("No lyrics found");

  } else if (line.startsWith("POS:")) {
    long newProgress = line.substring(4).toInt();

    long expected = lastKnownProgress + (millis() - lastPollMillis);
    if (abs((long)newProgress - expected) > 1000) {
      currentLyricIndex = 0;
    }

    lastKnownProgress = newProgress;
    lastPollMillis = millis();
    isPlaying = true;

  } else if (line == "PAUSED") {
    isPlaying = false;
    lcd.setCursor(0, 1);
    lcd.print("  -- paused --  ");
  }
}

void updateLyricDisplay(unsigned long pos) {
  if (numLines == 0) return;  // nothing loaded yet

  while (currentLyricIndex < numLines - 1 &&
         pos >= lyricTimes[currentLyricIndex + 1]) {
    currentLyricIndex++;
  }

  static int lastShownIndex = -1;

  bool instrumental = false;
  if (currentLyricIndex < numLines - 1) {
    unsigned long lineDuration = lyricTimes[currentLyricIndex + 1] - lyricTimes[currentLyricIndex];
    unsigned long timeOnThisLine = pos - lyricTimes[currentLyricIndex];
    if (lineDuration > 6000 && timeOnThisLine > 3000) {
      instrumental = true;
    }
  }
  if (instrumental) {
    if (lastShownIndex != -99) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.write(byte(0));
      lcd.print(" Instrumental ");
      lcd.write(byte(0));
      lastShownIndex = -99;
    }

    return;
  }

  if (currentLyricIndex != lastShownIndex) {
    String lyric = lyricText[currentLyricIndex];
    int lyricLength = lyric.length();

    if (lyricLength > 16) {
      String top = lyric.substring(0, 16);
      String bottom = lyric.substring(16);

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print(top);
      lcd.setCursor(0, 1);
      lcd.print(bottom);
      lastShownIndex = currentLyricIndex;

    } else {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print(lyric);
      lastShownIndex = currentLyricIndex;
    }

  }
}
