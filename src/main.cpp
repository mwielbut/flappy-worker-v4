#include <Arduino.h>
#include <ArduinoLog.h>
#include "SerialTransfer.h"

#include "logger.h"

/*****************************/
/******* SET LOG LEVEL *******/
#define LOG_LEVEL LOG_LEVEL_VERBOSE
/*****************************/
/******** SET POSITION *******/
#define POSITION 0
/*****************************/
/****** SET SCREEN SIZE ******/
#define SCREEN_SIZE 40
/*****************************/
/**** SET ALPHABET_SIZE ******/
#define ALPHABET_SIZE 52
/*****************************/
/******* SET ALPHABET ********/
/**** Lowercase is color *****/
/********** g = 🟩 ************/
/********** r = 🟥 ************/
/********** y = 🟨 ************/
/********** p = 🟪 ************/
/********** w = ⬜ ************/
#define ALPHABET " ABCDEFGHIJKLMNOPQRSTUVWXYZg0123456789r.?-$'#yp,!@&w"

/*****************************/
/**** DON'T CHANGE BELOW *****/
#define SERIAL_RATE 115200
#define UNKNOWN_LETTER ' '
#define HALL_OFFSET_STEPS 101
#define DEFAULT_CORRECTION 0   // stepper steps
#define HALL_PIN 5             // pin of hall-effect sensor
#define MOTOR_RESET_PIN 11     // pin of RST for motor driver
/***WARNING: PIN 13 IS THE SAME as LED_BUILTIN, do not use LED_BUILTIN if using this pin***/
#define MOTOR_DIRECTION_PIN 13 // pin of DIR for motor driver 
#define MOTOR_STEP_PIN 12      // pin of STEP for motor driver
#define MOTOR_DIRECTION 1      // always forward
#define STEP_TIME 10000         // 5000 microseconds = 30 RPM
#define FULL_ROTATION_STEPS 200
/*****************************/

SerialTransfer wireData;
const String alphabet = ALPHABET;
uint8_t correction = DEFAULT_CORRECTION;
char letter;

// Energize motor.
void energizeMotor()
{
  digitalWrite(MOTOR_RESET_PIN, HIGH);
  delay(200);
}

// Deenergize motor.
void deenergizeMotor()
{
  digitalWrite(MOTOR_RESET_PIN, LOW);
  delay(200);
}

// Rotate motor one step.
void stepMotor()
{
  digitalWrite(MOTOR_STEP_PIN, HIGH);
  delayMicroseconds(STEP_TIME);
  digitalWrite(MOTOR_STEP_PIN, LOW);
  delayMicroseconds(STEP_TIME);
}

int calculateStepsToLetter(char toLetter)
{
  int toLetterPositionAbsolute = (alphabet.indexOf(toLetter) * FULL_ROTATION_STEPS) / ALPHABET_SIZE ;

  return (toLetterPositionAbsolute - HALL_OFFSET_STEPS + FULL_ROTATION_STEPS) % FULL_ROTATION_STEPS;
}

void moveTo(char toLetter, uint8_t toCorrection)
{
  if (correction != toCorrection)
  {
    Log.infoln("Updating to correction: `%d`", toCorrection);
    correction = toCorrection;
  }

  if (alphabet.indexOf(toLetter) < 0)
  {
    Log.verboseln("Letter `%c` is unsupported, defaulting to `%c`", toLetter, UNKNOWN_LETTER);
    toLetter = UNKNOWN_LETTER;
  }

  if (letter == toLetter)
  {
    Log.verboseln("Already on letter `%c`, skipping", toLetter);
    return;
  }

  Log.infoln("Moving to letter: `%c`", toLetter);

  // get the motor ready to move
  energizeMotor();

  //  rotate until HIGH is detected (in the case that we start over the hall sensor)
  for (int x = 0; x < FULL_ROTATION_STEPS; x++)
  {
    stepMotor();

    if (digitalRead(HALL_PIN) == HIGH) // HIGH = MAGNET IS NOT NEAR
    {
      break;
    }
  }

  // rotate until LOW is detected (over hall sensor, home position)
  for (int x = 0; x < FULL_ROTATION_STEPS; x++)
  {
    stepMotor();

    if (digitalRead(HALL_PIN) == LOW) // LOW = MAGNET IS NEAR
    {
      break;
    }
  }

  Log.verboseln("Over home position");

  long steps =  calculateStepsToLetter(toLetter) - correction;
  if (steps == 0)
  {
    steps = FULL_ROTATION_STEPS;
  }

  // rotate specific count of steps
  for (int x = 0; x < steps; x++)
  {
    stepMotor();
  }

  // settle any motion
  delay(100);

  // put motor back to sleep
  deenergizeMotor();
  letter = toLetter;
}

void poll()
{
  if (wireData.available())
  {
    uint16_t recSize = 0;
    uint8_t corrections[SCREEN_SIZE];
    char message[SCREEN_SIZE];
    recSize = wireData.rxObj(corrections, recSize);
    recSize = wireData.rxObj(message, recSize);

    Log.verboseln("Received corrections:");
    for (size_t i = 0; i < SCREEN_SIZE; i++)
    {
      Log.verboseln("%d ->  %d", i, corrections[i]);
    }
    Log.verboseln("");
    Log.verboseln(F("Received message:"));
    for (size_t i = 0; i < SCREEN_SIZE; i++)
    {
      Log.verboseln("%d -> %c", i, message[i]);
    }
    Log.verboseln("");
    Log.verboseln("");

    char toLetter = message[POSITION];
    uint8_t toCorrection = corrections[POSITION];

    moveTo(toLetter, toCorrection);
  }
}

void setup()
{
  pinMode(HALL_PIN, INPUT_PULLUP);
  pinMode(MOTOR_STEP_PIN, OUTPUT);
  pinMode(MOTOR_DIRECTION_PIN, OUTPUT);
  pinMode(MOTOR_RESET_PIN, OUTPUT);
  digitalWrite(MOTOR_DIRECTION_PIN, MOTOR_DIRECTION);
  Serial.begin(SERIAL_RATE);
  Serial1.begin(SERIAL_RATE);
  wireData.begin(Serial1);

  setupLogger();

  // Give everything some time to start up.
  delay(1000);

  // Put motor to sleep awaiting commands.
  deenergizeMotor();

  Log.infoln("Setup complete, position %d.", POSITION);
}

void loop()
{
  poll();
}

