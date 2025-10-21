#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

void handleStatus();
void handleControl();
void handleNotFound();
void handleRoot();
int analysValuePhotores(int &lightValueOld,int lightValueNew);
// Настройки WiFi
const char* ssid = "Xiaomi_DFE0";      // Замените на ваш SSID
const char* password = "01302004";  // Замените на ваш пароль

ESP8266WebServer server(80);

int photoRes = A0;
int lamp = D6;           // D6 - GPIO12 (лампа)
int btnManualAuto = D4;  // D5 - GPIO14
int btnOnOff = D3;       // D0 - GPIO16

bool flagManualAuto = true;
bool flagOnOff = true;

unsigned long lastButtonPressManual = 0;
unsigned long lastButtonPressOnOff = 0;
bool lastBtnManualState = HIGH;
bool lastBtnOnOffState = HIGH;

unsigned long lastClientHandle = 0;
//const unsigned long RESTART_TIMEOUT = 600000;// надо решить это // 10 минут
int valueAutoLampPOROG = 750; 
int lightValueOld = 1;

void setup() {
  Serial.begin(9600);
  //delay(1000); не понимаю для чего оно тут
  
  pinMode(photoRes, INPUT);
  pinMode(lamp, OUTPUT);
  pinMode(btnManualAuto, INPUT_PULLUP);
  pinMode(btnOnOff, INPUT_PULLUP);
  
  digitalWrite(lamp, LOW);
  
  // Подключаемся к WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.print("Connected! IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Failed to connect to WiFi");
    ESP.restart();
  }

  // Настраиваем веб-сервер
  server.on("/control", handleControl);
  server.on("/status", handleStatus);
  server.on("/", handleRoot);
  server.onNotFound(handleNotFound);
  
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient(); // Обрабатываем веб-запросы
  
  /* if (millis() - lastClientHandle > RESTART_TIMEOUT) { 
    Serial.println("No clients for too long, restarting...");
    ESP.restart();
  }  */ //если не было веб запросов 10 мин - перезагрузка

  bool currentBtnManual = digitalRead(btnManualAuto);
  bool currentBtnOnOff = digitalRead(btnOnOff);
  
  // Отладочная информация каждые 2 секунды
  static unsigned long lastDebug = 0;
  if (millis() - lastDebug > 5000) {
    Serial.print("DEBUG - btnManualAuto: ");
    Serial.print(currentBtnManual);
    Serial.print(" | btnOnOff: ");
    Serial.print(currentBtnOnOff);
    Serial.print(" | photoRes: ");
    Serial.print(analogRead(photoRes));
    Serial.print(" | Mode: ");
    Serial.print(flagManualAuto ? "AUTO" : "MANUAL");
    Serial.print(" | Power: ");
    Serial.println(flagOnOff ? "ON" : "OFF");
    Serial.println(lightValueOld);
    
    lastDebug = millis();
  }
  
  // Обработка кнопки режима
  if (currentBtnManual == LOW && lastBtnManualState == HIGH) {
    if (millis() - lastButtonPressManual > 50) {
      flagManualAuto = !flagManualAuto;
      Serial.print(">>> Mode changed to: ");
      Serial.println(flagManualAuto ? "AUTO" : "MANUAL");
      lastButtonPressManual = millis();
    }
  }
  lastBtnManualState = currentBtnManual;
  
  // Обработка кнопки питания
  if (currentBtnOnOff == LOW && lastBtnOnOffState == HIGH) {
    if (millis() - lastButtonPressOnOff > 50) {
      flagOnOff = !flagOnOff;
      Serial.print(">>> Power changed to: ");
      Serial.println(flagOnOff ? "ON" : "OFF");
      lastButtonPressOnOff = millis();
    }
  }
  lastBtnOnOffState = currentBtnOnOff;
  
  // Управление лампой
  if (flagOnOff) {
    if (flagManualAuto) {
      int lightValue = analogRead(photoRes);
      lightValue = analysValuePhotores(lightValueOld,lightValue);

      if (lightValue > valueAutoLampPOROG) {
        digitalWrite(lamp, HIGH);
      }
      else {
        digitalWrite(lamp, LOW);
      }
    }
    else 
    {
      digitalWrite(lamp, HIGH);
    }
  }
  else {
    digitalWrite(lamp, LOW);
  }
  delay(10);
}

// Обработчик команд управления
void handleControl() {
  //lastClientHandle = millis(); // Обновляем таймер
  
  if (server.hasArg("cmd")) {
    String command = server.arg("cmd");
    Serial.print(">>> HTTP Command: ");
    Serial.println(command);
    
    if (command == "auto") {
      flagManualAuto = true;
      server.send(200, "text/plain", "AUTO");
    }
    else if (command == "manual") {
      flagManualAuto = false;
      server.send(200, "text/plain", "MANUAL");
    }
    else if (command == "on") {
      flagOnOff = true;
      server.send(200, "text/plain", "ON");
    }
    else if (command == "off") {
      flagOnOff = false;
      server.send(200, "text/plain", "OFF");
    }
    else {
      server.send(400, "text/plain", "ERROR");
    }
  } else {
    server.send(400, "text/plain", "NO_CMD");
  }
}

void handleStatus() {
  lastClientHandle = millis();
  
  String status = String("Mode:") + (flagManualAuto ? "AUTO" : "MANUAL") + 
                 "|Power:" + (flagOnOff ? "ON" : "OFF") +
                 "|Light:" + analogRead(photoRes);
  server.send(200, "text/plain", status);
}

void handleRoot() {
  lastClientHandle = millis();
  server.send(200, "text/plain", "ESP8266 Lamp Controller");
}

void handleNotFound() {

  lastClientHandle = millis();
  server.send(404, "text/plain", "Not Found");
}

int analysValuePhotores(int &lightValueOld,int lightValueNew){

  if (abs(lightValueNew - lightValueOld) > 150) {
        lightValueOld = lightValueNew;  // Работает с оригиналом
        return lightValueNew;
    }
    return lightValueOld;
    Serial.println("старый " + lightValueOld);
}
  
  
