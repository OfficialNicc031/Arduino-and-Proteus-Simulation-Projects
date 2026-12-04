// OFFLINE COAL QUALITY ANALYZER

// TERMINAL INPUT:
//   1. Initial sample mass
//   2. Dry mass
//   3. Mass after volatile heating
//   4. Final ash mass
//
// TEMPERATURE:
//   MAX6675 thermocouple ONLY
//
// BUTTONS:
//   START = D2
//   STOP  = D3
//   RESET = A5
//
// OUTPUTS:
//   GREEN LED = D8
//   RED LED   = D9
//   BUZZER    = D10
//   HEATER    = D13
//
// MAX6675:
//   SCK = A2
//   CS  = A3
//   SO  = A4
//
// LCD 20x4:
//   RS = D12
//   E  = D11
//   D4 = D4
//   D5 = D5
//   D6 = D6
//   D7 = D7

#include <LiquidCrystal.h>

LiquidCrystal lcd(12, 11, 4, 5, 6, 7);

// BUTTONS

const byte START_PIN = 2;
const byte STOP_PIN  = 3;
const byte RESET_PIN = A5;

// OUTPUTS

const byte GREEN_LED = 8;
const byte RED_LED   = 9;
const byte BUZZER    = 10;
const byte HEATER    = 13;

// MAX6675

const byte TC_SCK = A2;
const byte TC_CS  = A3;
const byte TC_SO  = A4;

// TIMING

const unsigned long HEATING_TIME = 5000UL;

const unsigned long TC_INTERVAL =
  250UL;

const unsigned long DISPLAY_INTERVAL =
  500UL;


// SYSTEM STATES


enum SystemState
{
  ENTER_INITIAL_MASS,
  READY_DRYING,
  DRYING,
  ENTER_DRY_MASS,
  READY_VOLATILE,
  VOLATILE_STAGE,
  ENTER_VOLATILE_MASS,
  ENTER_ASH_MASS,
  SHOW_RESULTS,
  STOPPED
};

SystemState state = ENTER_INITIAL_MASS;

// MASS VARIABLES

float initialMass  = 0.0;
float dryMass      = 0.0;
float volatileMass = 0.0;
float ashMass      = 0.0;

// RESULTS

float moisture       = 0.0;
float volatileMatter = 0.0;
float ash            = 0.0;
float fixedCarbon    = 0.0;
float calorificValue = 0.0;

// ============================================================
// TEMPERATURE
// ============================================================

float measuredTemperature = 0.0;

float maximumDryingTemperature =
  -999.0;

float maximumVolatileTemperature =
  -999.0;

// ============================================================
// TIMERS
// ============================================================

unsigned long heatingStartTime = 0;

unsigned long lastTCRead = 0;

unsigned long lastDisplayUpdate = 0;

// ============================================================
// SERIAL INPUT BUFFER
// ============================================================

char inputBuffer[16];

byte inputIndex = 0;

// ============================================================
// FUNCTION PROTOTYPES
// ============================================================

void clearInput();

void readSerialInput();

void processInput();

bool buttonPressed(byte pin);

void showInitialMassScreen();

void showReadyDryingScreen();

void startDrying();

void updateDrying();

void showDryMassScreen();

void showReadyVolatileScreen();

void startVolatileStage();

void updateVolatileStage();

void showVolatileMassScreen();

void showAshMassScreen();

void calculateResults();

void showResults();

void stopSystem();

void resetSystem();

void beep();

float readMAX6675();


// ============================================================
// SETUP
// ============================================================

