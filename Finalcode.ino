#include <EEPROM.h>
#include <LiquidCrystal.h>
#include <SoftwareSerial.h>

// ================= PIN CONFIGURATION =================
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// SIM900A GSM: UNO D7 = RX (to 5VT), UNO D8 = TX (to 5VR)
SoftwareSerial GSM(7, 8);

// NEO-6M GPS: UNO D6 = RX (to GPS TX), UNO D9 = TX (to GPS RX)
SoftwareSerial GPS(6, 9);

#define RELAY_PIN    10   // Motor cutoff relay
#define BUZZER_PIN   13   // Alarm buzzer
#define IGNITION_PIN A0   // Ignition key switch

const long GSM_BAUD = 19200;
const char PHONE_NUMBER[] = "+91XXXXXXXXXX";  // CHANGE TO YOUR PHONE NUMBER
const bool RELAY_ACTIVE_LOW = true;

// ================= EEPROM ADDRESSES =================
#define ADDR_MAGIC 0
#define ADDR_ARMED 1
#define ADDR_MOTOR 2
const byte MAGIC_BYTE = 0x44;

// ================= SYSTEM STATE =================
bool theftModeArmed = false;
bool alarmActive    = false;
bool motorAllowed   = true;
bool smsAlertSent   = false;
bool gpsHasFix      = false;

// Debounce variables for Ignition Switch
bool stableKeyState = false;
bool lastRawState   = false;
unsigned long lastDebounceTime = 0;

// Buzzer pulse timing
unsigned long lastBeepToggle = 0;
bool buzzerState = false;

float latitude  = 0.0;
float longitude = 0.0;

String gsmLine    = "";
String serialLine = "";
bool waitingForSmsBody = false;

// ================= IGNITION HELPER =================
bool isIgnitionOn() {
  return (digitalRead(IGNITION_PIN) == HIGH);
}

// ================= EEPROM SAVE & LOAD =================
void saveStateToEEPROM() {
  EEPROM.update(ADDR_MAGIC, MAGIC_BYTE);
  EEPROM.update(ADDR_ARMED, theftModeArmed ? 1 : 0);
  EEPROM.update(ADDR_MOTOR, motorAllowed ? 1 : 0);
}

void loadStateFromEEPROM() {
  if (EEPROM.read(ADDR_MAGIC) == MAGIC_BYTE) {
    theftModeArmed = (EEPROM.read(ADDR_ARMED) == 1);
    motorAllowed   = (EEPROM.read(ADDR_MOTOR) == 1);
  } else {
    theftModeArmed = false;
    motorAllowed   = true;
    saveStateToEEPROM();
  }
}

// ================= LCD HELPER (With Motor EMI Re-sync) =================
void showLCD(const char* line1, const char* line2) {
  delay(20);
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void updateDisplay() {
  bool keyOn = isIgnitionOn();

  if (alarmActive) {
    showLCD("THEFT DETECTED!", "Buzzer ON/Cut");
  } else if (theftModeArmed) {
    showLCD("MODE: THEFT", motorAllowed ? "Monitoring Key" : "Motor Cut OFF");
  } else {
    if (!motorAllowed) {
      showLCD("MODE: OWNER", "Motor Cut OFF");
    } else {
      showLCD("MODE: OWNER", keyOn ? "Ignition: ON" : "Ignition: OFF");
    }
  }
}

// ================= RELAY CONTROL =================
void setMotorAllowed(bool allowed) {
  motorAllowed = allowed;
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, allowed ? LOW : HIGH);
  } else {
    digitalWrite(RELAY_PIN, allowed ? HIGH : LOW);
  }
  Serial.print(F("Relay: "));
  Serial.println(motorAllowed ? F("CLOSED (Ready)") : F("OPEN (Cut OFF)"));
}

// ================= GSM HELPERS =================
void clearGSMBuffer() {
  GSM.listen();
  while (GSM.available()) {
    GSM.read();
  }
}

void sendAT(String command, unsigned long waitTime = 800) {
  GSM.listen();
  Serial.print(F("\n> "));
  Serial.println(command);
  GSM.println(command);

  unsigned long start = millis();
  while (millis() - start < waitTime) {
    while (GSM.available()) {
      Serial.write(GSM.read());
    }
  }
}

bool waitForResponse(String expected, unsigned long timeout) {
  GSM.listen();
  String response = "";
  unsigned long start = millis();

  while (millis() - start < timeout) {
    while (GSM.available()) {
      char c = GSM.read();
      Serial.write(c);
      response += c;

      if (response.indexOf(expected) != -1) {
        return true;
      }
      if (response.indexOf("ERROR") != -1) {
        return false;
      }
    }
  }
  return false;
}

