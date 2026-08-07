#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// ================= CẤU HÌNH MÀN HÌNH LCD =================
LiquidCrystal_I2C lcd(0x27, 16, 2); 

// ================= KHAI BÁO CHÂN GPIO =================
#define FIRE_PIN 32          // Cảm biến Lửa
#define SOIL_PIN 33          // Cảm biến Độ ẩm đất
#define LIGHT_PIN 34         // Cảm biến Ánh sáng (MỚI THÊM)
#define DHT_PIN 4            // Cảm biến DHT11

#define LED_RED 25           
#define LED_GREEN 27         

// Module Relay 1 (Màu đỏ) -> Active HIGH (Đèn & Còi)
#define RELAY1_IN1_LIGHT 19   // Relay Đèn (MỚI THÊM)
#define RELAY1_IN2_BUZZER 18  // Relay Còi báo cháy
#define RELAY1_ON HIGH
#define RELAY1_OFF LOW

// Module Relay 2 (Màu đen/xanh) -> Active LOW (Bơm & Quạt)
#define RELAY2_IN1_PUMP 26   
#define RELAY2_IN2_FAN 13    
#define RELAY2_ON LOW
#define RELAY2_OFF HIGH

// ================= CẤU HÌNH DHT =================
#define DHTTYPE DHT11
DHT dht(DHT_PIN, DHTTYPE);

// ================= NGƯỠNG BÁO ĐỘNG =================
const int FIRE_THRESHOLD = 1500; 
const int SOIL_DRY_THRESHOLD = 2500; 
const int LIGHT_DARK_THRESHOLD = 3000; // Ngưỡng bật đèn khi trời tối (MỚI THÊM)
const float TEMP_HOT_THRESHOLD = 32.0; 

void setup() {
  Serial.begin(115200); 
  
  Wire.begin();
  lcd.init();       
  lcd.backlight();  

  // Khởi tạo OUTPUT
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(RELAY1_IN1_LIGHT, OUTPUT); // Khởi tạo chân Đèn
  pinMode(RELAY1_IN2_BUZZER, OUTPUT);
  pinMode(RELAY2_IN1_PUMP, OUTPUT); 
  pinMode(RELAY2_IN2_FAN, OUTPUT); 

  // Tắt thiết bị khi mới khởi động
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(RELAY1_IN1_LIGHT, RELAY1_OFF); // Tắt đèn
  digitalWrite(RELAY1_IN2_BUZZER, RELAY1_OFF);
  digitalWrite(RELAY2_IN1_PUMP, RELAY2_OFF); 
  digitalWrite(RELAY2_IN2_FAN, RELAY2_OFF); 

  dht.begin(); 

  lcd.setCursor(0, 0);
  lcd.print("He Thong Hoan Tat");
  delay(2000); 
  lcd.clear();
}

void loop() {
  int fireValue = analogRead(FIRE_PIN);
  int soilValue = analogRead(SOIL_PIN); 
  int lightValue = analogRead(LIGHT_PIN); // Đọc giá trị ánh sáng (MỚI THÊM)
  float temp = dht.readTemperature(); 
  float hum = dht.readHumidity();     

  // In ra Serial Monitor để theo dõi toàn bộ thông số
  Serial.print("Lua: "); Serial.print(fireValue);
  Serial.print(" | Dat: "); Serial.print(soilValue);
  Serial.print(" | Sang: "); Serial.print(lightValue);
  Serial.print(" | Nhiet do: "); Serial.print(temp);
  Serial.print("C | Do am: "); Serial.print(hum);
  Serial.println("%");

  String activeDevices = ""; 

  // ============ KIỂM TRA TRẠNG THÁI ============
  
  if (fireValue < FIRE_THRESHOLD) {
    // ---- TRẠNG THÁI KHẨN CẤP (CÓ CHÁY) ----
    digitalWrite(LED_RED, HIGH);
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(RELAY1_IN2_BUZZER, RELAY1_ON); 

    // BẮT BUỘC NGẮT TOÀN BỘ ĐÈN, BƠM VÀ QUẠT ĐỂ AN TOÀN
    digitalWrite(RELAY1_IN1_LIGHT, RELAY1_OFF); 
    digitalWrite(RELAY2_IN1_PUMP, RELAY2_OFF); 
    digitalWrite(RELAY2_IN2_FAN, RELAY2_OFF); 

    lcd.setCursor(0, 0);
    lcd.print("!!! CO CHAY !!! ");
    lcd.setCursor(0, 1);
    lcd.print(" NGAT THIET BI  ");
  } 
  else {
    // ---- TRẠNG THÁI BÌNH THƯỜNG / ĐA NHIỆM ----
    digitalWrite(LED_RED, LOW);
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(RELAY1_IN2_BUZZER, RELAY1_OFF); 

    // 1. XỬ LÝ TRẠNG THÁI TƯỚI TIÊU
    if (soilValue > SOIL_DRY_THRESHOLD) { 
      digitalWrite(RELAY2_IN1_PUMP, RELAY2_ON); 
      activeDevices += "BOM ";
    } else { 
      digitalWrite(RELAY2_IN1_PUMP, RELAY2_OFF); 
    }

    // 2. XỬ LÝ TRẠNG THÁI ĐIỀU HÒA
    if (!isnan(temp) && temp > TEMP_HOT_THRESHOLD) {
      digitalWrite(RELAY2_IN2_FAN, RELAY2_ON); 
      activeDevices += "QUAT ";
    } else {
      digitalWrite(RELAY2_IN2_FAN, RELAY2_OFF); 
    }

    // 3. XỬ LÝ TRẠNG THÁI BÙ SÁNG (MỚI THÊM)
    if (lightValue > LIGHT_DARK_THRESHOLD) {
      digitalWrite(RELAY1_IN1_LIGHT, RELAY1_ON); 
      activeDevices += "DEN";
    } else {
      digitalWrite(RELAY1_IN1_LIGHT, RELAY1_OFF); 
    }

    // Hiển thị màn hình LCD
    lcd.setCursor(0, 0);
    if (isnan(temp)) {
      lcd.print("Loi cam bien DHT");
    } else {
      lcd.print("T:");
      lcd.print((int)temp);
      lcd.print("C  H:");
      lcd.print((int)hum);
      lcd.print("%   "); 
    }
    
    lcd.setCursor(0, 1);
    if (activeDevices == "") {
      lcd.print("Trang thai: TOT ");
    } else {
      lcd.print("ON: " + activeDevices + "       "); 
    }
  }

  delay(1000); 
}