void setup()
{
  // ----------------------------------------------------------
  // BUTTONS
  // ----------------------------------------------------------

  pinMode(START_PIN, INPUT_PULLUP);
  pinMode(STOP_PIN, INPUT_PULLUP);
  pinMode(RESET_PIN, INPUT_PULLUP);

  // ----------------------------------------------------------
  // OUTPUTS
  // ----------------------------------------------------------

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(HEATER, OUTPUT);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER, LOW);
  digitalWrite(HEATER, LOW);

  // ----------------------------------------------------------
  // MAX6675
  // ----------------------------------------------------------

  pinMode(TC_SCK, OUTPUT);
  pinMode(TC_CS, OUTPUT);
  pinMode(TC_SO, INPUT);

  digitalWrite(TC_CS, HIGH);
  digitalWrite(TC_SCK, LOW);

  // ----------------------------------------------------------
  // LCD
  // ----------------------------------------------------------

  lcd.begin(20, 4);

  // ----------------------------------------------------------
  // SERIAL
  // ----------------------------------------------------------

  Serial.begin(9600);

  clearInput();

  // ----------------------------------------------------------
  // STARTUP
  // ----------------------------------------------------------

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("COAL QUALITY"));

  lcd.setCursor(0, 1);
  lcd.print(F("ANALYZER"));

  lcd.setCursor(0, 2);
  lcd.print(F("Initializing..."));

  Serial.println();
  Serial.println(F("=============================="));
  Serial.println(F(" OFFLINE COAL QUALITY ANALYZER"));
  Serial.println(F("=============================="));

  delay(1000);

  showInitialMassScreen();
}


// ============================================================
// MAIN LOOP
// ============================================================

void loop()
{
  // ==========================================================
  // RESET
  // ==========================================================

  if (digitalRead(RESET_PIN) == LOW)
  {
    delay(25);

    if (digitalRead(RESET_PIN) == LOW)
    {
      resetSystem();
      return;
    }
  }

  // ==========================================================
  // STOP
  // ==========================================================

  if (digitalRead(STOP_PIN) == LOW)
  {
    delay(25);

    if (digitalRead(STOP_PIN) == LOW)
    {
      stopSystem();
      return;
    }
  }

  // ==========================================================
  // SERIAL
  // ==========================================================

  readSerialInput();

  // ==========================================================
  // STATE MACHINE
  // ==========================================================

  switch (state)
  {
    // --------------------------------------------------------
    // ENTER INITIAL MASS
    // --------------------------------------------------------

    case ENTER_INITIAL_MASS:
      break;


    // --------------------------------------------------------
    // READY TO DRY
    // --------------------------------------------------------

    case READY_DRYING:

      if (buttonPressed(START_PIN))
      {
        startDrying();
      }

      break;


    // --------------------------------------------------------
    // DRYING
    // --------------------------------------------------------

    case DRYING:

      updateDrying();

      break;


    // --------------------------------------------------------
    // ENTER DRY MASS
    // --------------------------------------------------------

    case ENTER_DRY_MASS:
      break;


    // --------------------------------------------------------
    // READY FOR VOLATILE HEATING
    // --------------------------------------------------------

    case READY_VOLATILE:

      if (buttonPressed(START_PIN))
      {
        startVolatileStage();
      }

      break;


    // --------------------------------------------------------
    // VOLATILE HEATING
    // --------------------------------------------------------

    case VOLATILE_STAGE:

      updateVolatileStage();

      break;


    // --------------------------------------------------------
    // ENTER VOLATILE MASS
    // --------------------------------------------------------

    case ENTER_VOLATILE_MASS:
      break;


    // --------------------------------------------------------
    // ENTER ASH MASS
    // --------------------------------------------------------

    case ENTER_ASH_MASS:
      break;


    // --------------------------------------------------------
    // RESULTS
    // --------------------------------------------------------

    case SHOW_RESULTS:
      break;


    // --------------------------------------------------------
    // STOPPED
    // --------------------------------------------------------

    case STOPPED:
      break;
  }
}


// ============================================================
// SERIAL INPUT
// ============================================================
//
// IMPORTANT:
// There is intentionally NO Serial.write(c) here.
//
// Proteus Virtual Terminal already displays typed characters.
// Manually echoing them causes:
//   1 -> 11
//   2 -> 22
//   5 -> 55
//
// ============================================================

