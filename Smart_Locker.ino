#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1 
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

#define SS_PIN 10
#define RST_PIN 9
#define RELAY_PIN 3
#define BUZZER_PIN 4

MFRC522 rfid(SS_PIN, RST_PIN);

// Authorized UID
byte authorizedUID[4] = {0xF1, 0xB7, 0x31, 0x03};

void setup() {
  Serial.begin(9600);
  SPI.begin();
  rfid.PCD_Init();

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);
  digitalWrite(BUZZER_PIN, LOW);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found");
    while (true);
  }

  showSmartLockerHome();
}

void loop() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    return;
  }

  Serial.print("Card UID: ");
  for (byte i = 0; i < rfid.uid.size; i++) {
    Serial.print(rfid.uid.uidByte[i], HEX);
    Serial.print(" ");
  }
  Serial.println();

  if (isAuthorized(rfid.uid.uidByte)) {
    Serial.println("Access Granted!");
    showWelcomeMessage();
    openLockerTemporarily(); // open & auto-close
  } else {
    Serial.println("Access Denied!");
    showDeniedMessage();
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  rfid.PCD_Init();  // Re-initialize RFID reader to fix stuck state
  delay(100);  // Brief delay for stabilization
}

bool isAuthorized(byte *uid) {
  for (byte i = 0; i < 4; i++) {
    if (uid[i] != authorizedUID[i]) {
      return false;
    }
  }
  return true;
}

void showWelcomeMessage() {
  display.clearDisplay();
  display.setTextSize(2);  // Better clarity
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(32, 10);  // Adjusted for center
  display.println("Welcome");
  display.setCursor(42, 35);  // Adjusted for center
  display.println("Boss");
  display.display();
}

void openLockerTemporarily() {
  digitalWrite(RELAY_PIN, LOW);  // Unlock
  delay(5000);  // Keep open for 5 seconds
  digitalWrite(RELAY_PIN, HIGH);   // Lock
  showSmartLockerHome();          // Return to home
}

void showDeniedMessage() {
  for (int i = 0; i < 5; i++) {
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(25, 10);
    display.println("Access");
    display.setCursor(25, 35);
    display.println("Denied");
    display.display();
    digitalWrite(BUZZER_PIN, HIGH);
    delay(500);

    display.clearDisplay();  // Blink off
    digitalWrite(BUZZER_PIN, LOW);
    display.display();
    delay(500);
  }

  showSmartLockerHome();
}

void showSmartLockerHome() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(30, 15);
  display.println("Smart");
  display.setCursor(25, 35);
  display.println("Locker");
  display.display();
}