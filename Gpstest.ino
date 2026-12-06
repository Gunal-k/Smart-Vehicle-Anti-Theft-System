#include <LiquidCrystal.h>
#include <SoftwareSerial.h>

// LCD: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// GSM: UNO RX, UNO TX
// GSM T (TX) -> D7
// GSM R (RX) -> D8
SoftwareSerial GSM(7, 8);

// Enter your phone number
const char OWNER_NUMBER[] = "+91XXXXXXXXXX";

bool gsmOK = false;
bool networkOK = false;
int signalQuality = -1;

void showLCD(const char* line1, const char* line2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

String sendAT(const char* command, unsigned long timeout = 1500) {
  while (GSM.available()) GSM.read();

  GSM.println(command);

  String response = "";
  unsigned long start = millis();

  while (millis() - start < timeout) {
    while (GSM.available()) {
      response += (char)GSM.read();
    }
  }

  Serial.print("\n> ");
  Serial.println(command);
  Serial.println(response);

  return response;
}

void testGSM() {
  showLCD("GSM TEST", "Checking modem...");
  Serial.println("\n=== GSM TEST ===");

  // AT communication
  String at = sendAT("AT");
  gsmOK = (at.indexOf("OK") != -1);

  if (!gsmOK) {
    showLCD("GSM FAILED", "No AT response");
    return;
  }

  showLCD("GSM: OK", "Checking network");
  delay(1000);

  // Network registration
  String reg = sendAT("AT+CREG?");
  networkOK = (reg.indexOf(",1") != -1 ||
               reg.indexOf(",5") != -1);

  showLCD("NETWORK STATUS",
           networkOK ? "REGISTERED" : "NOT REGISTERED");
  delay(2000);

  // Signal strength
  String csq = sendAT("AT+CSQ");

  int pos = csq.indexOf("+CSQ:");
  if (pos != -1) {
    signalQuality = csq.substring(pos + 5).toInt();
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SIGNAL: ");

  if (signalQuality >= 0 && signalQuality <= 31) {
    lcd.print(signalQuality);
    lcd.print("/31");
  } else {
    lcd.print("UNKNOWN");
  }

  lcd.setCursor(0, 1);

  if (signalQuality == 99) {
    lcd.print("Signal unknown");
  } else if (signalQuality <= 9) {
    lcd.print("Weak signal");
  } else if (signalQuality <= 14) {
    lcd.print("Fair signal");
  } else {
    lcd.print("Good signal");
  }

  Serial.println("\n=== RESULT ===");
  Serial.print("GSM: ");
  Serial.println(gsmOK ? "OK" : "FAIL");

  Serial.print("Network: ");
  Serial.println(networkOK ? "REGISTERED" : "NOT REGISTERED");

  Serial.print("Signal quality: ");
  Serial.println(signalQuality);
}

void sendTestSMS() {
  if (!gsmOK || !networkOK) {
    showLCD("SMS NOT SENT", "GSM/Network fail");
    Serial.println("SMS test blocked: GSM/network unavailable.");
    return;
  }

  showLCD("SMS TEST", "Sending...");
  Serial.println("\n=== SMS TEST ===");

  sendAT("AT+CMGF=1");

  GSM.print("AT+CMGS=\"");
  GSM.print(OWNER_NUMBER);
  GSM.println("\"");

  unsigned long start = millis();
  bool promptReceived = false;
  String response = "";

  while (millis() - start < 5000) {
    while (GSM.available()) {
      char c = GSM.read();
      response += c;
      Serial.write(c);

      if (c == '>') promptReceived = true;
    }

    if (promptReceived) break;
  }

  if (!promptReceived) {
    showLCD("SMS FAILED", "No SMS prompt");
    Serial.println("\nNo '>' prompt from modem.");
    return;
  }

  GSM.println("GSM module test SMS from Arduino UNO.");
  GSM.write(26); // CTRL+Z

  start = millis();
  response = "";

  while (millis() - start < 15000) {
    while (GSM.available()) {
      char c = GSM.read();
      response += c;
      Serial.write(c);
    }

    if (response.indexOf("+CMGS:") != -1 &&
        response.indexOf("OK") != -1) {
      showLCD("SMS TEST: PASS", "Message sent");
      Serial.println("\nSMS SUCCESS");
      return;
    }

    if (response.indexOf("ERROR") != -1 ||
        response.indexOf("+CMS ERROR") != -1) {
      showLCD("SMS TEST FAILED", "Check Serial");
      Serial.println("\nSMS ERROR");
      return;
    }
  }

  showLCD("SMS TEST", "Timeout");
  Serial.println("\nSMS response timeout.");
}

void setup() {
  Serial.begin(115200);
  GSM.begin(19200);

  lcd.begin(16, 2);

  showLCD("GSM MODULE", "Initializing...");
  delay(2000);

  testGSM();

  Serial.println("\n============================");
  Serial.println("GSM TEST COMPLETE");
  Serial.println("Type S to send test SMS");
  Serial.println("============================");
}

void loop() {
  if (Serial.available()) {
    char command = Serial.read();

    if (command == 'S' || command == 's') {
      sendTestSMS();
    }

    if (command == 'T' || command == 't') {
      testGSM();
    }
  }
}