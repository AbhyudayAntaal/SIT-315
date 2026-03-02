#include <Wire.h>
#include <BH1750.h>

const uint8_t pirPin = 8;   
const uint8_t ldrPin = 9;   

BH1750 lightMeter;

volatile bool pirState = false, ldrState = false;
volatile bool pirChanged = false, ldrChanged = false;
volatile bool timer5secFlag = false;

unsigned long lastPirReportMs = 0;
const unsigned long pirReportDebounceMs = 1000; 

void setup() {
  Serial.begin(9600);

  pinMode(pirPin, INPUT);
  pinMode(ldrPin, INPUT);
  pirState = digitalRead(pirPin);
  ldrState = digitalRead(ldrPin);

  PCICR |= (1 << PCIE0);                  
  PCMSK0 |= (1 << PCINT0) | (1 << PCINT1); 

  noInterrupts();
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1  = 0;
  OCR1A = 62499;             
  TCCR1B |= (1 << WGM12);    
  TCCR1B |= (1 << CS12);     
  TIMSK1 |= (1 << OCIE1A);   
  interrupts();

  Wire.begin();
  lightMeter.begin();
  Serial.println("System initialized. PIR + LDR + BH1750 active.");
  Serial.println("Note: PIR sensors usually need ~30-60s warm-up when powered on.");
}

ISR(PCINT0_vect) {
  bool currentPir = digitalRead(pirPin);
  bool currentLdr = digitalRead(ldrPin);
  if (currentPir != pirState) {
    pirState = currentPir;
    pirChanged = true;
  }
  if (currentLdr != ldrState) {
    ldrState = currentLdr;
    ldrChanged = true;
  }
}

ISR(TIMER1_COMPA_vect) {
  static uint8_t secCount = 0;
  secCount++;
  if (secCount >= 5) {
    secCount = 0;
    timer5secFlag = true;  
  }
}

void loop() {
  unsigned long now = millis();

  if (pirChanged || ldrChanged) {
    if (ldrChanged) {
      ldrChanged = false;
      Serial.print("Ambient: ");
      Serial.println(ldrState ? "BRIGHT" : "DARK");
    }

    if (pirChanged) {
      pirChanged = false;
      if (now - lastPirReportMs >= pirReportDebounceMs) {
        lastPirReportMs = now;
        Serial.print("PIR: ");
        Serial.println(pirState ? "MOTION" : "NO MOTION");
      }
    }

    if (pirState && !ldrState) {
      Serial.println("Alert: Motion detected in dark!");
    }
  }

  if (timer5secFlag) {
    timer5secFlag = false;
    float lux = lightMeter.readLightLevel();
    Serial.print("Light: ");
    Serial.print(lux);
    Serial.println(" lx");
  }
}