#include <WiFi.h>
#include <SPI.h>
#include <MFRC522.h>
#include <ESP32Servo.h>
#include <ESP_Mail_Client.h>

// --------------------------------------------------
// 1. MOBILE HOTSPOT DETAILS
// --------------------------------------------------

const char* WIFI_SSID = "YOUR_MOBILE_HOTSPOT_NAME";
const char* WIFI_PASSWORD = "YOUR_HOTSPOT_PASSWORD";

// --------------------------------------------------
// 2. GMAIL DETAILS
// --------------------------------------------------

// Gmail account used to SEND emails
#define SENDER_EMAIL "yourgmail@gmail.com"

// Google App Password (16 characters, no spaces)
#define SENDER_PASSWORD "YOUR_16_CHARACTER_APP_PASSWORD"

// Email address that RECEIVES alerts
#define RECIPIENT_EMAIL "yourgmail@gmail.com"

// Gmail SMTP server
#define SMTP_HOST "smtp.gmail.com"
#define SMTP_PORT 465

SMTPSession smtp;

// --------------------------------------------------
// 3. YOUR EXISTING ESP32 PIN CONNECTIONS
// --------------------------------------------------

#define SS_PIN       5
#define RST_PIN      27
#define PIR_PIN      13
#define SERVO_PIN    14
#define BUZZER_PIN   25
#define GREEN_LED    26
#define RED_LED      32

// --------------------------------------------------
// 4. RFID AND SERVO SETTINGS
// --------------------------------------------------

MFRC522 rfid(SS_PIN, RST_PIN);
Servo doorServo;

// Replace this example UID if your authorized card
// has a different UID.
const byte authorizedUID[4] = {
  0xD0, 0x85, 0x70, 0x5F
};

const int LOCK_ANGLE = 0;
const int UNLOCK_ANGLE = 90;

const unsigned long CARD_TIMEOUT = 5000;

// --------------------------------------------------
// 5. PROJECT VARIABLES
// --------------------------------------------------

bool doorUnlocked = false;
bool waitingForCard = false;

int lastPIRState = LOW;

unsigned long motionStartTime = 0;

// --------------------------------------------------
// 6. EMAIL STATUS CALLBACK
// --------------------------------------------------

void smtpCallback(SMTP_Status status) {
  Serial.println(status.info());

  if (status.success()) {
    Serial.println("Email sent successfully.");
    Serial.print("Successful emails: ");
    Serial.println(status.completedCount());

    Serial.print("Failed emails: ");
    Serial.println(status.failedCount());
  }
}

// --------------------------------------------------
// 7. CONNECT TO MOBILE HOTSPOT
// --------------------------------------------------

void connectWiFi() {
  Serial.println();
  Serial.print("Connecting to mobile hotspot");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - startTime < 20000) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Wi-Fi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi connection failed.");
    Serial.println("Local security functions will still work.");
  }
}

// --------------------------------------------------
// 8. SEND GMAIL NOTIFICATION
// --------------------------------------------------

void sendEmailAlert(String subject, String body) {

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Email not sent: Wi-Fi disconnected.");
    return;
  }

  Serial.println("Preparing Gmail notification...");

  MailClient.networkReconnect(true);

  smtp.debug(0);
  smtp.callback(smtpCallback);

  Session_Config config;

  config.server.host_name = SMTP_HOST;
  config.server.port = SMTP_PORT;

  config.login.email = SENDER_EMAIL;
  config.login.password = SENDER_PASSWORD;
  config.login.user_domain = F("127.0.0.1");

  // India time zone
  config.time.ntp_server = F("pool.ntp.org,time.nist.gov");
  config.time.gmt_offset = 5.5;
  config.time.day_light_offset = 0;

  SMTP_Message message;

  message.sender.name = F("ESP32 Room Security System");
  message.sender.email = SENDER_EMAIL;

  message.subject = subject;

  message.addRecipient(
    F("Room Security Owner"),
    RECIPIENT_EMAIL
  );

  message.text.content = body;
  message.text.charSet = F("utf-8");
  message.text.transfer_encoding = "base64";

  message.priority =
    esp_mail_smtp_priority::esp_mail_smtp_priority_high;

  Serial.println("Connecting to Gmail SMTP...");

  if (!smtp.connect(&config)) {
    Serial.println("Gmail SMTP connection failed.");

    Serial.print("Error: ");
    Serial.println(smtp.errorReason());

    return;
  }

  Serial.println("Connected to Gmail SMTP.");

  if (!MailClient.sendMail(&smtp, &message)) {
    Serial.println("Email sending failed.");

    Serial.print("Error: ");
    Serial.println(smtp.errorReason());
  } else {
    Serial.println("Email request completed.");
  }
}

// --------------------------------------------------
// 9. LOCK DOOR
// --------------------------------------------------

void lockDoor() {

  doorServo.write(LOCK_ANGLE);

  doorUnlocked = false;
  waitingForCard = false;

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);

  Serial.println("DOOR LOCKED");
}

