/*
  Dự án: ESP32 phát hiện vật thể (HC-SR04) + đo nhiệt độ (AHT20) -> điều khiển LED
  Đấu nối:
    HC-SR04:  VCC -> 3.3V | GND -> GND | TRIG -> GPIO5 | ECHO -> GPIO18
    AHT20:    VCC -> 3.3V | GND -> GND | SDA -> GPIO21 | SCL -> GPIO22
    LED xanh: anode -> GPIO25 (qua trở 1k) | cathode -> GND
    LED đỏ:   anode -> GPIO26 (qua trở 1k) | cathode -> GND
    LED vàng: anode -> GPIO27 (qua trở 1k) | cathode -> GND
*/

#include <Wire.h>
#include <Adafruit_AHTX0.h>

// ---------- Cấu hình chân ----------
const int TRIG_PIN   = 5;
const int ECHO_PIN   = 18;
const int LED_GREEN  = 25;
const int LED_RED    = 26;
const int LED_YELLOW = 27;

// ---------- Ngưỡng cảnh báo ----------
const float DISTANCE_THRESHOLD_CM = 15.0;  // vật thể gần hơn -> cảnh báo (giữ theo dev)
const float TEMP_THRESHOLD_C      = 28.0;  // nhiệt độ cao hơn -> cảnh báo (giữ theo dev_a)

// ---------- Đối tượng cảm biến ----------
Adafruit_AHTX0 aht;

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);

  Wire.begin(21, 22); // SDA, SCL

  if (!aht.begin()) {
    Serial.println("Khong tim thay cam bien AHT20. Kiem tra day noi I2C.");
    while (1) delay(10);
  }
  Serial.println("Da ket noi AHT20 thanh cong.");
}

// Đo khoảng cách bằng HC-SR04, trả về cm
float readDistanceCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000UL);
  if (duration == 0) return -1.0;

  float distance = duration * 0.0343 / 2.0;
  return distance;
}

void loop() {
  // 1. Đọc khoảng cách
  float distance = readDistanceCM();

  // 2. Đọc nhiệt độ / độ ẩm từ AHT20
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp);
  float temperature = temp.temperature;

  // 3. Đánh giá trạng thái
  bool objectDetected = (distance > 0 && distance < DISTANCE_THRESHOLD_CM);
  bool tempHigh        = (temperature > TEMP_THRESHOLD_C);
  bool normal           = !objectDetected && !tempHigh;

  // 4. Điều khiển LED
  digitalWrite(LED_RED, objectDetected ? HIGH : LOW);      // Đỏ: vật thể gần
  digitalWrite(LED_YELLOW, tempHigh ? HIGH : LOW);         // Vàng: nhiệt độ cao
  digitalWrite(LED_GREEN, normal ? HIGH : LOW);            // Xanh: bình thường

  // 5. In debug ra Serial Monitor
  Serial.print("Khoang cach: ");
  if (distance > 0) Serial.print(distance); else Serial.print("loi");
  Serial.print(" cm | Nhiet do: ");
  Serial.print(temperature);
  Serial.print(" C | Do am: ");
  Serial.print(humidity.relative_humidity);
  Serial.println(" %");

  delay(300);
}