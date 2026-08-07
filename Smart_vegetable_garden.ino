#define ERA_DEBUG
#define DEFAULT_MQTT_HOST "mqtt1.eoh.io"
// Thay bằng Auth Token thật của bạn trên ERa
#define ERA_AUTH_TOKEN "ab2fe31b-6eda-4bb6-a915-503bd92bf4f1"

#include <Arduino.h>
#include <ERa.hpp>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

// Thông tin WiFi
const char ssid[] = "iPhone";
const char pass[] = "1234567890";

// ================= CẤU HÌNH PHẦN CỨNG =================
LiquidCrystal_I2C lcd(0x27, 16, 2); 

#define FIRE_PIN 32          
#define SOIL_PIN 33          
#define LIGHT_PIN 34         
#define DHT_PIN 4            

#define LED_RED 25           
#define LED_GREEN 27         

// Relay 1 (Active HIGH)
#define RELAY1_IN1_LIGHT 19   
#define RELAY1_IN2_BUZZER 18  
#define RELAY1_ON HIGH
#define RELAY1_OFF LOW

// Relay 2 (Active LOW)
#define RELAY2_IN1_PUMP 26   
#define RELAY2_IN2_FAN 13    
#define RELAY2_ON LOW
#define RELAY2_OFF HIGH

#define DHTTYPE DHT11
DHT dht(DHT_PIN, DHTTYPE);

// ================= NGƯỠNG BÁO ĐỘNG =================
const int FIRE_THRESHOLD = 1500; 
const int SOIL_DRY_THRESHOLD = 2500; 
const int LIGHT_DARK_THRESHOLD = 3000; 
const float TEMP_HOT_THRESHOLD = 34.0; // Đã tăng lên 34.0 để quạt không quay ở 33.2 độ

// Biến trạng thái
bool isAutoMode = true; // Mặc định chạy tự động (Đồng bộ với V10)

/* Các hàm sự kiện của ERa */
ERA_CONNECTED() {
    ERA_LOG(ERA_PSTR("ERa"), ERA_PSTR("ERa connected!"));
}
ERA_DISCONNECTED() {
    ERA_LOG(ERA_PSTR("ERa"), ERA_PSTR("ERa disconnected!"));
}

// ================= HÀM XỬ LÝ LOGIC CHÍNH =================
// Hàm này được ERa gọi mỗi 1 giây (thay thế cho vòng lặp loop có delay)
void timerEvent() {
    int fireValue = analogRead(FIRE_PIN);
    int soilValue = analogRead(SOIL_PIN); 
    int lightValue = analogRead(LIGHT_PIN); 
    float temp = dht.readTemperature(); 
    float hum = dht.readHumidity();     

    // Đẩy dữ liệu cảm biến lên ERa Dashboard
    ERa.virtualWrite(V0, temp);
    ERa.virtualWrite(V1, hum);
    ERa.virtualWrite(V2, soilValue);
    ERa.virtualWrite(V3, lightValue);
    ERa.virtualWrite(V4, fireValue);

    String activeDevices = ""; 

    // ---- XỬ LÝ ƯU TIÊN: CẢNH BÁO CHÁY ----
    if (fireValue < FIRE_THRESHOLD) {
        digitalWrite(LED_RED, HIGH);
        digitalWrite(LED_GREEN, LOW);
        digitalWrite(RELAY1_IN2_BUZZER, RELAY1_ON); 
        digitalWrite(RELAY1_IN1_LIGHT, RELAY1_OFF); 
        digitalWrite(RELAY2_IN1_PUMP, RELAY2_OFF); 
        digitalWrite(RELAY2_IN2_FAN, RELAY2_OFF); 

        lcd.setCursor(0, 0);
        lcd.print("!!! CO CHAY !!! ");
        lcd.setCursor(0, 1);
        lcd.print(" NGAT THIET BI  ");
        
        // Cập nhật trạng thái cháy lên app
        ERa.virtualWrite(V8, 1); // Báo động bật
    } 
    else {
        // ---- TRẠNG THÁI BÌNH THƯỜNG ----
        digitalWrite(LED_RED, LOW);
        digitalWrite(LED_GREEN, HIGH);
        digitalWrite(RELAY1_IN2_BUZZER, RELAY1_OFF);
        ERa.virtualWrite(V8, 0); // Báo động tắt

        // Chỉ tự động điều khiển thiết bị nếu đang ở chế độ Auto
        if (isAutoMode) {
            // Tưới tiêu
            if (soilValue > SOIL_DRY_THRESHOLD) { 
                digitalWrite(RELAY2_IN1_PUMP, RELAY2_ON); 
            } else { 
                digitalWrite(RELAY2_IN1_PUMP, RELAY2_OFF); 
            }

            // Điều hòa
            if (!isnan(temp) && temp > TEMP_HOT_THRESHOLD) {
                digitalWrite(RELAY2_IN2_FAN, RELAY2_ON); 
            } else {
                digitalWrite(RELAY2_IN2_FAN, RELAY2_OFF); 
            }

            // Bù sáng
            if (lightValue > LIGHT_DARK_THRESHOLD) {
                digitalWrite(RELAY1_IN1_LIGHT, RELAY1_ON); 
            } else {
                digitalWrite(RELAY1_IN1_LIGHT, RELAY1_OFF); 
            }
        }

        // Đọc lại trạng thái thực tế của chân digital để gửi lên App (cập nhật đồng bộ)
        // Relay 2 kích mức LOW nên trạng thái thực tế = ngược với digitalRead
        bool pumpState = (digitalRead(RELAY2_IN1_PUMP) == RELAY2_ON);
        bool fanState = (digitalRead(RELAY2_IN2_FAN) == RELAY2_ON);
        bool lightState = (digitalRead(RELAY1_IN1_LIGHT) == RELAY1_ON);
        
        ERa.virtualWrite(V5, pumpState);
        ERa.virtualWrite(V6, fanState);
        ERa.virtualWrite(V7, lightState);

        if (pumpState) activeDevices += "BOM ";
        if (fanState) activeDevices += "QUAT ";
        if (lightState) activeDevices += "DEN";

        // ================= ĐOẠN TỐI ƯU HIỂN THỊ LCD =================
        // Dòng 1: Nhiệt độ & Độ ẩm
        lcd.setCursor(0, 0);
        if (isnan(temp)) {
            lcd.print("Loi cam bien DHT  ");
        } else {
            // Tạo chuỗi có định dạng: "T:33C H:72%"
            String line1 = "T:" + String((int)temp) + "C  H:" + String((int)hum) + "%";
            // Bù thêm khoảng trắng cho đủ 16 ký tự để xóa mờ chữ cũ
            while (line1.length() < 16) line1 += " "; 
            lcd.print(line1.substring(0, 16)); 
        }
        
        // Dòng 2: Trạng thái thiết bị
        lcd.setCursor(0, 1);
        String line2 = "";
        if (activeDevices == "") {
            line2 = "Trang thai: TOT ";
        } else {
            line2 = "ON: " + activeDevices;
        }
        
        // Bù thêm khoảng trắng và cắt cứng đúng 16 ký tự để chống tràn RAM của LCD
        while (line2.length() < 16) line2 += " ";
        lcd.print(line2.substring(0, 16)); 
        // ============================================================
    }
}

