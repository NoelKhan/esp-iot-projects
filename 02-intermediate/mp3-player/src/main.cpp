/**
 * DFPlayer MP3 Audio Player
 * Play MP3s from SD card
 * Serial control with playlist support
 */

#include <Arduino.h>
#include <DFRobotDFPlayerMini.h>

#ifdef ESP32
  #include <HardwareSerial.h>
  HardwareSerial dfSerial(2);  // Use Serial2
  #define RX_PIN 16
  #define TX_PIN 17
#elif defined(ESP8266)
  #include <SoftwareSerial.h>
  #define RX_PIN 4   // D2
  #define TX_PIN 5   // D1
  SoftwareSerial dfSerial(RX_PIN, TX_PIN);
#endif

// ============ CONFIGURATION ============
#define BUSY_PIN 4       // DFPlayer busy pin (LOW when playing)
#define INITIAL_VOLUME 15 // 0-30

// ============ GLOBALS ============
DFRobotDFPlayerMini player;

int currentTrack = 1;
int totalTracks = 0;
int currentVolume = INITIAL_VOLUME;
bool isPlaying = false;

// ============ HELPER FUNCTIONS ============
void printDetail(uint8_t type, int value) {
  switch (type) {
    case DFPlayerPlayFinished:
      Serial.printf("🎵 Track %d finished\n", value);
      break;
    case DFPlayerError:
      Serial.print("❌ Error: ");
      switch (value) {
        case Busy: Serial.println("Busy"); break;
        case Sleeping: Serial.println("Sleeping"); break;
        case SerialWrongStack: Serial.println("Serial error"); break;
        case CheckSumNotMatch: Serial.println("Checksum error"); break;
        case FileIndexOut: Serial.println("File index out of bounds"); break;
        case FileMismatch: Serial.println("File not found"); break;
        case Advertise: Serial.println("Advertise error"); break;
        default: Serial.printf("Unknown (%d)\n", value);
      }
      break;
    case DFPlayerCardInserted:
      Serial.println("💾 SD Card inserted");
      break;
    case DFPlayerCardRemoved:
      Serial.println("💾 SD Card removed");
      break;
  }
}

void updateStatus() {
  #ifdef BUSY_PIN
    isPlaying = (digitalRead(BUSY_PIN) == LOW);
  #endif
}

void showStatus() {
  updateStatus();
  Serial.println("\n📊 Player Status:");
  Serial.printf("   State: %s\n", isPlaying ? "▶️ Playing" : "⏸️ Stopped");
  Serial.printf("   Track: %d / %d\n", currentTrack, totalTracks);
  Serial.printf("   Volume: %d / 30\n", currentVolume);
  Serial.println();
}

// ============ PLAYBACK CONTROL ============
void play(int track) {
  if (track < 1 || track > totalTracks) {
    Serial.println("⚠️ Invalid track number");
    return;
  }
  
  currentTrack = track;
  player.play(track);
  Serial.printf("▶️ Playing track %d\n", track);
}

void playNext() {
  currentTrack++;
  if (currentTrack > totalTracks) currentTrack = 1;
  play(currentTrack);
}

void playPrevious() {
  currentTrack--;
  if (currentTrack < 1) currentTrack = totalTracks;
  play(currentTrack);
}

// Not named pause(): that is already declared in <unistd.h>
void pausePlayback() {
  player.pause();
  Serial.println("⏸️ Paused");
}

void resume() {
  player.start();
  Serial.println("▶️ Resumed");
}

void stop() {
  player.stop();
  Serial.println("⏹️ Stopped");
}

void setVolume(int vol) {
  vol = constrain(vol, 0, 30);
  currentVolume = vol;
  player.volume(vol);
  Serial.printf("🔊 Volume: %d\n", vol);
}

void volumeUp() {
  setVolume(currentVolume + 2);
}

void volumeDown() {
  setVolume(currentVolume - 2);
}

// ============ PLAYBACK MODES ============
void loopTrack(int track) {
  player.loop(track);
  Serial.printf("🔁 Looping track %d\n", track);
}

void playRandom() {
  player.randomAll();
  Serial.println("🔀 Random playback");
}

void playFolder(int folder, int track) {
  player.playFolder(folder, track);
  Serial.printf("📁 Playing folder %d, track %d\n", folder, track);
}

// ============ EQUALIZER ============
void setEQ(int mode) {
  // 0=Normal, 1=Pop, 2=Rock, 3=Jazz, 4=Classic, 5=Bass
  const char* eqNames[] = {"Normal", "Pop", "Rock", "Jazz", "Classic", "Bass"};
  mode = constrain(mode, 0, 5);
  player.EQ(mode);
  Serial.printf("🎛️ EQ: %s\n", eqNames[mode]);
}