void readSerialInput()
{
  while (Serial.available() > 0)
  {
    char c = Serial.read();

    // --------------------------------------------------------
    // ENTER
    // --------------------------------------------------------

    if (c == '\r' || c == '\n')
    {
      if (inputIndex > 0)
      {
        inputBuffer[inputIndex] = '\0';

        processInput();

        clearInput();
      }
    }

    // --------------------------------------------------------
    // BACKSPACE
    // --------------------------------------------------------

    else if (c == '\b')
    {
      if (inputIndex > 0)
      {
        inputIndex--;
        inputBuffer[inputIndex] = '\0';
      }
    }

    // --------------------------------------------------------
    // NUMBERS / DECIMAL POINT
    // --------------------------------------------------------

    else
    {
      if (inputIndex <
          sizeof(inputBuffer) - 1)
      {
        inputBuffer[inputIndex] = c;
        inputIndex++;

        inputBuffer[inputIndex] = '\0';
      }
    }
  }
}


// ============================================================
// PROCESS SERIAL INPUT
// ============================================================

void processInput()
{
  float value = atof(inputBuffer);

  // ==========================================================
  // INITIAL MASS
  // ==========================================================

  if (state == ENTER_INITIAL_MASS)
  {
    if (value <= 0.0)
    {
      Serial.println();
      Serial.println(F("Invalid mass."));
      Serial.println(F("Enter initial mass in grams:"));
      return;
    }

    initialMass = value;

    Serial.println();

    Serial.print(F("Initial mass = "));
    Serial.print(initialMass, 2);
    Serial.println(F(" g"));

    showReadyDryingScreen();

    state = READY_DRYING;

    return;
  }


  // ==========================================================
  // DRY MASS
  // ==========================================================

  if (state == ENTER_DRY_MASS)
  {
    if (value <= 0.0 ||
        value > initialMass)
    {
      Serial.println();
      Serial.println(F("Invalid dry mass."));
      Serial.println(F("Dry mass must be <= initial mass."));
      Serial.println(F("Enter dry mass:"));
      return;
    }

    dryMass = value;

    moisture =
      ((initialMass - dryMass) /
       initialMass) * 100.0;

    Serial.println();

    Serial.print(F("Dry mass = "));
    Serial.print(dryMass, 2);
    Serial.println(F(" g"));

    Serial.print(F("Moisture = "));
    Serial.print(moisture, 2);
    Serial.println(F(" %"));

    showReadyVolatileScreen();

    state = READY_VOLATILE;

    return;
  }


  // ==========================================================
  // VOLATILE MASS
  // ==========================================================

  if (state == ENTER_VOLATILE_MASS)
  {
    if (value <= 0.0 ||
        value > dryMass)
    {
      Serial.println();
      Serial.println(F("Invalid mass."));
      Serial.println(F("Mass must be <= dry mass."));
      Serial.println(F("Enter mass:"));
      return;
    }

    volatileMass = value;

    volatileMatter =
      ((dryMass - volatileMass) /
       initialMass) * 100.0;

    Serial.println();

    Serial.print(F("Volatile-stage mass = "));
    Serial.print(volatileMass, 2);
    Serial.println(F(" g"));

    Serial.print(F("Volatile matter = "));
    Serial.print(volatileMatter, 2);
    Serial.println(F(" %"));

    showAshMassScreen();

    state = ENTER_ASH_MASS;

    return;
  }


  // ==========================================================
  // ASH MASS
  // ==========================================================

  if (state == ENTER_ASH_MASS)
  {
    if (value <= 0.0 ||
        value > volatileMass)
    {
      Serial.println();
      Serial.println(F("Invalid ash mass."));
      Serial.println(F("Ash mass must be <= previous mass."));
      Serial.println(F("Enter final ash mass:"));
      return;
    }

    ashMass = value;

    ash =
      (ashMass / initialMass) * 100.0;

    // --------------------------------------------------------
    // CHECK ANALYSIS
    // --------------------------------------------------------

    if ((moisture +
         volatileMatter +
         ash) > 100.0)
    {
      Serial.println();
      Serial.println(F("ERROR: Total exceeds 100%."));
      Serial.println(F("Enter a lower ash mass:"));

      return;
    }

    calculateResults();

    state = SHOW_RESULTS;

    showResults();

    return;
  }
}


// ============================================================
// INITIAL MASS SCREEN
// ============================================================

