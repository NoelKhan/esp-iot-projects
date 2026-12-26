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

// Runs one SQL statement. Prints the reason if it fails
bool runSql(sqlite3 *db, const char *sql) {
  char *message = 0;
  int rc = sqlite3_exec(db, sql, callback, (void*)data, &message);
  if (rc == SQLITE_OK) return true;
  Serial.printf("SQL error %d: %s\n  in: %s\n", rc, message ? message : "no details", sql);
  sqlite3_free(message);
  return false;
}

void setup() {
  Serial.begin(115200);
  if(!SD.begin()){
      Serial.println("Card Mount Failed");
      return;
  }
  
  sqlite3_initialize();
  
  sqlite3 *db1;
  
  if (sqlite3_open("/sd/iot.db", &db1)) {
      Serial.println("Can't open database");
      return;
  }
  
  // Execute SQL
  runSql(db1, "CREATE TABLE IF NOT EXISTS sensor (id INTEGER, val INTEGER);");
  
  // Insert
  runSql(db1, "INSERT INTO sensor VALUES(1, 100);");
  
  // Select
  runSql(db1, "SELECT * FROM sensor;");
  
  sqlite3_close(db1);
}

void loop() {}
