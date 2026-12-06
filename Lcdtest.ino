#include <LiquidCrystal.h>

// Matches your exact pinout:
// RS = D12, E = D11, D4 = D5, D5 = D4, D6 = D3, D7 = D2
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

int counter = 0;

void setup() {
  Serial.begin(9600);
  
  // Initialize 16 columns, 2 rows
  lcd.begin(16, 2);
  lcd.clear();

  // Print static text on Row 0
  lcd.setCursor(0, 0);
  lcd.print("LCD TEST OK!");

  Serial.println("LCD initialized. Check screen and adjust VO contrast.");
}

void loop() {
  // Update Row 1 every second
  lcd.setCursor(0, 1);
  lcd.print("Count: ");
  lcd.print(counter);
  lcd.print(" sec   "); // Trailing spaces clear old digits

  counter++;
  delay(1000);
}