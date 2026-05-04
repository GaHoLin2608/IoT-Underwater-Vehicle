#include <ESP32_Servo.h>
#include <Bluepad32.h>


// ================= PIN CONNECTIONS =================


// LED
const int ledPin = 2;


// -------- L298N Motor A (右馬達) --------
const int ENA = 25;   // PWM
const int IN1 = 27;
const int IN2 = 26;


// -------- L298N Motor B (左馬達) --------
const int ENB = 32;   // PWM
const int IN3 = 14;
const int IN4 = 33;


// ================= PWM SETTINGS =================
const int channelA = 0;
const int channelB = 1;
const int freq = 1000;
const int resolution = 9;   // 0~511


// ================= 電源開關 =================
const int TPS_EN = 23;
bool powerOn = false;
bool lastButtonState = false;
unsigned long lastToggleTime = 0;


// ================= OBJECTS =================
ControllerPtr myControllers[BP32_MAX_GAMEPADS];


// ================= 全域速度 =================
int motorASpeed = 0;
int motorBSpeed = 0;


// ================= SETUP =================
void setup() {
  Serial.begin(115200);


  Serial.printf("Firmware: %s\n", BP32.firmwareVersion());


  pinMode(ledPin, OUTPUT);


  // Motor direction pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);


  // PWM setup
  ledcSetup(channelA, freq, resolution);
  ledcAttachPin(ENA, channelA);


  ledcSetup(channelB, freq, resolution);
  ledcAttachPin(ENB, channelB);


  ledcWrite(channelA, 0);
  ledcWrite(channelB, 0);


  // 電源控制（啟動一定是關）
  pinMode(TPS_EN, OUTPUT);
  digitalWrite(TPS_EN, LOW);


  // Bluepad32
  BP32.setup(&onConnectedController, &onDisconnectedController);
  BP32.forgetBluetoothKeys();
  BP32.enableVirtualDevice(false);
}


// ================= MOTOR FUNCTIONS =================
void motorAForward(int speed) {
  ledcWrite(channelA, 0);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  delayMicroseconds(50);
  ledcWrite(channelA, speed);
}


void motorAReverse(int speed) {
  ledcWrite(channelA, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  delayMicroseconds(50);
  ledcWrite(channelA, speed);
}


void motorAStop() {
  ledcWrite(channelA, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
}


void motorBForward(int speed) {
  ledcWrite(channelB, 0);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  delayMicroseconds(50);
  ledcWrite(channelB, speed);
}


void motorBReverse(int speed) {
  ledcWrite(channelB, 0);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  delayMicroseconds(50);
  ledcWrite(channelB, speed);
}


void motorBStop() {
  ledcWrite(channelB, 0);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}


// ================= BLUEPAD CALLBACKS =================
void onConnectedController(ControllerPtr ctl) {
  for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
    if (myControllers[i] == nullptr) {
      myControllers[i] = ctl;
      Serial.printf("Controller connected, index=%d\n", i);
      return;
    }
  }
}


void onDisconnectedController(ControllerPtr ctl) {
  for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
    if (myControllers[i] == ctl) {
      myControllers[i] = nullptr;
      Serial.printf("Controller disconnected, index=%d\n", i);
      return;
    }
  }
}


// ================= GAMEPAD PROCESS =================
void processGamepad(ControllerPtr ctl) {
  int ly = ctl->axisY();     // 左搖桿 Y
  int rx = ctl->axisRX();    // 右搖桿 X


  // ===== 電源切換（PS4 X）=====
  bool buttonNow = ctl->buttons() & 0x0001;
  if (buttonNow && !lastButtonState && millis() - lastToggleTime > 300) {
    powerOn = !powerOn;
    digitalWrite(TPS_EN, powerOn ? HIGH : LOW);
    Serial.println(powerOn ? "POWER ON" : "POWER OFF");
    lastToggleTime = millis();
  }
  lastButtonState = buttonNow;


  // LED 指示
  digitalWrite(ledPin, powerOn ? HIGH : LOW);


  // 若沒開電，強制停馬達
  if (!powerOn) {
    motorAStop();
    motorBStop();
    return;
  }


  // ===== Motor A（右）=====
  if (rx < -25) {
    motorASpeed = map(rx, -508, -25, 510, 0);
  } else if (rx > 25) {
    motorASpeed = -map(rx, 25, 512, 0, 510);
  } else {
    motorASpeed = 0;
  }


  // ===== Motor B（左）=====
  if (ly < -25) {
    motorBSpeed = map(ly, -508, -25, 510, 0);
  } else if (ly > 25) {
    motorBSpeed = -map(ly, 25, 512, 0, 510);
  } else {
    motorBSpeed = 0;
  }


  // ===== 輸出 Motor A =====
  if (motorASpeed > 0) {
    motorAForward(constrain(motorASpeed, 0, 510));
  } else if (motorASpeed < 0) {
    motorAReverse(constrain(-motorASpeed, 0, 510));
  } else {
    motorAStop();
  }


  // ===== 輸出 Motor B =====
  if (motorBSpeed > 0) {
    motorBForward(constrain(motorBSpeed, 0, 510));
  } else if (motorBSpeed < 0) {
    motorBReverse(constrain(-motorBSpeed, 0, 510));
  } else {
    motorBStop();
  }


  Serial.printf("LY=%d  RX=%d\n", ly, rx);
}


// ================= PROCESS ALL CONTROLLERS =================
void processControllers() {
  for (auto ctl : myControllers) {
    if (ctl && ctl->isConnected() && ctl->hasData()) {
      if (ctl->isGamepad()) {
        processGamepad(ctl);
      }
    }
  }
}


// ================= LOOP =================
void loop() {
  BP32.update();
  processControllers();
  delay(10);
}