void showInitialMassScreen()
{
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("COAL QUALITY ANALYZER"));

  lcd.setCursor(0, 1);
  lcd.print(F("Enter initial mass"));

  lcd.setCursor(0, 2);
  lcd.print(F("Virtual Terminal"));

  lcd.setCursor(0, 3);
  lcd.print(F("Mass + ENTER"));

  Serial.println();
  Serial.println(F("ENTER INITIAL SAMPLE MASS"));
  Serial.println(F("Enter mass in grams and press ENTER:"));
}


// ============================================================
// READY DRYING SCREEN
// ============================================================

void showReadyDryingScreen()
{
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("READY FOR DRYING"));

  lcd.setCursor(0, 1);
  lcd.print(F("Mass: "));
  lcd.print(initialMass, 2);
  lcd.print(F(" g"));

  lcd.setCursor(0, 2);
  lcd.print(F("Press START"));

  lcd.setCursor(0, 3);
  lcd.print(F("STOP=Stop RESET"));

  Serial.println(F("--------------------------------"));
  Serial.println(F("READY FOR DRYING"));
  Serial.println(F("Press START to begin."));
  Serial.println(F("Press STOP to stop."));
}


// ============================================================
// START DRYING
// ============================================================

void startDrying()
{
  state = DRYING;

  heatingStartTime = millis();

  lastTCRead = 0;
  lastDisplayUpdate = 0;

  maximumDryingTemperature = -999.0;

  digitalWrite(HEATER, HIGH);
  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(RED_LED, LOW);

  beep();

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("DRYING SAMPLE"));

  lcd.setCursor(0, 1);
  lcd.print(F("HEATER: ON"));

  Serial.println();
  Serial.println(F("DRYING STARTED"));
  Serial.println(F("Heater ON for 5 seconds."));
}


// ============================================================
// UPDATE DRYING
// ============================================================

void updateDrying()
{
  unsigned long now = millis();

  // ----------------------------------------------------------
  // STOP CHECK
  // ----------------------------------------------------------

  if (digitalRead(STOP_PIN) == LOW)
  {
    stopSystem();
    return;
  }

  // ----------------------------------------------------------
  // TEMPERATURE
  // ----------------------------------------------------------

  if (now - lastTCRead >= TC_INTERVAL)
  {
    lastTCRead = now;

    measuredTemperature = readMAX6675();

    if (measuredTemperature >
        maximumDryingTemperature)
    {
      maximumDryingTemperature =
        measuredTemperature;
    }
  }

  // ----------------------------------------------------------
  // LCD
  // ----------------------------------------------------------

  if (now - lastDisplayUpdate >=
      DISPLAY_INTERVAL)
  {
    lastDisplayUpdate = now;

    unsigned long elapsed =
      now - heatingStartTime;

    if (elapsed > HEATING_TIME)
      elapsed = HEATING_TIME;

    lcd.setCursor(0, 2);

    lcd.print(F("Time: "));
    lcd.print(elapsed / 1000);
    lcd.print(F("/5 sec     "));

    lcd.setCursor(0, 3);

    lcd.print(F("Temp: "));

    if (measuredTemperature < -100.0)
    {
      lcd.print(F("ERROR"));
    }
    else
    {
      lcd.print(measuredTemperature, 1);
      lcd.print(F(" C"));
    }

    lcd.print(F("       "));
  }

  // ----------------------------------------------------------
  // FINISH
  // ----------------------------------------------------------

  if (now - heatingStartTime >=
      HEATING_TIME)
  {
    digitalWrite(HEATER, LOW);
    digitalWrite(GREEN_LED, LOW);

    beep();

    showDryMassScreen();

    state = ENTER_DRY_MASS;
  }
}


// ============================================================
// DRY MASS SCREEN
// ============================================================

void showDryMassScreen()
{
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("DRYING COMPLETE"));

  lcd.setCursor(0, 1);
  lcd.print(F("Max Temp: "));
  lcd.print(maximumDryingTemperature, 1);
  lcd.print(F(" C"));

  lcd.setCursor(0, 2);
  lcd.print(F("Enter dry mass"));

  lcd.setCursor(0, 3);
  lcd.print(F("Mass + ENTER"));

  Serial.println();
  Serial.println(F("DRYING COMPLETE"));

  Serial.print(F("Maximum temperature = "));
  Serial.print(maximumDryingTemperature, 1);
  Serial.println(F(" C"));

  Serial.println(F("ENTER DRY MASS"));
  Serial.println(F("Enter dry mass in grams:"));
}


