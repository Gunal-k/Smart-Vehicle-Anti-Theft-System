#include <SoftwareSerial.h>

SoftwareSerial GSM(7, 8);  // UNO RX (to 5VT), UNO TX (to 5VR)

const long GSM_BAUD = 19200;
const char PHONE_NUMBER[] = "+91XXXXXXXXXX";  // CHANGE TO YOUR PHONE NUMBER

String gsmLine = "";
bool waitingForSmsBody = false;

// =============================
// CLEAR GSM BUFFER
// =============================
void clearGSMBuffer() {
  while (GSM.available()) {
    GSM.read();
  }
}

// =============================
// SEND AT COMMAND
// =============================
void sendAT(String command, unsigned long waitTime = 1000) {
  Serial.print("\n> ");
  Serial.println(command);

  GSM.println(command);

  unsigned long start = millis();
  while (millis() - start < waitTime) {
    while (GSM.available()) {
      Serial.write(GSM.read());
    }
  }
}

// =============================
// WAIT FOR RESPONSE
// =============================
bool waitForResponse(String expected, unsigned long timeout) {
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

// =============================
// DELETE ALL SMS IN INBOX
// =============================
void deleteAllSMS() {
  Serial.println("\n========== CLEARING ALL SMS ==========");
  clearGSMBuffer();
  GSM.println("AT+CMGD=1,4");

  if (waitForResponse("OK", 5000)) {
    Serial.println("\nALL MESSAGES DELETED FROM SIM INBOX!");
  } else {
    Serial.println("\nFailed to clear SMS inbox.");
  }
  Serial.println("======================================");
}

// =============================
// OUTGOING SMS (With ESC Reset on Failure)
// =============================
void sendSMS(String number, String message) {
  Serial.println("\n========== OUTGOING SMS ==========");
  clearGSMBuffer();

  GSM.println("AT+CMGF=1");
  if (!waitForResponse("OK", 3000)) {
    Serial.println("\nText mode failed! Sending ESC to reset modem prompt...");
    GSM.write(27);
    delay(500);
    return;
  }

  clearGSMBuffer();

  GSM.print("AT+CMGS=\"");
  GSM.print(number);
  GSM.println("\"");

  if (!waitForResponse(">", 5000)) {
    Serial.println("\nSMS prompt not received!");
    GSM.write(27);
    return;
  }

  delay(100);
  GSM.print(message);
  delay(100);
  GSM.write(26);

  Serial.println("\nSending SMS (waiting up to 25s for network)...");

  if (waitForResponse("+CMGS:", 25000)) {
    waitForResponse("OK", 5000);
    Serial.println("\nSMS SENT SUCCESSFULLY!");
  } else {
    Serial.println("\nSMS SENDING FAILED! Cancelling prompt...");
    GSM.write(27);
  }

  Serial.println("===============================");
}

// =============================
// HANDLE EXTRACTED SMS MESSAGE
// =============================
void handleIncomingMessage(String messageText) {
  messageText.trim();
  messageText.toUpperCase();

  Serial.print(">>> EXTRACTED SMS TEXT: ");
  Serial.println(messageText);

  if (messageText == "ARM") {
    Serial.println("Action: System ARMED");
  } else if (messageText == "DISARM") {
    Serial.println("Action: System DISARMED");
  } else if (messageText == "STATUS") {
    Serial.println("Action: Sending STATUS");
  }
}

// =============================
// FAST READ & PARSE (+CMTI Fallback)
// =============================
void readSMS(int index) {
  Serial.println("\n========== INCOMING SMS ==========");
  clearGSMBuffer();

  GSM.print("AT+CMGR=");
  GSM.println(index);

  String rawReply = "";
  unsigned long start = millis();

  while (millis() - start < 1500) {
    while (GSM.available()) {
      char c = GSM.read();
      Serial.write(c);
      rawReply += c;
    }
    if (rawReply.indexOf("\nOK") != -1 || rawReply.indexOf("ERROR") != -1) {
      break;
    }
  }

  int headerStart = rawReply.indexOf("+CMGR:");
  if (headerStart != -1) {
    int headerEnd = rawReply.indexOf('\n', headerStart);
    if (headerEnd != -1) {
      String smsBody = rawReply.substring(headerEnd + 1);
      smsBody.replace("OK", "");
      smsBody.trim();

      if (smsBody.length() > 0) {
        handleIncomingMessage(smsBody);
      }
    }
  }

  GSM.print("AT+CMGD=");
  GSM.println(index);
  waitForResponse("OK", 1000);
  Serial.println("\n===============================");
}

// =============================
// HANG UP CALL
// =============================
void hangUpCall() {
  Serial.println("\n========== HANGING UP ==========");
  GSM.println("ATH");

  if (waitForResponse("OK", 3000)) {
    Serial.println("\nCALL DISCONNECTED!");
  } else {
    Serial.println("\nHang-up response not confirmed.");
  }
}

// =============================
// MAKE OUTGOING CALL
// =============================
void makeCall() {
  Serial.println("\n========== OUTGOING CALL ==========");
  clearGSMBuffer();

  GSM.print("ATD");
  GSM.print(PHONE_NUMBER);
  GSM.println(";");

  Serial.println("Dialling phone number...");
  Serial.println("Type H to hang up.");

  unsigned long start = millis();
  while (millis() - start < 30000) {
    while (GSM.available()) {
      char c = GSM.read();
      Serial.write(c);
    }

    if (Serial.available()) {
      char command = Serial.read();
      if (command == 'H' || command == 'h') {
        hangUpCall();
        return;
      }
    }
  }

  Serial.println("\nCall monitoring timeout.");
  Serial.println("Call may still be active. Type H to hang up.");
}

// =============================
// GSM INITIALIZATION
// =============================
void setup() {
  Serial.begin(9600);
  GSM.begin(GSM_BAUD);

  Serial.println("\nInitializing SIM900A...");
  delay(3000);

  sendAT("AT");
  sendAT("AT+CPIN?");
  sendAT("AT+CREG?");
  sendAT("AT+CSQ");

  sendAT("AT+CMGF=1");
  sendAT("AT+CSCS=\"GSM\"");
  sendAT("AT+CNMI=2,2,0,0,0");

  deleteAllSMS();

  Serial.println("\n=================================");
  Serial.println(" SIM900A SMS + CALL TEST READY");
  Serial.println("=================================");
  Serial.println("S = Send SMS");
  Serial.println("C = Make Call");
  Serial.println("H = Hang Up");
  Serial.println("D = Delete All SMS in Inbox");
  Serial.println("=================================\n");
}

// =============================
// MAIN LOOP
// =============================
void loop() {
  // Incoming GSM messages (Instant +CMT push + +CMTI fallback)
  while (GSM.available()) {
    char c = GSM.read();
    Serial.write(c);

    if (c == '\n') {
      gsmLine.trim();

      if (waitingForSmsBody) {
        waitingForSmsBody = false;
        if (gsmLine.length() > 0) {
          handleIncomingMessage(gsmLine);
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
      gsmLine += c;
    }
  }

  // Serial Monitor commands
  if (Serial.available()) {
    char command = Serial.read();

    if (command == 'S' || command == 's') {
      sendSMS(
        PHONE_NUMBER,
        "Test SMS from Arduino UNO + SIM900A. GSM outgoing SMS is working."
      );
    }
    else if (command == 'C' || command == 'c') {
      makeCall();
    }
    else if (command == 'H' || command == 'h') {
      hangUpCall();
    }
    else if (command == 'D' || command == 'd') {
      deleteAllSMS();
    }
  }
}