// ================= HÀM NHẬN LỆNH TỪ APP ERA =================

// Nút gạt chuyển đổi Auto / Manual (Chân V10)
// Nút gạt chuyển đổi Auto / Manual (Chân V10)
ERA_WRITE(V10) {
    isAutoMode = param.getInt(); 
    
    // Nếu chuyển từ Auto sang Manual (isAutoMode == 0) -> Tắt hết thiết bị
    if (!isAutoMode) {
        // 1. Tắt Relay phần cứng
        digitalWrite(RELAY1_IN1_LIGHT, RELAY1_OFF);
        digitalWrite(RELAY2_IN1_PUMP, RELAY2_OFF);
        digitalWrite(RELAY2_IN2_FAN, RELAY2_OFF);
        
        // 2. Cập nhật lại các nút công tắc trên App ERa về trạng thái OFF (0)
        ERa.virtualWrite(V5, 0);
        ERa.virtualWrite(V6, 0);
        ERa.virtualWrite(V7, 0);
    }
}
// Nút điều khiển Bơm (Chân V5)
ERA_WRITE(V5) {
    if (!isAutoMode) {
        int state = param.getInt();
        digitalWrite(RELAY2_IN1_PUMP, state ? RELAY2_ON : RELAY2_OFF);
    }
}

// Nút điều khiển Quạt (Chân V6)
ERA_WRITE(V6) {
    if (!isAutoMode) {
        int state = param.getInt();
        digitalWrite(RELAY2_IN2_FAN, state ? RELAY2_ON : RELAY2_OFF);
    }
}

// Nút điều khiển Đèn (Chân V7)
ERA_WRITE(V7) {
    if (!isAutoMode) {
        int state = param.getInt();
        digitalWrite(RELAY1_IN1_LIGHT, state ? RELAY1_ON : RELAY1_OFF);
    }
}

void setup() {
    Serial.begin(115200);
    Wire.begin();
    lcd.init();       
    lcd.backlight();  

    pinMode(LED_RED, OUTPUT);
    pinMode(LED_GREEN, OUTPUT);
    pinMode(RELAY1_IN1_LIGHT, OUTPUT); 
    pinMode(RELAY1_IN2_BUZZER, OUTPUT);
    pinMode(RELAY2_IN1_PUMP, OUTPUT); 
    pinMode(RELAY2_IN2_FAN, OUTPUT); 

    digitalWrite(LED_RED, LOW);
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(RELAY1_IN1_LIGHT, RELAY1_OFF); 
    digitalWrite(RELAY1_IN2_BUZZER, RELAY1_OFF);
    digitalWrite(RELAY2_IN1_PUMP, RELAY2_OFF); 
    digitalWrite(RELAY2_IN2_FAN, RELAY2_OFF); 

    dht.begin(); 

    lcd.setCursor(0, 0);
    lcd.print("Ket noi WiFi...");
    
    // Khởi tạo WiFi và kết nối ERa
    ERa.setScanWiFi(true);
    ERa.begin(ssid, pass);
    
    // Đăng ký gọi hàm timerEvent mỗi 1000ms (1 giây)
    ERa.addInterval(1000L, timerEvent);
    
    lcd.clear();
}

void loop() {
    // Chỉ duy trì kết nối ERa, không được để code blocking (delay) ở đây
    ERa.run();
}