// ============================================================
// READY VOLATILE STAGE
// ============================================================

void showReadyVolatileScreen()
{
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("MOISTURE COMPLETE"));

  lcd.setCursor(0, 1);
  lcd.print(F("Moisture: "));
  lcd.print(moisture, 1);
  lcd.print(F("%"));

  lcd.setCursor(0, 2);
  lcd.print(F("Press START"));

  lcd.setCursor(0, 3);
  lcd.print(F("STOP=Stop"));

  Serial.println(F("--------------------------------"));
  Serial.print(F("Moisture = "));
  Serial.print(moisture, 2);
  Serial.println(F(" %"));

  Serial.println(F("Press START for volatile heating."));
}


// ============================================================
// START VOLATILE STAGE
// ============================================================

void startVolatileStage()
{
  state = VOLATILE_STAGE;

  heatingStartTime = millis();

  lastTCRead = 0;
  lastDisplayUpdate = 0;

  maximumVolatileTemperature = -999.0;

  digitalWrite(HEATER, HIGH);
  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(RED_LED, LOW);

  beep();

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("VOLATILE HEATING"));

  lcd.setCursor(0, 1);
  lcd.print(F("HEATER: ON"));

  Serial.println();
  Serial.println(F("VOLATILE HEATING STARTED"));
  Serial.println(F("Heater ON for 5 seconds."));
}


// ============================================================
// UPDATE VOLATILE STAGE
// ============================================================

void updateVolatileStage()
{
  unsigned long now = millis();

  // ----------------------------------------------------------
  // STOP CHECK
  // ----------------------------------------------------------

  if (digitalRead(STOP_PIN) == LOW)
  {
    stopSystem();
    return;
  }

  // ----------------------------------------------------------
  // TEMPERATURE
  // ----------------------------------------------------------

  if (now - lastTCRead >= TC_INTERVAL)
  {
    lastTCRead = now;

    measuredTemperature = readMAX6675();

    if (measuredTemperature >
        maximumVolatileTemperature)
    {
      maximumVolatileTemperature =
        measuredTemperature;
    }
  }

  // ----------------------------------------------------------
  // LCD
  // ----------------------------------------------------------

  if (now - lastDisplayUpdate >=
      DISPLAY_INTERVAL)
  {
    lastDisplayUpdate = now;

    unsigned long elapsed =
      now - heatingStartTime;

    if (elapsed > HEATING_TIME)
      elapsed = HEATING_TIME;

    lcd.setCursor(0, 2);

    lcd.print(F("Time: "));
    lcd.print(elapsed / 1000);
    lcd.print(F("/5 sec     "));

    lcd.setCursor(0, 3);

    lcd.print(F("Temp: "));

    if (measuredTemperature < -100.0)
    {
      lcd.print(F("ERROR"));
    }
    else
    {
      lcd.print(measuredTemperature, 1);
      lcd.print(F(" C"));
    }

    lcd.print(F("       "));
  }

  // ----------------------------------------------------------
  // FINISH
  // ----------------------------------------------------------

  if (now - heatingStartTime >=
      HEATING_TIME)
  {
    digitalWrite(HEATER, LOW);
    digitalWrite(GREEN_LED, LOW);

    beep();

    showVolatileMassScreen();

    state = ENTER_VOLATILE_MASS;
  }
}


// ============================================================
// VOLATILE MASS SCREEN
// ============================================================

void showVolatileMassScreen()
{
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("HEATING COMPLETE"));

  lcd.setCursor(0, 1);
  lcd.print(F("Max Temp: "));
  lcd.print(maximumVolatileTemperature, 1);
  lcd.print(F(" C"));

  lcd.setCursor(0, 2);
  lcd.print(F("Enter remaining"));

  lcd.setCursor(0, 3);
  lcd.print(F("mass + ENTER"));

  Serial.println();
  Serial.println(F("VOLATILE HEATING COMPLETE"));

  Serial.print(F("Maximum temperature = "));
  Serial.print(maximumVolatileTemperature, 1);
  Serial.println(F(" C"));

  Serial.println(F("ENTER MASS AFTER VOLATILE HEATING"));
  Serial.println(F("Enter mass in grams:"));
}


