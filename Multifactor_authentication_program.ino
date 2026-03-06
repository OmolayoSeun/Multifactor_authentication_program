//#include "EEPROM.h"
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <addons/TokenHelper.h>
#include <addons/RTDBHelper.h>
#include <Keypad.h>


#define USER_EMAIL "email"
#define USER_PASSWORD "password"

#define DATABASE_URL "DATABASE_URL"
#define API_KEY "API_KEY"

#define SOLENIOD_LOCK 13
#define EEPROM_SIZE 9
#define OTP_EXPIRE_TIME 30000
#define DELAY_AFTER_DISPLAY 2000
#define BUFFER_SIZE 17
#define COUNT_DOWN 30

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;


//const char *device_password = "2025*2025#";
char device_password[BUFFER_SIZE];
const char* device_path = "multifactor_D234_X12";

char buffer[BUFFER_SIZE];

const char* ssid = "Infinix NOTE 8 OS";
const char* password = "qwertyytrewq";

const byte ROWS = 4;
const byte COLS = 4;


byte rowPins[ROWS] = { 23, 19, 18, 5 };
byte colPins[COLS] = { 17, 16, 4, 15 };

//define the cymbols on the buttons of the keypads
char hexaKeys[ROWS][COLS] = { { '1', '2', '3', 'A' },
                              { '4', '5', '6', 'B' },
                              { '7', '8', '9', 'C' },
                              { '*', '0', '#', 'D' }

};
Keypad customKeypad = Keypad(makeKeymap(hexaKeys), rowPins, colPins, ROWS, COLS);

LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  // put your setup code here, to run once:

  pinMode(SOLENIOD_LOCK, OUTPUT);


  Serial.begin(115200);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  delay(100);

  lcd.setCursor(0, 0);
  lcd.print("Multifactor Auth");

  lcd.setCursor(0, 1);
  lcd.print("By KC");

  // if (!EEPROM.begin(EEPROM_SIZE)) {
  //   lcd.clear();
  //   lcd.setCursor(0, 0);
  //   lcd.print("Failed to initia");
  //   lcd.setCursor(0, 1);
  //   lcd.print("lize EEPROM");

  //   delay(1000000);
  // }

  delay(2000);
  //device_password = EEPROM.readString(0);


  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { Serial.print("."); }

  Serial.println("Initialising firebase");
  initFirebase();
  Serial.println("Initiasing Successfull");

  //Firebase.RTDB.getString(&fbdo, "multifactor_D234_X12_password", &)

  //Firebase.RTDB.getString()

  //sprintf(device_password, "%s", Firebase.RTDB.getString(fbdo, F("/multifactor_D234_X12_password")) ? fbdo.to<const char*>() : fbdo.errorReason().c_str());

  if (Firebase.RTDB.getString(&fbdo, "/multifactor_D234_X12_password")) {
    String str_p = fbdo.stringData();
    str_p.toCharArray(device_password, sizeof(str_p));
  }


  Serial.print("Device password: ");
  Serial.println(device_password);
}

void loop() {
  // put your main code here, to run repeatedly:
  //String pwInput;
  //pwInput.reserve(20);

  uint8_t index = 0;
  uint8_t numberOfAttemptRemaining = 3;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Enter PW: ");

  lcd.setCursor(index, 1);

  while (1) {
    char customKey = customKeypad.getKey();

    switch (customKey) {
      case '1':
      case '2':
      case '3':
      case '4':
      case '5':
      case '6':
      case '7':
      case '8':
      case '9':
      case '0':
      case '*':
      case '#':  // number input
        lcd.print(customKey);
        Serial.println(customKey);
        buffer[index] = customKey;

        index++;
        lcd.setCursor(index, 1);


        //pwInput.concat(customKey);
        break;
      case 'C':  // clear
        index--;
        if (index < 0) index = 0;

        buffer[index] = '\u0000';
        lcd.setCursor(index, 1);
        lcd.print(" ");
        lcd.setCursor(index, 1);
        break;
      case 'D':  // enter
        if (strcmp(buffer, device_password) == 0) {
          Serial.println("test till here works");
          clearBuffer();
          multifactor_auth();
          return;
        } else {
          lcd.clear();
          lcd.setCursor(0, 0);
          lcd.print("Wrong Password!");
          numberOfAttemptRemaining--;

          lcd.setCursor(0, 1);
          lcd.print("Trys Remaining ");
          lcd.setCursor(15, 1);
          lcd.print(numberOfAttemptRemaining);

          // resetting parameters
          clearBuffer();
          index = 0;

          delay(DELAY_AFTER_DISPLAY);

          if (numberOfAttemptRemaining == 0) {
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Wait: ");

            for (int8_t i = COUNT_DOWN; i >= 0; i--) {
              lcd.setCursor(5, 0);
              lcd.print("  ");
              lcd.setCursor(5, 0);
              lcd.print(i);
              delay(1000);
            }
            return;
          }

          // print default interface
          lcd.clear();
          lcd.setCursor(0, 0);
          lcd.print("Enter PW: ");

          lcd.setCursor(index, 1);
        }
        break;
    }
  }



  // char customKey = customKeypad.getKey();

  // if (customKey) {
  //   Serial.println(customKey);
  // }
}

