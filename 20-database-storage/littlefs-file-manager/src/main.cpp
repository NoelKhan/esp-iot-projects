#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>

// List, Write, Read files from Internal Flash (LittleFS)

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

void setup() {
  Serial.begin(115200);
  
  if (!LittleFS.begin(true)) { // true = format if failed
      Serial.println("Mount failed");
      return;
  }
  
  // Write file
  File file = LittleFS.open("/hello.txt", FILE_WRITE);
  if(file) {
      file.print("Hello IoT World");
      file.close();
  }
  
  listDir("/");
}

void loop() {}