void deleteAllSMS() {
  Serial.println(F("\n========== CLEARING ALL SMS =========="));
  clearGSMBuffer();
  GSM.println(F("AT+CMGD=1,4"));
  if (waitForResponse("OK", 5000)) {
    Serial.println(F("\nALL MESSAGES DELETED FROM SIM INBOX!"));
  }
  Serial.println(F("======================================"));
}

void sendSMS(String number, String message) {
  Serial.println(F("\n========== OUTGOING SMS =========="));
  clearGSMBuffer();

  GSM.println(F("AT+CMGF=1"));
  if (!waitForResponse("OK", 3000)) {
    Serial.println(F("\nText mode failed! Resetting prompt..."));
    GSM.write(27);
    delay(300);
    return;
  }

  clearGSMBuffer();

  GSM.print(F("AT+CMGS=\""));
  GSM.print(number);
  GSM.println(F("\""));

  if (!waitForResponse(">", 5000)) {
    Serial.println(F("\nSMS prompt not received!"));
    GSM.write(27);
    return;
  }

  delay(100);
  GSM.print(message);
  delay(100);
  GSM.write(26);

  Serial.println(F("\nSending SMS..."));

  if (waitForResponse("+CMGS:", 25000)) {
    waitForResponse("OK", 5000);
    Serial.println(F("\nSMS SENT SUCCESSFULLY!"));
  } else {
    Serial.println(F("\nSMS SENDING FAILED! Cancelling prompt..."));
    GSM.write(27);
  }

  Serial.println(F("==============================="));
  GSM.listen();
}

// ================= ON-DEMAND GPS FETCH =================
float convertCoordinate(String raw, String direction) {
  if (raw.length() == 0) return 0.0;
  float value = raw.toFloat();
  int degrees = (int)(value / 100);
  float minutes = value - (degrees * 100);
  float decimal = degrees + (minutes / 60.0);
  if (direction == "S" || direction == "W") decimal = -decimal;
  return decimal;
}

bool parseGPS(String line) {
  if (!line.startsWith("$GPRMC") && !line.startsWith("$GNRMC")) return false;

  String fields[7];
  int idx = 0, start = 0;
  for (int i = 0; i <= line.length(); i++) {
    if (line[i] == ',' || i == line.length()) {
      if (idx < 7) fields[idx] = line.substring(start, i);
      idx++;
      start = i + 1;
    }
  }

  if (fields[2] == "A") {
    latitude = convertCoordinate(fields[3], fields[4]);
    longitude = convertCoordinate(fields[5], fields[6]);
    gpsHasFix = true;
  }
  return true;
}

void fetchFreshGPS() {
  GPS.listen();
  String line = "";
  unsigned long start = millis();

  while (millis() - start < 1500) {
    while (GPS.available()) {
      char c = GPS.read();
      if (c == '\n') {
        if (parseGPS(line)) {
          GSM.listen();
          return; // Exit only after $GPRMC/$GNRMC is parsed
        }
        line = "";
      } else if (c != '\r') {
        if (line.length() < 90) line += c;
        else line = "";
      }
    }
  }
  GSM.listen();
}

String getLocationText() {
  fetchFreshGPS();
  if (gpsHasFix) {
    return "https://maps.google.com/?q=" + String(latitude, 6) + "," + String(longitude, 6);
  }
  return "GPS: No satellite fix yet";
}

String getStatusText() {
  bool keyOn = isIgnitionOn();
  String s = "Mode: ";
  s += theftModeArmed ? "ARMED" : "DISARMED";
  s += " | Key: ";
  s += keyOn ? "ON" : "OFF";
  s += " | Relay: ";
  s += motorAllowed ? "ON" : "OFF";
  s += " | Alarm: ";
  s += alarmActive ? "ACTIVE" : "OFF";
  s += " | ";
  s += getLocationText();
  return s;
}