// ============ COMMAND HANDLER ============
void handleCommand(String cmd) {
  cmd.trim();
  cmd.toLowerCase();
  
  if (cmd == "play" || cmd == "p") {
    resume();
  }
  else if (cmd == "pause" || cmd == "stop" || cmd == "s") {
    pausePlayback();
  }
  else if (cmd == "next" || cmd == "n") {
    playNext();
  }
  else if (cmd == "prev" || cmd == "b") {
    playPrevious();
  }
  else if (cmd == "+" || cmd == "up") {
    volumeUp();
  }
  else if (cmd == "-" || cmd == "down") {
    volumeDown();
  }
  else if (cmd == "random" || cmd == "shuffle") {
    playRandom();
  }
  else if (cmd == "status" || cmd == "?") {
    showStatus();
  }
  else if (cmd.startsWith("track ") || cmd.startsWith("t ")) {
    int track = cmd.substring(cmd.indexOf(' ') + 1).toInt();
    play(track);
  }
  else if (cmd.startsWith("vol ") || cmd.startsWith("v ")) {
    int vol = cmd.substring(cmd.indexOf(' ') + 1).toInt();
    setVolume(vol);
  }
  else if (cmd.startsWith("loop ") || cmd.startsWith("l ")) {
    int track = cmd.substring(cmd.indexOf(' ') + 1).toInt();
    loopTrack(track);
  }
  else if (cmd.startsWith("eq ")) {
    int mode = cmd.substring(3).toInt();
    setEQ(mode);
  }
  else if (cmd.startsWith("folder ") || cmd.startsWith("f ")) {
    // Format: folder 1 5 (folder 1, track 5)
    int space1 = cmd.indexOf(' ');
    int space2 = cmd.indexOf(' ', space1 + 1);
    int folder = cmd.substring(space1 + 1, space2).toInt();
    int track = cmd.substring(space2 + 1).toInt();
    playFolder(folder, track);
  }
  else {
    Serial.println("❓ Unknown command. Type 'help' for commands.");
  }
}

void showHelp() {
  Serial.println("\n📋 Commands:");
  Serial.println("   play, p        - Play/Resume");
  Serial.println("   pause, s       - Pause");
  Serial.println("   next, n        - Next track");
  Serial.println("   prev, b        - Previous track");
  Serial.println("   track N, t N   - Play track N");
  Serial.println("   loop N, l N    - Loop track N");
  Serial.println("   vol N, v N     - Set volume (0-30)");
  Serial.println("   +, up          - Volume up");
  Serial.println("   -, down        - Volume down");
  Serial.println("   random         - Shuffle all");
  Serial.println("   folder F T     - Play folder F, track T");
  Serial.println("   eq N           - EQ (0-5)");
  Serial.println("   status, ?      - Show status");
  Serial.println("   help           - Show this\n");
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🎵 DFPlayer MP3 Controller");
  Serial.println("==========================\n");
  
  #ifdef BUSY_PIN
    pinMode(BUSY_PIN, INPUT);
  #endif
  
  // Initialize DFPlayer serial
  #ifdef ESP32
    dfSerial.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);
  #else
    dfSerial.begin(9600);
  #endif
  
  Serial.print("Connecting to DFPlayer...");
  
  int attempts = 0;
  while (!player.begin(dfSerial)) {
    attempts++;
    if (attempts > 10) {
      Serial.println("\n❌ DFPlayer not found!");
      Serial.println("   Check wiring and SD card");
      while (1) delay(1000);
    }
    delay(500);
    Serial.print(".");
  }
  
  Serial.println(" OK!");
  
  // Get total tracks
  delay(100);
  totalTracks = player.readFileCounts();
  Serial.printf("📂 Found %d tracks\n", totalTracks);
  
  // Set initial volume
  setVolume(INITIAL_VOLUME);
  
  // Set EQ
  setEQ(0);  // Normal
  
  showHelp();
  
  // Auto-play first track
  if (totalTracks > 0) {
    play(1);
  }
}

// ============ LOOP ============
void loop() {
  // Check DFPlayer messages
  if (player.available()) {
    printDetail(player.readType(), player.read());
  }
  
  // Handle Serial commands
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    if (cmd.equalsIgnoreCase("help")) {
      showHelp();
    } else {
      handleCommand(cmd);
    }
  }
}