// --------------------------------------------------
// 10. UNLOCK DOOR
// --------------------------------------------------

void unlockDoor() {

  doorServo.write(UNLOCK_ANGLE);

  doorUnlocked = true;
  waitingForCard = false;

  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(RED_LED, LOW);

  Serial.println("AUTHORIZED ACCESS");
  Serial.println("DOOR UNLOCKED");
}

// --------------------------------------------------
// 11. SECURITY ALERT
// --------------------------------------------------

void securityAlert(String event, String details) {

  Serial.println();
  Serial.println("!!! SECURITY ALERT !!!");
  Serial.println(event);

  // Lock the door immediately
  lockDoor();

  // Activate local alarm
  for (int i = 0; i < 10; i++) {

    digitalWrite(RED_LED, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
    delay(250);

    digitalWrite(RED_LED, LOW);
    digitalWrite(BUZZER_PIN, LOW);
    delay(250);
  }

  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  // Send email after the local alarm
  sendEmailAlert(
    "SMART ROOM SECURITY ALERT: " + event,
    "Security Alert!\n\n"
    "Event: " + event + "\n\n"
    "Details: " + details + "\n\n"
    "The door has been commanded to the locked position."
  );

  Serial.println("Security alert process completed.");
}

// --------------------------------------------------
// 12. CHECK AUTHORIZED RFID CARD
// --------------------------------------------------

bool isAuthorizedCard() {

  if (rfid.uid.size != 4) {
    return false;
  }

  for (byte i = 0; i < 4; i++) {

    if (rfid.uid.uidByte[i] != authorizedUID[i]) {
      return false;
    }
  }

  return true;
}

// --------------------------------------------------
// 13. DISPLAY SCANNED RFID UID
// --------------------------------------------------

void printCardUID() {

  Serial.print("Scanned Card UID: ");

  for (byte i = 0; i < rfid.uid.size; i++) {

    if (rfid.uid.uidByte[i] < 0x10) {
      Serial.print("0");
    }

    Serial.print(rfid.uid.uidByte[i], HEX);
    Serial.print(" ");
  }

  Serial.println();
}

// --------------------------------------------------
// 14. SETUP
// --------------------------------------------------

void setup() {

  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);

  // Initialize SPI for RFID
  SPI.begin(18, 19, 23, SS_PIN);

  rfid.PCD_Init();

  // Initialize servo
  doorServo.setPeriodHertz(50);
  doorServo.attach(SERVO_PIN, 500, 2400);

  // Start with door locked
  lockDoor();

  Serial.println();
  Serial.println("SMART ROOM SECURITY SYSTEM");
  Serial.println("--------------------------");

  // Connect to mobile hotspot
  connectWiFi();

  Serial.println("System ready.");
  Serial.println("Waiting for PIR motion...");
}

// --------------------------------------------------
// 15. MAIN LOOP
// --------------------------------------------------

void loop() {

  // -----------------------------------------------
  // A. PIR MOTION DETECTION
  // -----------------------------------------------

  int currentPIRState = digitalRead(PIR_PIN);

  if (currentPIRState == HIGH &&
      lastPIRState == LOW &&
      !doorUnlocked &&
      !waitingForCard) {

    Serial.println();
    Serial.println("Motion detected!");

    Serial.println("Scan RFID card within 5 seconds.");

    waitingForCard = true;
    motionStartTime = millis();
  }

  lastPIRState = currentPIRState;

  // -----------------------------------------------
  // B. FIVE-SECOND CARD TIMEOUT
  // -----------------------------------------------

  if (waitingForCard &&
      millis() - motionStartTime >= CARD_TIMEOUT) {

    Serial.println("No RFID card detected within 5 seconds.");

    securityAlert(
      "NO CARD DETECTED",
      "The PIR sensor detected a person, but no RFID card was scanned within 5 seconds."
    );

    return;
  }

  // -----------------------------------------------
  // C. CHECK FOR RFID CARD
  // -----------------------------------------------

  if (!rfid.PICC_IsNewCardPresent()) {
    return;
  }

  if (!rfid.PICC_ReadCardSerial()) {
    return;
  }

  printCardUID();

  // -----------------------------------------------
  // D. AUTHORIZED CARD
  // -----------------------------------------------

  if (isAuthorizedCard()) {

    Serial.println("Authorized RFID card detected.");

    // First scan: unlock only during the 5-second window
    if (waitingForCard && !doorUnlocked) {

      unlockDoor();
    }

    // Second scan: lock the door
    else if (doorUnlocked) {

      lockDoor();

      Serial.println("Door locked using authorized card.");
    }

    else {

      Serial.println(
        "Please trigger the PIR sensor before scanning."
      );
    }
  }

  // -----------------------------------------------
  // E. UNAUTHORIZED CARD
  // -----------------------------------------------

  else {

    Serial.println("Unauthorized RFID card detected.");

    securityAlert(
      "UNAUTHORIZED ACCESS",
      "An unauthorized RFID card was presented to the room security system."
    );
  }

  // Stop communication with the scanned card
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