// ============================================================
// ASH MASS SCREEN
// ============================================================

void showAshMassScreen()
{
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("ENTER FINAL ASH"));

  lcd.setCursor(0, 1);
  lcd.print(F("Mass <= "));
  lcd.print(volatileMass, 2);
  lcd.print(F(" g"));

  lcd.setCursor(0, 2);
  lcd.print(F("Virtual Terminal"));

  lcd.setCursor(0, 3);
  lcd.print(F("Mass + ENTER"));

  Serial.println(F("--------------------------------"));
  Serial.println(F("ENTER FINAL ASH MASS"));
  Serial.println(F("Enter final ash mass in grams:"));
}


// ============================================================
// CALCULATE RESULTS
// ============================================================

void calculateResults()
{
  // ----------------------------------------------------------
  // MOISTURE
  // ----------------------------------------------------------

  moisture =
    ((initialMass - dryMass) /
     initialMass) * 100.0;

  // ----------------------------------------------------------
  // VOLATILE MATTER
  // ----------------------------------------------------------

  volatileMatter =
    ((dryMass - volatileMass) /
     initialMass) * 100.0;

  // ----------------------------------------------------------
  // ASH
  // ----------------------------------------------------------

  ash =
    (ashMass / initialMass) * 100.0;

  // ----------------------------------------------------------
  // FIXED CARBON
  // ----------------------------------------------------------

  fixedCarbon =
    100.0 -
    moisture -
    volatileMatter -
    ash;

  if (fixedCarbon < 0.0)
    fixedCarbon = 0.0;

  // ----------------------------------------------------------
  // ESTIMATED CALORIFIC VALUE
  //
  // Demonstration empirical correlation.
  // Not a replacement for bomb calorimetry.
  // ----------------------------------------------------------

  calorificValue =
    (0.337 * fixedCarbon) +
    (0.144 * volatileMatter) -
    (0.077 * moisture) -
    (0.100 * ash);
}


// ============================================================
// SHOW RESULTS
// ============================================================

void showResults()
{
  digitalWrite(HEATER, LOW);

  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(RED_LED, LOW);

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("ANALYSIS RESULTS"));

  lcd.setCursor(0, 1);
  lcd.print(F("M:"));
  lcd.print(moisture, 1);
  lcd.print(F("% VM:"));
  lcd.print(volatileMatter, 1);
  lcd.print(F("%"));

  lcd.setCursor(0, 2);
  lcd.print(F("A:"));
  lcd.print(ash, 1);
  lcd.print(F("% FC:"));
  lcd.print(fixedCarbon, 1);
  lcd.print(F("%"));

  lcd.setCursor(0, 3);
  lcd.print(F("CV:"));
  lcd.print(calorificValue, 2);
  lcd.print(F(" MJ/kg"));

  // ----------------------------------------------------------
  // SERIAL RESULTS
  // ----------------------------------------------------------

  Serial.println();
  Serial.println(F("=============================="));
  Serial.println(F("       ANALYSIS RESULTS"));
  Serial.println(F("=============================="));

  Serial.print(F("Initial mass  : "));
  Serial.print(initialMass, 2);
  Serial.println(F(" g"));

  Serial.print(F("Dry mass      : "));
  Serial.print(dryMass, 2);
  Serial.println(F(" g"));

  Serial.print(F("Volatile mass : "));
  Serial.print(volatileMass, 2);
  Serial.println(F(" g"));

  Serial.print(F("Ash mass      : "));
  Serial.print(ashMass, 2);
  Serial.println(F(" g"));

  Serial.println(F("------------------------------"));

  Serial.print(F("Moisture      : "));
  Serial.print(moisture, 2);
  Serial.println(F(" %"));

  Serial.print(F("Volatile      : "));
  Serial.print(volatileMatter, 2);
  Serial.println(F(" %"));

  Serial.print(F("Ash           : "));
  Serial.print(ash, 2);
  Serial.println(F(" %"));

  Serial.print(F("Fixed carbon  : "));
  Serial.print(fixedCarbon, 2);
  Serial.println(F(" %"));

  Serial.print(F("Estimated CV  : "));
  Serial.print(calorificValue, 2);
  Serial.println(F(" MJ/kg"));

  Serial.println(F("=============================="));
  Serial.println(F("Analysis complete."));
  Serial.println(F("Press RESET for a new sample."));

  state = SHOW_RESULTS;
}