// ================= COMMAND HANDLER =================
void executeCommand(String rawCmd, bool replyViaSMS) {
  rawCmd.trim();
  rawCmd.toUpperCase();
  if (rawCmd.length() == 0) return;

  Serial.print(F("\n>>> EXECUTING COMMAND: "));
  Serial.println(rawCmd);

  // 1. Check DISARM or ALARM OFF first!
  if (rawCmd.indexOf("DISARM") != -1 || rawCmd.indexOf("ALARM OFF") != -1 || rawCmd.indexOf("SILENCE") != -1) {
    theftModeArmed = false;
    alarmActive = false;
    smsAlertSent = false;
    buzzerState = false;
    digitalWrite(BUZZER_PIN, LOW);
    setMotorAllowed(true);
    saveStateToEEPROM();
    updateDisplay();
    Serial.println(F("Alarm OFF & Bike DISARMED."));
    if (replyViaSMS) sendSMS(PHONE_NUMBER, "Bike DISARMED & Alarm OFF. Motor restored.");
  }
  // 2. Check ALARM second (before ARM!)
  else if (rawCmd.indexOf("ALARM") != -1) {
    alarmActive = true;
    theftModeArmed = true;
    smsAlertSent = true;
    setMotorAllowed(false);
    digitalWrite(BUZZER_PIN, HIGH);
    updateDisplay();
    Serial.println(F("!!! REMOTE ALARM TRIGGERED !!!"));
    if (replyViaSMS) {
      sendSMS(PHONE_NUMBER, "ALARM TRIGGERED! Buzzer ON & Motor cut OFF. " + getLocationText());
    }
  }
  // 3. Check ARM
  else if (rawCmd.indexOf("ARM") != -1) {
    if (isIgnitionOn()) {
      Serial.println(F("Cannot ARM: Ignition key is ON!"));
      showLCD("CANNOT ARM!", "Turn Key OFF 1st");
      if (replyViaSMS) sendSMS(PHONE_NUMBER, "Cannot ARM: Ignition switch is ON. Turn key OFF first.");
      return;
    }
    theftModeArmed = true;
    alarmActive = false;
    smsAlertSent = false;
    buzzerState = false;
    digitalWrite(BUZZER_PIN, LOW);
    setMotorAllowed(true);
    saveStateToEEPROM();
    updateDisplay();
    if (replyViaSMS) sendSMS(PHONE_NUMBER, "Bike ARMED. Monitoring ignition key.");
  }
  else if (rawCmd.indexOf("MOTOR OFF") != -1 || rawCmd.indexOf("STOP") != -1) {
    setMotorAllowed(false);
    saveStateToEEPROM();
    updateDisplay();
    if (replyViaSMS) sendSMS(PHONE_NUMBER, "Motor power cut OFF remotely.");
  }
  else if (rawCmd.indexOf("MOTOR ON") != -1 || rawCmd.indexOf("START") != -1) {
    if (alarmActive) {
      if (replyViaSMS) sendSMS(PHONE_NUMBER, "Blocked: Alarm active. Send DISARM or ALARM OFF first.");
    } else {
      setMotorAllowed(true);
      saveStateToEEPROM();
      updateDisplay();
      if (replyViaSMS) sendSMS(PHONE_NUMBER, "Motor power restored ON.");
    }
  }
  else if (rawCmd.indexOf("STATUS") != -1) {
    String msg = getStatusText();
    Serial.println(msg);
    if (replyViaSMS) sendSMS(PHONE_NUMBER, msg);
  }
  else if (rawCmd.indexOf("LOCATE") != -1) {
    String msg = "Bike Location: " + getLocationText();
    Serial.println(msg);
    if (replyViaSMS) sendSMS(PHONE_NUMBER, msg);
  }
  else if (rawCmd == "S") {
    sendSMS(PHONE_NUMBER, "Test SMS from Bike Anti-Theft System. GSM OK.");
  }
  else if (rawCmd == "D" || rawCmd == "DELETE") {
    deleteAllSMS();
  }
}

// ================= FAST SMS READER (+CMTI FALLBACK) =================
void readSMS(int index) {
  Serial.println(F("\n========== INCOMING SMS =========="));
  clearGSMBuffer();

  GSM.print(F("AT+CMGR="));
  GSM.println(index);

  String rawReply = "";
  unsigned long start = millis();

  while (millis() - start < 2000) {
    while (GSM.available()) {
      char c = GSM.read();
      Serial.write(c);
      rawReply += c;
    }
    if (rawReply.indexOf("\nOK") != -1 || rawReply.indexOf("ERROR") != -1) {
      break;
    }
  }

  clearGSMBuffer();
  GSM.print(F("AT+CMGD="));
  GSM.println(index);
  waitForResponse("OK", 1500);

  int headerStart = rawReply.indexOf("+CMGR:");
  if (headerStart != -1) {
    int headerEnd = rawReply.indexOf('\n', headerStart);
    if (headerEnd != -1) {
      String smsBody = rawReply.substring(headerEnd + 1);
      smsBody.replace("OK", "");
      smsBody.trim();

      if (smsBody.length() > 0) {
        executeCommand(smsBody, true);
      }
    }
  }
}

