#include <Adafruit_BMP085.h>

// BMP180 object
Adafruit_BMP085 bmp;

// Pin values
const int LED = 12;
const int CAMERAMODE = 3;
const int CAMERAPWR = 6;
const int BUZZER = 8;

// All altitude measurements are in meters and all pressure measurements are in pascals.

float seaLevelPressure;
float averageAltitude = 0;
unsigned int observationCount = 0;
float baseAltitude = -1;

// Preset altitude variables for common drop spots
const float altitudeMathSci = 92.5;
const float altitudeField1 = 59.5;
const float altitudeMyHouse = 34.4;

/* Height that the mechanism needs to reach before signalling and dropping
// Make sure to set it to the right value, depending on which drop is happening
*/
const float dropHeight = 5.0;

// Timer variables
unsigned long takePhotoTimerPreviousTime = 0;
unsigned long LEDFlashTimerPreviousTime = 0;
unsigned long preventCameraOffPreviousTime = 0;
unsigned long buzzerTimerPreviousTime = 0;

// Timer interval variables
const long resetCameraInterval = 100;
const long photoInterval = 500;
const long LEDOnOffInterval = 125;
const long buzzerLandingOnInterval = 5000;
const long buzzerLandingOffInterval = 250;
const long buzzerInAirInterval = 500;
const long preventCameraOffInterval = 10000;

bool takePhotos = false;
bool isLEDLit = false;
bool isBuzzerOn = false;

void setup() {
  pinMode(LED, OUTPUT);
  pinMode(CAMERAPWR, OUTPUT);
  pinMode(CAMERAMODE, OUTPUT);
  Serial.begin(9600);

  digitalWrite(LED, HIGH);
  isLEDLit = true;
  Serial.println("Beginning setup...");

  Serial.println("Searching for BMP sensor...");

  // If BMP180 is not detected, user will be notified via flashing LED
  if (!bmp.begin()) {
    Serial.println("Could not find a valid BMP085 or BMP180 sensor, check wiring!");

    while (1) {
      flipLED();
      delay(500);
    }
  } else {
    delay(500);
    Serial.println("BMP sensor found!");
    flipLED();
    delay(125);
    flipLED();
    delay(125);
    flipLED();
    delay(125);
    flipLED();
    delay(125);
  }

  /* LED is on during setup, turns off once ready for launch
  // Things that need to be done before launch:
  // - Camera needs to be turned on and set to photo mode
  // - Base altitude needs to be set
  */

  /* Set the readSealevelPressure function's input to known launch altitude
  // Use an altitude finder if you don't know what the launch altitude is
  // Altitude finder website: https://www.freemaptools.com/elevation-finder.htm
  // Preset variables:
  // - Altitude of MathSci Building: var altitudeMathSci (92.5 m)
  // - Altitude of Field 1: var altitudeField1 (59.5 m)
  // - Altitude of Kabeer's house: var altitudeMyHouse (34.4 m)
  */
  
  // seaLevelPressure = bmp.readSealevelPressure(altitudeMathSci);

  // Turn on the camera and set it to photo mode
  Serial.println("Turning on camera...");

  digitalWrite(CAMERAMODE, HIGH);  //high is "not pressed"

  //Turn on camera
  digitalWrite(CAMERAPWR, HIGH);  //high is "pressed"
  delay(2000);
  digitalWrite(CAMERAPWR, LOW);  //low is "not pressed"
  Serial.println("power on");
  delay(3000);

  //activate the mode button twice for picture mode
  digitalWrite(CAMERAMODE, LOW);  //low is "pressed"
  Serial.println("mode");
  delay(100);
  digitalWrite(CAMERAMODE, HIGH);  //high is "not pressed"
  delay(1000);
  digitalWrite(CAMERAMODE, LOW);
  Serial.println("mode");
  delay(100);
  digitalWrite(CAMERAMODE, HIGH);

  //wait to ensure the camera is in picture mode
  delay(6000);

  Serial.print("Drop Height: ");
  Serial.println(dropHeight);
  
  /*
  digitalWrite(CAMERAMODE, HIGH);
  digitalWrite(CAMERAPWR, HIGH);
  delay(2000);
  digitalWrite(CAMERAPWR, LOW);
  delay(3000);
  digitalWrite(CAMERAMODE, LOW);
  delay(100);
  digitalWrite(CAMERAMODE, HIGH);
  delay(1000);
  digitalWrite(CAMERAMODE, LOW);
  delay(100);
  digitalWrite(CAMERAMODE, HIGH);
  delay(5000);
  Serial.println("Camera on!");
  */
}

