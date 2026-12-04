
// PETROLEUM PUMP DRY-RUN PROTECTION SYSTEM


const byte FUEL_SENSOR_PIN  = A0;
const byte WATER_SENSOR_PIN = A1;

const byte RESET_PIN = 7;
const byte RELAY_PIN = 8;

const byte GREEN_LED  = 9;
const byte YELLOW_LED = 10;
const byte RED_LED    = 11;
const byte BUZZER_PIN = 12;

const int LAL_THRESHOLD = 30;
const int HWA_THRESHOLD = 70;

bool faultLatched = false;

// Used to detect a new button press
bool lastResetState = HIGH;

void setup()
{
  Serial.begin(9600);

  // RESET BUTTON:
  // One side -> D7
  // Other side -> GND
  pinMode(RESET_PIN, INPUT_PULLUP);

  pinMode(RELAY_PIN, OUTPUT);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  // Start with pump OFF until system checks sensors
  digitalWrite(RELAY_PIN, LOW);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER_PIN, LOW);
}

void loop()
{

  // READ SENSORS

  int fuelSensorValue = analogRead(FUEL_SENSOR_PIN);
  int waterSensorValue = analogRead(WATER_SENSOR_PIN);

  int fuelLevel = map(fuelSensorValue, 0, 1023, 0, 100);
  int waterLevel = map(waterSensorValue, 0, 1023, 0, 100);

  fuelLevel = constrain(fuelLevel, 0, 100);
  waterLevel = constrain(waterLevel, 0, 100);

  bool LAL = (fuelLevel <= LAL_THRESHOLD);
  bool HWA = (waterLevel >= HWA_THRESHOLD);


  // FAULT DETECTION


  if (LAL || HWA)
  {
    faultLatched = true;
  }


  // RESET BUTTON

  bool resetState = digitalRead(RESET_PIN);

  // Detect button transition:
  // HIGH -> LOW means button has just been pressed
  if (lastResetState == HIGH && resetState == LOW)
  {
    // Small debounce
    delay(30);

    // Confirm button is still pressed
    if (digitalRead(RESET_PIN) == LOW)
    {
      // Only reset if the unsafe condition has been cleared
      if (!LAL && !HWA)
      {
        faultLatched = false;

        Serial.println();
        Serial.println("********************************");
        Serial.println(" RESET BUTTON PRESSED");
        Serial.println(" FAULT LATCH CLEARED");
        Serial.println(" SYSTEM RESET");
        Serial.println("********************************");
      }
      else
      {
        Serial.println();
        Serial.println("********************************");
        Serial.println(" RESET BLOCKED");
        Serial.println(" FAULT STILL ACTIVE");
        Serial.println("********************************");
      }
    }
  }

  lastResetState = resetState;


  // OUTPUT CONTROL


  if (!faultLatched)
  {
    // NORMAL
    digitalWrite(RELAY_PIN, HIGH);

    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(YELLOW_LED, LOW);
    digitalWrite(RED_LED, LOW);
    digitalWrite(BUZZER_PIN, LOW);
  }
  else
  {
    // FAULT
    digitalWrite(RELAY_PIN, LOW);

    digitalWrite(GREEN_LED, LOW);
    digitalWrite(YELLOW_LED, HIGH);
    digitalWrite(RED_LED, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
  }


  // VIRTUAL TERMINAL

  Serial.print("Fuel: ");
  Serial.print(fuelLevel);
  Serial.print("% | Water: ");
  Serial.print(waterLevel);
  Serial.print("% | ");

  if (LAL)
    Serial.print("LAL ACTIVE | ");
  else
    Serial.print("LAL SAFE | ");

  if (HWA)
    Serial.print("HWA ACTIVE | ");
  else
    Serial.print("HWA SAFE | ");

  if (faultLatched)
    Serial.println("PUMP STOPPED");
  else
    Serial.println("PUMP RUNNING");

  // Short delay
  delay(100);
}