#include <LiquidCrystal.h>

LiquidCrystal lcd(12, 11, 5, 4, 3, 6);
#define TEMPPIN A0 
#define LED_PIN 8
#define TEMP_THRESHOLD 28.0
#define READING_COUNT 10

struct TemperatureData {
  float tempC;
  float tempF;
};

TemperatureData current_temp;

struct MinMaxData {
  float maxC;
  float minC;
};

MinMaxData tracking_temp;

void get_smoothed_reading(); 
void display_data(bool show_min_max);
void update_min_max(); 
void check_warning(TemperatureData *data_ptr); 

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2); 
  pinMode(LED_PIN, OUTPUT);
  delay(100); 
  lcd.setCursor(0, 0); 
  lcd.print("Analog Temp Monitor");
  lcd.setCursor(0, 1); 
  lcd.print("System Initialized");
  delay(2000);
  lcd.clear();
  get_smoothed_reading(); 
  tracking_temp.maxC = current_temp.tempC;
  tracking_temp.minC = current_temp.tempC;
}

void get_smoothed_reading() {
  int readings[READING_COUNT]; 
  long sum = 0;
  for (int i = 0; i < READING_COUNT; i++) {
    readings[i] = analogRead(TEMPPIN);
    delay(10);
  }
  for (int i = 0; i < READING_COUNT; i++) {
    sum += readings[i];
  }
  float avg_reading = (float)sum / READING_COUNT;
  float voltage = avg_reading * (5.0 / 1024.0);
  current_temp.tempC = (voltage - 0.5) * 100;
  current_temp.tempF = (current_temp.tempC * 9.0 / 5.0) + 32.0;
}

void check_warning(TemperatureData *data_ptr) {
  if (data_ptr->tempC >= TEMP_THRESHOLD) {
    digitalWrite(LED_PIN, HIGH);
  } else {
    digitalWrite(LED_PIN, LOW);
  }
}

void update_min_max() {
  if (current_temp.tempC > tracking_temp.maxC) {
    tracking_temp.maxC = current_temp.tempC;
  }
  if (current_temp.tempC < tracking_temp.minC) {
    tracking_temp.minC = current_temp.tempC;
  }
}

void display_data(bool show_min_max) {
  char line1[17];
  char line2[17];
  char value1_str[8]; 
  char value2_str[8];
  
  if (!show_min_max) {
    dtostrf(current_temp.tempC, 5, 1, value1_str);
    snprintf(line1, 17, "Cels: %s DEG", value1_str);
    dtostrf(current_temp.tempF, 5, 1, value2_str); 
    snprintf(line2, 17, "Fahr: %s DEG", value2_str); 
  } else {
    dtostrf(tracking_temp.maxC, 5, 1, value1_str);
    snprintf(line1, 17, "MAX: %s C", value1_str);
    dtostrf(tracking_temp.minC, 5, 1, value2_str); 
    snprintf(line2, 17, "MIN: %s C", value2_str); 
  }

  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void loop() {
  static unsigned long last_display_change = 0;
  static bool show_current = true;
  const unsigned long display_interval = 10000;

  get_smoothed_reading();
  update_min_max();
  check_warning(&current_temp);
  
  if (millis() - last_display_change >= display_interval) {
    show_current = !show_current;
    last_display_change = millis(); 
    lcd.clear();
  }

  display_data(show_current);

  Serial.print("Smoothed C: ");
  Serial.print(current_temp.tempC);
  Serial.print(" | MAX C: ");
  Serial.print(tracking_temp.maxC);
  Serial.print(" | MIN C: ");
  Serial.print(tracking_temp.minC);
  Serial.print(" | WARNING: ");
  Serial.println(digitalRead(LED_PIN) == HIGH ? "ON" : "OFF");

  delay(2000); 
}