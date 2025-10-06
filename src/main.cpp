#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

// 함수 선언
void encoderISR();
void handleEncoder();
void setAllPixels(uint8_t r, uint8_t g, uint8_t b);

// 핀 정의
#define LED_PIN       5    // NeoPixel 데이터 핀 (D5)
#define ENCODER_CLK   2    // 로터리 엔코더 CLK 핀 (D2)
#define ENCODER_DT    3    // 로터리 엔코더 DT 핀 (D3)

// NeoPixel 설정
#define NUM_PIXELS    120  // LED 개수 (필요에 따라 변경)
#define PIXEL_TYPE    (NEO_GRB + NEO_KHZ800)

// NeoPixel 객체 생성
Adafruit_NeoPixel strip(NUM_PIXELS, LED_PIN, PIXEL_TYPE);

// 변수들
volatile bool encoderChanged = false;
volatile int encoderPos = 0;
int lastEncoderPos = 0;
int lastCLK = HIGH;
int lastDT = HIGH;
int brightness = 128;        // 초기 밝기 (0-255)
int maxBrightness = 255;     // 최대 밝기
int minBrightness = 0;       // 최소 밝기 (0이면 완전히 꺼짐)
int brightnessStep = 25;     // 밝기 조정 단계 (1칸당 25씩)

unsigned long lastEncoderTime = 0;
const unsigned long encoderDelay = 20;  // 엔코더 디바운싱 지연 (빠른 응답)

void setup() {
  Serial.begin(9600);
  
  // 핀 모드 설정
  pinMode(ENCODER_CLK, INPUT_PULLUP);
  pinMode(ENCODER_DT, INPUT_PULLUP);
  
  // 초기 상태 읽기
  lastCLK = digitalRead(ENCODER_CLK);
  lastDT = digitalRead(ENCODER_DT);
  
  // 인터럽트 설정 (CLK와 DT 둘 다)
  attachInterrupt(digitalPinToInterrupt(ENCODER_CLK), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENCODER_DT), encoderISR, CHANGE);
  
  // NeoPixel 초기화
  strip.begin();
  strip.show(); // 모든 픽셀 OFF로 초기화
  strip.setBrightness(brightness);
  
  // 초기 색상 설정 (흰색)
  setAllPixels(255, 255, 255);
  
  Serial.println("NeoPixel 밝기 조절기 시작!");
  Serial.print("초기 밝기: ");
  Serial.println(brightness);
}

void loop() {
  // 로터리 엔코더 변화 감지
  if (encoderChanged) {
    handleEncoder();
    encoderChanged = false;
  }
  
  delay(1); // 매우 짧은 지연으로 빠른 응답
}

// 로터리 엔코더 인터럽트 서비스 루틴
void encoderISR() {
  // 더 빠른 디바운싱을 위한 시간 체크
  unsigned long currentTime = millis();
  if (currentTime - lastEncoderTime > 2) {
    int currentCLK = digitalRead(ENCODER_CLK);
    int currentDT = digitalRead(ENCODER_DT);
    
    // CLK가 falling edge일 때만 처리 (더 안정적이고 빠름)
    if (lastCLK == HIGH && currentCLK == LOW) {
      if (currentDT == HIGH) {
        encoderPos++;  // 시계방향
      } else {
        encoderPos--;  // 반시계방향
      }
      encoderChanged = true;
      lastEncoderTime = currentTime;
    }
    
    lastCLK = currentCLK;
    lastDT = currentDT;
  }
}

// 로터리 엔코더 처리
void handleEncoder() {
  if (encoderPos != lastEncoderPos) {
    int direction = encoderPos - lastEncoderPos;
    
    if (direction > 0) {
      // 시계방향 회전 - 밝기 증가
      brightness += brightnessStep;
      if (brightness > maxBrightness) {
        brightness = maxBrightness;
      }
    } else if (direction < 0) {
      // 반시계방향 회전 - 밝기 감소  
      brightness -= brightnessStep;
      if (brightness < minBrightness) {
        brightness = minBrightness;
      }
    }
    
    // 밝기 적용
    strip.setBrightness(brightness);
    
    // 밝기가 0이 아닐 때는 색상을 다시 설정
    if (brightness > 0) {
      setAllPixels(255, 255, 255);  // 흰색으로 다시 설정
    } else {
      // 밝기가 0일 때는 모든 픽셀을 꺼짐
      for (int i = 0; i < NUM_PIXELS; i++) {
        strip.setPixelColor(i, strip.Color(0, 0, 0));
      }
      strip.show();
    }
    
    // 시리얼 모니터에 현재 밝기 출력
    Serial.print("밝기: ");
    Serial.print(brightness);
    Serial.print(" (");
    Serial.print((brightness * 100) / 255);
    Serial.print("%)");
    if (brightness == 0) {
      Serial.println(" - LED 꺼짐");
    } else {
      Serial.println();
    }
    
    lastEncoderPos = encoderPos;
  }
}

// 모든 픽셀을 지정된 색상으로 설정
void setAllPixels(uint8_t r, uint8_t g, uint8_t b) {
  for (int i = 0; i < NUM_PIXELS; i++) {
    strip.setPixelColor(i, strip.Color(r, g, b));
  }
  strip.show();
}