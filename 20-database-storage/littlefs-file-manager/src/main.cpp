#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>

// List, read, write and delete files in the internal flash (LittleFS) with commands in the serial monitor

void listDir(const char * dirname) {
  Serial.printf("Listing directory: %s\n", dirname);

  File root = LittleFS.open(dirname);
  if(!root){
    Serial.println("Failed to open directory");
    return;
  }
  if(!root.isDirectory()){
    Serial.println("Not a directory");
    return;
  }

  File file = root.openNextFile();
  while(file){
    if(file.isDirectory()){
      Serial.print("  DIR : "); Serial.println(file.name());
    } else {
      Serial.print("  FILE: "); Serial.print(file.name());
      Serial.print("  SIZE: "); Serial.println(file.size());
    }
    file = root.openNextFile();
  }
}

void readFile(const String& path) {
  File file = LittleFS.exists(path) ? LittleFS.open(path, FILE_READ) : File();
  if (!file || file.isDirectory()) {
    Serial.println("Not found: " + path);
    return;
  }
  while (file.available()) Serial.print((char)file.read());
  Serial.println();
  file.close();
}

void writeFile(const String& path, const String& text) {
  File file = LittleFS.open(path, FILE_WRITE);
  bool ok = file && file.print(text) == text.length();
  if (file) file.close();
  Serial.println((ok ? "Written: " : "Could not write: ") + path);
}

void printHelp() {
  Serial.println("Commands: list | read /name | write /name text | delete /name");
}

void handleCommand(String line) {
  line.trim();
  int space = line.indexOf(' ');
  String command = space < 0 ? line : line.substring(0, space);
  String rest = space < 0 ? String("") : line.substring(space + 1);
  int nameEnd = rest.indexOf(' ');
  String path = nameEnd < 0 ? rest : rest.substring(0, nameEnd);

  if (command == "list") listDir("/");
  else if (path.length() < 2 || !path.startsWith("/")) printHelp();
  else if (command == "read") readFile(path);
  else if (command == "write" && nameEnd > 0) writeFile(path, rest.substring(nameEnd + 1));
  else if (command == "delete") Serial.println((LittleFS.remove(path) ? "Deleted: " : "Could not delete: ") + path);
  else printHelp();
}

#define MAX_LINE 1000

void setup() {
  Serial.begin(115200);
  
  if (!LittleFS.begin(true)) { // true = format if failed
      Serial.println("Mount failed");
      return;
  }
  
  // An example file, only if it is not there yet
  if (!LittleFS.exists("/hello.txt")) writeFile("/hello.txt", "Hello IoT World");
  
  listDir("/");
  printHelp();
}

void loop() {
  // Collect a command and run it only after Enter, however slowly it is typed
  static String line;
  static bool tooLong = false;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (line.length() > 0) {
        Serial.println();
        if (tooLong) Serial.printf("Line too long (at most %d characters), nothing done\n", MAX_LINE);
        else handleCommand(line);
      }
      line = "";
      tooLong = false;
    } else if (c == '\b' || c == 0x7f) {  // Backspace
      if (line.length() > 0) {
        line.remove(line.length() - 1);
        Serial.print("\b \b");
      }
    } else if ((uint8_t)c < 32) {
      // Other control characters are not part of a command
    } else if (line.length() >= MAX_LINE) {
      tooLong = true;
    } else {
      line += c;
      Serial.print(c);  // Show what is typed: most serial monitors do not
    }
  }
}