// ============================================================
// STOP SYSTEM
// ============================================================

void stopSystem()
{
  // ----------------------------------------------------------
  // TURN EVERYTHING OFF
  // ----------------------------------------------------------

  digitalWrite(HEATER, LOW);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, HIGH);
  digitalWrite(BUZZER, LOW);

  state = STOPPED;

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("SYSTEM STOPPED"));

  lcd.setCursor(0, 1);
  lcd.print(F("HEATER: OFF"));

  lcd.setCursor(0, 2);
  lcd.print(F("Process stopped"));

  lcd.setCursor(0, 3);
  lcd.print(F("Press RESET"));

  Serial.println();
  Serial.println(F("=============================="));
  Serial.println(F("SYSTEM STOPPED"));
  Serial.println(F("Heater OFF"));
  Serial.println(F("Press RESET to restart."));
}


// ============================================================
// RESET SYSTEM
// ============================================================

void resetSystem()
{
  // ----------------------------------------------------------
  // OUTPUTS OFF
  // ----------------------------------------------------------

  digitalWrite(HEATER, LOW);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER, LOW);

  // ----------------------------------------------------------
  // RESET DATA
  // ----------------------------------------------------------

  initialMass = 0.0;
  dryMass = 0.0;
  volatileMass = 0.0;
  ashMass = 0.0;

  moisture = 0.0;
  volatileMatter = 0.0;
  ash = 0.0;
  fixedCarbon = 0.0;
  calorificValue = 0.0;

  measuredTemperature = 0.0;

  maximumDryingTemperature = -999.0;
  maximumVolatileTemperature = -999.0;

  heatingStartTime = 0;
  lastTCRead = 0;
  lastDisplayUpdate = 0;

  clearInput();

  state = ENTER_INITIAL_MASS;

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(F("SYSTEM RESET"));

  lcd.setCursor(0, 1);
  lcd.print(F("Ready for sample"));

  delay(700);

  showInitialMassScreen();

  Serial.println();
  Serial.println(F("SYSTEM RESET"));
}


// ============================================================
// CLEAR INPUT
// ============================================================

void clearInput()
{
  inputIndex = 0;
  inputBuffer[0] = '\0';
}


// ============================================================
// BUTTON PRESSED
// ============================================================

bool buttonPressed(byte pin)
{
  if (digitalRead(pin) == LOW)
  {
    delay(25);

    if (digitalRead(pin) == LOW)
    {
      while (digitalRead(pin) == LOW)
      {
        // Wait for release
      }

      return true;
    }
  }

  return false;
}


// ============================================================
// BUZZER
// ============================================================

void beep()
{
  digitalWrite(BUZZER, HIGH);

  delay(80);

  digitalWrite(BUZZER, LOW);
}


// ============================================================
// MAX6675
// ============================================================

float readMAX6675()
{
  uint16_t data = 0;

  digitalWrite(TC_CS, LOW);

  delayMicroseconds(10);

  for (byte i = 0; i < 16; i++)
  {
    digitalWrite(TC_SCK, HIGH);

    delayMicroseconds(1);

    data <<= 1;

    if (digitalRead(TC_SO))
    {
      data |= 1;
    }

    digitalWrite(TC_SCK, LOW);

    delayMicroseconds(1);
  }

  digitalWrite(TC_CS, HIGH);

  // ----------------------------------------------------------
  // THERMOCOUPLE DISCONNECTED
  // ----------------------------------------------------------

  if (data & 0x0004)
  {
    return -999.0;
  }

  data >>= 3;

  return (data * 0.25) - 24.5;
}