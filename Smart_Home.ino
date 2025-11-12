#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>
#include<LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27,16,2);
// Replace with your network credentials
const char* ssid = "Team07";
const char* password = "SmartHome";

// Replace with your Telegram Bot Token and Chat ID
#define BOTtoken "7889732477:AAFjc1rwCAoOFf7vdetBOXzZy_J7TihlkVI" // Bot Token
#define CHAT_ID "6209304238" // and 7536361877/ Your Chat ID

// Define pin connections
#define fan 14
#define light 23
#define buz 19
#define red 5
#define firePin 33
#define gasPin 32
#define rainPin 26
#define doorPin 18

WiFiClientSecure client;
UniversalTelegramBot bot(BOTtoken, client);

bool fanState = false;
bool lightState = false;
unsigned long lastMsgTime = 0;
int botRequestDelay = 1000;

void setup() {
  Serial.begin(115200);
  pinMode(fan, OUTPUT);
  pinMode(light, OUTPUT);
  pinMode(buz, OUTPUT);
  pinMode(red, OUTPUT);
  pinMode(firePin, INPUT);
  pinMode(rainPin, INPUT);
  pinMode(doorPin, INPUT_PULLUP);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Establishing");
  lcd.setCursor(0,1);
  lcd.print("Internet........");
  delay(2000);
  // Connect to Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  client.setCACert(TELEGRAM_CERTIFICATE_ROOT); // Add root certificate for api.telegram.org

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }

  Serial.println("WiFi connected");
  Serial.println(WiFi.localIP());
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Wifi Internet");
  lcd.setCursor(0,1);
  lcd.print("Connected!!!!!!!");
  lcd.clear();
  bot.sendMessage(CHAT_ID, "Home Monitoring System is now Online", "");
}

void sendAlert(String alertMessage) {
  bot.sendMessage(CHAT_ID, alertMessage, "");
}

void handleTelegramMessages() {
  int numNewMessages = bot.getUpdates(bot.last_message_received + 1);

  while (numNewMessages) {
    for (int i = 0; i < numNewMessages; i++) {
      String chat_id = String(bot.messages[i].chat_id);
      String text = bot.messages[i].text;

      if (chat_id == CHAT_ID) {
        if (text == "/start") {
          String welcome = "Welcome to Home Monitoring System.\n";
          welcome += "Commands:\n";
          welcome += "/fan_on - Turn on fan\n";
          welcome += "/fan_off - Turn off fan\n";
          welcome += "/light_on - Turn on light\n";
          welcome += "/light_off - Turn off light\n";
          welcome += "/current - Get current consumption\n";
          bot.sendMessage(CHAT_ID, welcome, "");
        } else if (text == "/fan_on") {
          fanState = true;
          digitalWrite(fan, HIGH);
          bot.sendMessage(CHAT_ID, "Fan is turned ON", "");
        } else if (text == "/fan_off") {
          fanState = false;
          digitalWrite(fan, LOW);
          bot.sendMessage(CHAT_ID, "Fan is turned OFF", "");
        } else if (text == "/light_on") {
          lightState = true;
          digitalWrite(light, HIGH);
          bot.sendMessage(CHAT_ID, "Light is turned ON", "");
        } else if (text == "/light_off") {
          lightState = false;
          digitalWrite(light, LOW);
          bot.sendMessage(CHAT_ID, "Light is turned OFF", "");
        } else if (text == "/current") {
          int current = 0;
          if (fanState) current += 20;
          if (lightState) current += 20;
          bot.sendMessage(CHAT_ID, "Current consumption: " + String(current) + "mA", "");
        }
      }
    }
    numNewMessages = bot.getUpdates(bot.last_message_received + 1);
  }
}

void monitorSensors() {
  int fire = digitalRead(firePin);
  int gas = analogRead(gasPin);
  int rain = digitalRead(rainPin);
  int door = digitalRead(doorPin);
  if (gas < 1000) gas = 1000;
  if (gas > 1800) gas = 1800;
  gas = map(gas, 1000, 2500, 0, 100);
  Serial.println(gas);
  //Serial.println(rain);
  if(rain==0 || fire==0 || gas>30){
    digitalWrite(red, HIGH);
    digitalWrite(buz, HIGH);
  }
  else {
    digitalWrite(red, LOW);
    digitalWrite(buz, LOW);
    lcd.clear();
  }
  if (fire == LOW) {
    sendAlert("Fire detected!");
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Fire detected");
    lcd.setCursor(0,1);
    lcd.print("   ######    ");
    delay(1000);
  } 
  if (gas > 30) {
    sendAlert("Gas leakage detected!");
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("  Gas Leaked");
    lcd.setCursor(0,1);
    lcd.print("   ######    ");
    delay(1000);
  }
  if (rain==0) {
    sendAlert("Rain detected!");
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Rain detected");
    lcd.setCursor(0,1);
    lcd.print("   ######    ");
    delay(1000);
  }
  if (door == HIGH) {
    sendAlert("Door is opened!");
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print(" Door Opened");
    lcd.setCursor(0,1);
    lcd.print("   ######    ");
    delay(1000);
  } 
}

void loop() {
  if (millis() > lastMsgTime + botRequestDelay) {
    handleTelegramMessages();
    monitorSensors();
    lastMsgTime = millis();
  }
}
