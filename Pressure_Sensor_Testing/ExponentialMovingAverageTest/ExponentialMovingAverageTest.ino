#include <Adafruit_BMP085.h>

Adafruit_BMP085 bmp;

const int LED = 12;
const int CAMERAMODE = 3;
const int CAMERAPWR = 6;

const float movingAverageWeight = 0.9;

// All altitude measurements are in meters and all pressure measurements are in pascals.

float seaLevelPressure;
float averageAltitude = 0;
int observationCountAltitude = 0;
float baseAltitude = -1;

const float altitudeMathSci = 92.5;
const float altitudeField1 = 59.5;
const float altitudeMyHouse = 34.4;

unsigned long cameraTimerPreviousTime = 0;

void setup() {
  // put your setup code here, to run once:
  pinMode(LED, OUTPUT);
  pinMode(CAMERAPWR, OUTPUT);
  pinMode(CAMERAMODE, OUTPUT);
  
  Serial.begin(9600);
  if (!bmp.begin()) {
	Serial.println("Could not find a valid BMP085 sensor, check wiring!");
	while (1) {}
  }
  
  seaLevelPressure = bmp.readSealevelPressure(altitudeMathSci);

  digitalWrite(CAMERAMODE, HIGH);
  digitalWrite(CAMERAPWR, HIGH);
  delay(2000);
  digitalWrite(CAMERAPWR, LOW);
  Serial.println("Camera On");
  delay(3000);
  digitalWrite(CAMERAMODE, LOW);
  delay(500);
  digitalWrite(CAMERAMODE, HIGH);
  delay(1000);
  digitalWrite(CAMERAMODE, LOW);
  delay(500);
  digitalWrite(CAMERAMODE, HIGH);
  delay(6000);
}

void loop() {
  // put your main code here, to run repeatedly:
  unsigned long time = millis();

  updateAltitude();
  if(observationCountAltitude == 250) {
    baseAltitude = averageAltitude;
  }
  if(baseAltitude != -1) {
    float deltaAltitude = averageAltitude - baseAltitude;
    if(observationCountAltitude % 50 == 0) {
      Serial.println(deltaAltitude);
    }
    if(deltaAltitude >= 2.0) {
      const long photoInterval = 500;
      const long turnOffCameraInterval = 100;
      digitalWrite(LED, HIGH);
      if(time - cameraTimerPreviousTime >= photoInterval) {
        digitalWrite(CAMERAPWR, HIGH);
        cameraTimerPreviousTime = time;
        Serial.println("Photo Taken");
      }
      else if(time - cameraTimerPreviousTime >= turnOffCameraInterval) {
        digitalWrite(CAMERAPWR, LOW);
      }
    }
    else {
      digitalWrite(LED, LOW);
    }
  }
}


void updateAltitude() {
  float currentAltitude = bmp.readAltitude(seaLevelPressure);
  observationCountAltitude = observationCountAltitude + 1;
  float trend = averageAltitude * movingAverageWeight;
  float currentObservation = (1.0 - movingAverageWeight) * currentAltitude;
  averageAltitude = (trend + currentObservation);
}
