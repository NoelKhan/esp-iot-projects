#include <Arduino.h>
#include <stdio.h>
#include <stdlib.h>
#include <sqlite3.h>
#include <SPI.h>
#include <FS.h>
#include <SD.h>

// SQLite 3 Database on SD Card
// Opens /sd/test.db and runs queries

const char* data = "Callback function called";
static int callback(void *data, int argc, char **argv, char **azColName) {
   int i;
   Serial.printf("%s: ", (const char*)data);
   for(i = 0; i<argc; i++){
       Serial.printf("%s = %s\n", azColName[i], argv[i] ? argv[i] : "NULL");
   }
   Serial.printf("\n");
   return 0;
}

void setup() {
  Serial.begin(115200);
  if(!SD.begin()){
      Serial.println("Card Mount Failed");
      return;
  }
  
  sqlite3_initialize();
  
  sqlite3 *db1;
  int rc;
  
  if (sqlite3_open("/sd/iot.db", &db1)) {
      Serial.println("Can't open database");
      return;
  }
  
  // Execute SQL
  char *zErrMsg = 0;
  rc = sqlite3_exec(db1, "CREATE TABLE IF NOT EXISTS sensor (id INTEGER, val INTEGER);", callback, 0, &zErrMsg);
  
  // Insert
  rc = sqlite3_exec(db1, "INSERT INTO sensor VALUES(1, 100);", callback, 0, &zErrMsg);
  
  // Select
  rc = sqlite3_exec(db1, "SELECT * FROM sensor;", callback, (void*)data, &zErrMsg);
  
  sqlite3_close(db1);
}

void loop() {}