void loop() {
  unsigned long time = millis();
  updateAltitude();

  if (observationCount == 1) {
    digitalWrite(LED, HIGH);
    Serial.println("Setting base altitude...");
  } else if (observationCount == 250) {
    // Once this code is run, setup is finished
    baseAltitude = averageAltitude;
    digitalWrite(LED, LOW);
    isLEDLit = false;
    Serial.println("Base altitude set!");
    Serial.println("Setup complete, ready to launch!");
  }



  if (baseAltitude != -1) {
    float deltaAltitude = averageAltitude - baseAltitude;

    if (deltaAltitude > dropHeight) {
      if (takePhotos == false) {
        Serial.println("Reached target altitude");
      }
      takePhotos = true;
    } else if (deltaAltitude < 0.5) {
      if (takePhotos == true) {
        Serial.println("Landed");
        noTone(BUZZER);
      }
      takePhotos = false;
    }

    if (takePhotos == true) {
      if (time - takePhotoTimerPreviousTime >= photoInterval) {
        digitalWrite(CAMERAPWR, HIGH);
        takePhotoTimerPreviousTime = time;
        preventCameraOffPreviousTime = time;
        Serial.println("Photo taken");
      } else if (time - takePhotoTimerPreviousTime >= resetCameraInterval) {
        digitalWrite(CAMERAPWR, LOW);
      }

      if (time - LEDFlashTimerPreviousTime >= LEDOnOffInterval) {
        flipLED();
        LEDFlashTimerPreviousTime = time;
      }

      if (time - buzzerTimerPreviousTime >= buzzerInAirInterval) {
        buzzerTimerPreviousTime = time;
        flipBuzzer();
      }
    } else {
      if (observationCount >= 250) {
        digitalWrite(LED, LOW);
        isLEDLit = false;
      }


      if (time - preventCameraOffPreviousTime >= preventCameraOffInterval) {
        preventCameraOffPreviousTime = time;
        digitalWrite(CAMERAPWR, HIGH);
        takePhotoTimerPreviousTime = time;
        Serial.println("Extra photo taken");
      } else if (time - preventCameraOffPreviousTime >= resetCameraInterval) {
        digitalWrite(CAMERAPWR, LOW);
      }

      if (time - buzzerTimerPreviousTime >= buzzerLandingOnInterval) {
        buzzerTimerPreviousTime = time;
        flipBuzzer();
      } else if (time - buzzerTimerPreviousTime >= buzzerLandingOffInterval) {
        noTone(BUZZER);
        isBuzzerOn = false;
      }
    }
  }
}

/* Updates the altitude's moving average based on newest reading
// Also adds 1 to observationCount, 
// var observationCount: tells you the number of times that updateAltitude has been run
*/
void updateAltitude() {
  const float MOVINGAVERAGEWEIGHT = 0.95;
  observationCount = observationCount + 1;
  float trend = averageAltitude * MOVINGAVERAGEWEIGHT;
  float currentObservation = (1.0 - MOVINGAVERAGEWEIGHT) * bmp.readAltitude();
  averageAltitude = (trend + currentObservation);

  if (observationCount == 1) {
    averageAltitude = bmp.readAltitude();
  } else if (observationCount % 1 == 0) {
    if (baseAltitude != -1) {
      Serial.print(baseAltitude);
      Serial.print("\t");
    }
    Serial.print(averageAltitude);
    Serial.print("\t");
    Serial.println(bmp.readAltitude());
  }
}

void flipLED() {
  if (isLEDLit == false) {
    digitalWrite(LED, HIGH);
    isLEDLit = true;
  } else {
    digitalWrite(LED, LOW);
    isLEDLit = false;
  }
}

void flipBuzzer() {
  if (isBuzzerOn == false) {
    tone(BUZZER, 110);
    isBuzzerOn = true;
  } else {
    noTone(BUZZER);
    isBuzzerOn = false;
  }
}