void clearBuffer() {
  for (uint8_t i = 0; i < BUFFER_SIZE; i++) {
    buffer[i] = '\u0000';
  }
}

void multifactor_auth() {

  long otpNum;  // = random(100000, 1000000);
  long prevTime = 0;
  char otp[7];
  uint8_t index = 0;
  int8_t countDown = 0;
  int8_t trys = 8;

  //Serial.printf("OTP : %ld\n\n", otp);

  //bool otpIsUpated = false;

  while (1) {

    if (countDown <= 0) {
      otpNum = random(100000, 1000000);
      sprintf(otp, "%ld", otpNum);
      index = 0;
      clearBuffer();

      countDown = COUNT_DOWN;

      Serial.print("OTP: ");
      Serial.println(otp);

      lcd.clear();
      lcd.setCursor(0, 0);

      if (!update_OTP(otp)) {
        lcd.print("OTP Failed!");
        delay(DELAY_AFTER_DISPLAY);
        return;
      }

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Enter OTP: ");
      lcd.setCursor(index, 1);
      prevTime = millis();
    }

    if (millis() - prevTime >= 1000) {
      countDown--;
      lcd.setCursor(14, 0);
      lcd.print("  ");
      lcd.setCursor(14, 0);
      lcd.print(countDown);
      lcd.setCursor(index, 1);

      prevTime = millis();
    }

    char customKey = customKeypad.getKey();

    switch (customKey) {
      case '1':
      case '2':
      case '3':
      case '4':
      case '5':
      case '6':
      case '7':
      case '8':
      case '9':
      case '0':  // number input
        lcd.print(customKey);
        Serial.println(customKey);
        buffer[index] = customKey;

        index++;
        lcd.setCursor(index, 1);


        break;
      case 'C':  // clear
        index--;
        if (index < 0) index = 0;

        buffer[index] = '\u0000';
        lcd.setCursor(index, 1);
        lcd.print(" ");
        lcd.setCursor(index, 1);
        break;
      case 'D':  // enter
        if (strcmp(otp, buffer) == 0) {
          lcd.clear();
          lcd.setCursor(2, 0);
          lcd.print("Device Opened");
          delay(500);
          digitalWrite(SOLENIOD_LOCK, HIGH);
          delay(DELAY_AFTER_DISPLAY);
          digitalWrite(SOLENIOD_LOCK, LOW);
          return;
        } else {
          trys--;
          lcd.clear();
          lcd.setCursor(0, 0);
          if (trys == 0) {

            lcd.print("Faled");
            delay(DELAY_AFTER_DISPLAY);
            return;
          } else {
            lcd.print("Failed try again");
            delay(DELAY_AFTER_DISPLAY);
            clearBuffer();
            index = 0;

            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Enter OTP: ");
            lcd.setCursor(index, 1);
          }
        }

        break;
    }
  }
}

void initFirebase() {
  Serial.println("Start initFirebase()");
  config.api_key = API_KEY;
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;
  config.database_url = DATABASE_URL;
  config.token_status_callback = tokenStatusCallback;


  config.timeout.wifiReconnect = 10 * 1000;
  config.timeout.socketConnection = 10 * 1000;
  config.timeout.serverResponse = 10 * 1000;
  config.timeout.rtdbKeepAlive = 45 * 1000;
  config.timeout.rtdbStreamReconnect = 1 * 1000;
  config.timeout.rtdbStreamError = 3 * 1000;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  Firebase.setDoubleDigits(5);

  //timeClient.begin();
  //timeClient.setTimeOffset(0);
  Serial.println("Ending initFirebase()");
}

bool update_OTP(char* otp) {
  if (WiFi.status() == WL_CONNECTED) {
    //timeClient.update();

    //json.set("otp", otp);
    //json.set("time", String(timeClient.getEpochTime()));

    if (Firebase.RTDB.setString(&fbdo, device_path, otp)) return true;
    else return false;

  } else return false;
}