// ================= SETUP =================
void setup() {
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(IGNITION_PIN, INPUT_PULLUP);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.begin(9600);
  GSM.begin(GSM_BAUD);
  GPS.begin(9600);
  lcd.begin(16, 2);

  loadStateFromEEPROM();
  alarmActive = false;
  setMotorAllowed(motorAllowed);
  showLCD("Vehicle Security", "Turned On");

  Serial.println(F("\nInitializing SIM900A..."));
  delay(3000);

  sendAT("AT");
  sendAT("AT+CPIN?");
  sendAT("AT+CREG?");
  sendAT("AT+CSQ");

  sendAT("AT+CMGF=1");
  sendAT("AT+CSCS=\"GSM\"");
  sendAT("AT+CNMI=2,2,0,0,0");

  deleteAllSMS();

  stableKeyState = isIgnitionOn();
  lastRawState   = stableKeyState;
  updateDisplay();
  String msg = "";
  if(theftModeArmed){
    msg = "Vehicle Security Turned On, Mode : Theft Mode";
  }
  else{
    msg = "Vehicle Security Turned On, Mode : Owner Mode";
  }
  sendSMS(PHONE_NUMBER, msg);

  Serial.println(F("\n================================="));
  Serial.println(F(" BIKE ANTI-THEFT SYSTEM READY"));
  Serial.println(F("================================="));
  Serial.println(F("Commands: ARM, DISARM, ALARM,"));
  Serial.println(F("ALARM OFF, STOP, START, STATUS,"));
  Serial.println(F("LOCATE, S, D"));
  Serial.println(F("=================================\n"));
}

// ================= MAIN LOOP =================
void loop() {
  // 1. Instant Incoming GSM Messages (+CMT direct push + +CMTI fallback)
  GSM.listen();
  while (GSM.available()) {
    char c = GSM.read();
    Serial.write(c);

    if (c == '\n') {
      gsmLine.trim();

      if (waitingForSmsBody) {
        waitingForSmsBody = false;
        if (gsmLine.length() > 0) {
          executeCommand(gsmLine, true);
        }
      }
      else if (gsmLine.startsWith("+CMT:")) {
        waitingForSmsBody = true;
      }
      else if (gsmLine.startsWith("+CMTI:")) {
        int comma = gsmLine.lastIndexOf(',');
        if (comma >= 0) {
          int index = gsmLine.substring(comma + 1).toInt();
          if (index > 0) readSMS(index);
        }
      }
      gsmLine = "";
    }
    else if (c != '\r') {
      if (gsmLine.length() < 90) gsmLine += c;
      else gsmLine = "";
    }
  }

  // 2. Non-blocking Serial Monitor commands
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      serialLine.trim();
      if (serialLine.length() > 0) {
        executeCommand(serialLine, false);
      }
      serialLine = "";
    } else if (c != '\r') {
      serialLine += c;
    }
  }

  // 3. Debounced Ignition Key Switch Check (50ms)
  bool rawKey = isIgnitionOn();
  if (rawKey != lastRawState) {
    lastDebounceTime = millis();
    lastRawState = rawKey;
  }

  if ((millis() - lastDebounceTime) > 50) {
    if (rawKey != stableKeyState) {
      stableKeyState = rawKey;
      Serial.print(F("\nIgnition Key: "));
      Serial.println(stableKeyState ? F("ON") : F("OFF"));
      updateDisplay();
    }
  }

  // 4. Pulsed Buzzer While Alarm Active (Saves 50% power & prevents SIM900A voltage sag)
  if (alarmActive) {
    if (millis() - lastBeepToggle >= 500) {
      lastBeepToggle = millis();
      buzzerState = !buzzerState;
      digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);
    }
  }

  // 5. Theft Trigger: ARMED + Ignition Key ON -> Cut Motor, Buzzer ON, SMS Alert
  if (theftModeArmed && stableKeyState) {
    if (!alarmActive) {
      alarmActive = true;
      setMotorAllowed(false);
      digitalWrite(BUZZER_PIN, HIGH);
      updateDisplay();
      Serial.println(F("\n!!! THEFT DETECTED: IGNITION ON WHILE ARMED !!!"));
    }

    if (!smsAlertSent) {
      smsAlertSent = true;
      String alert = "THEFT ALERT! Ignition turned ON while ARMED. " + getLocationText();
      sendSMS(PHONE_NUMBER, alert);
    }
  }
}