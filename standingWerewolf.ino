// Three linear actuators (torso, neck, shoulder), two relays each (active-LOW)
// LOW = relay ON, HIGH = relay OFF
// Extends/retracts all three together; each stops at its own configurable time.

#include <Arduino.h>
#include "DYPlayerArduino.h"

// Initialise the DYPlayer
DY::Player player;

// Track cycle timing
uint32_t lastCycleTime = 0;

struct Actuator
{
  int extendRelayPin;  // coil for extend direction
  int retractRelayPin; // coil for retract direction
};

// ----------------- CONFIGURE PINS -----------------
const Actuator torso = {5, 4}; // {extendPin, retractPin}
const Actuator neck = {7, 6};
const Actuator shoulder = {8, 9};
// --------------------------------------------------

// --------- CONFIGURE DURATIONS (ms) ---------------
uint32_t TORSO_EXT_MS = 2500;
uint32_t NECK_EXT_MS = 2500; // start near 1s; adjust as needed
uint32_t SHOULDER_EXT_MS = 3500;

uint32_t TORSO_RET_MS = 2500;
uint32_t NECK_RET_MS = 2500;
uint32_t SHOULDER_RET_MS = 3500;

// Delay between end of extend and start of retract
uint32_t EXTEND_RETRACT_DELAY_MS = 4000; // adjust as needed

// Delay before playing sound (ms)
uint32_t SOUND_DELAY_MS = 1000; // adjust as needed

// Interval between animation cycles (ms) - 5 minutes = 300000ms
uint32_t CYCLE_INTERVAL_MS = 300000; // adjust as needed (5 minutes default)

// Startup delay before first animation cycle (ms)
uint32_t STARTUP_DELAY_MS = 15000; // adjust as needed (5 seconds default)
// --------------------------------------------------

const uint16_t DEADTIME_MS = 50; // break-before-make between directions
const uint8_t RELAY_ON = LOW;
const uint8_t RELAY_OFF = HIGH;

// ---- Safe initialization: write OFF before pinMode to avoid boot glitches ----
void safeInitPin(int pin)
{
  digitalWrite(pin, RELAY_OFF); // OFF while still INPUT
  pinMode(pin, OUTPUT);         // now it drives OFF immediately
}

// ---- Interlocked write for a single actuator: never allow both relays ON ----
void setActuator(const Actuator &ax, bool extendOn, bool retractOn)
{
  if (extendOn && retractOn)
  { // interlock safety
    extendOn = false;
    retractOn = false;
  }
  digitalWrite(ax.extendRelayPin, extendOn ? RELAY_ON : RELAY_OFF);
  digitalWrite(ax.retractRelayPin, retractOn ? RELAY_ON : RELAY_OFF);
}

inline void allOff(const Actuator &ax) { setActuator(ax, false, false); }

void extendOn(const Actuator &ax)
{
  allOff(ax);
  delay(DEADTIME_MS);
  setActuator(ax, true, false); // extend ON
}

void retractOn(const Actuator &ax)
{
  allOff(ax);
  delay(DEADTIME_MS);
  setActuator(ax, false, true); // retract ON
}

void actuatorOff(const Actuator &ax) { allOff(ax); }

// ---- Extend ALL three together with independent stop times (blocking) ----
// ---- Extend ALL three together with independent stop times (blocking) ----
void extendAllFor(uint32_t torsoMs, uint32_t neckMs, uint32_t shoulderMs)
{
  extendOn(torso);
  extendOn(neck);
  extendOn(shoulder);

  const uint32_t t0 = millis();
  bool torsoOn = true, neckOn = true, shoulderOn = true;
  bool soundPlayed = false;

  while (torsoOn || neckOn || shoulderOn)
  {
    uint32_t elapsed = millis() - t0;

    if (torsoOn && elapsed >= torsoMs)
    {
      actuatorOff(torso);
      torsoOn = false;
    }
    if (neckOn && elapsed >= neckMs)
    {
      actuatorOff(neck);
      neckOn = false;
    }

    // Play sound after neck AND torso finish (shoulder can keep going)
    if (!soundPlayed && !torsoOn && !neckOn)
    {
      player.playSpecified(1);
      soundPlayed = true;
    }

    if (shoulderOn && elapsed >= shoulderMs)
    {
      actuatorOff(shoulder);
      shoulderOn = false;
    }

    delay(1);
  }
}

// ---- Retract ALL three together with independent stop times (blocking) ----
void retractAllFor(uint32_t torsoMs, uint32_t neckMs, uint32_t shoulderMs)
{
  retractOn(torso);
  retractOn(neck);
  retractOn(shoulder);

  const uint32_t t0 = millis();
  bool torsoOn = true, neckOn = true, shoulderOn = true;

  while (torsoOn || neckOn || shoulderOn)
  {
    uint32_t elapsed = millis() - t0;

    if (torsoOn && elapsed >= torsoMs)
    {
      actuatorOff(torso);
      torsoOn = false;
    }
    if (neckOn && elapsed >= neckMs)
    {
      actuatorOff(neck);
      neckOn = false;
    }
    if (shoulderOn && elapsed >= shoulderMs)
    {
      actuatorOff(shoulder);
      shoulderOn = false;
    }

    delay(1);
  }
}

void setup()
{
  // Initialize DYPlayer
  player.begin();
  player.setVolume(26); // 50% Volume

  // Safe init for all relay pins
  safeInitPin(torso.extendRelayPin);
  safeInitPin(torso.retractRelayPin);
  safeInitPin(neck.extendRelayPin);
  safeInitPin(neck.retractRelayPin);
  safeInitPin(shoulder.extendRelayPin);
  safeInitPin(shoulder.retractRelayPin);

  // Initialize last cycle time (will run immediately on first loop)
  lastCycleTime = millis() - CYCLE_INTERVAL_MS;

  // Startup delay to prevent animation from starting immediately on power-up
  delay(STARTUP_DELAY_MS);
}

void loop()
{
  // Check if it's time to run the animation cycle
  if (millis() - lastCycleTime >= CYCLE_INTERVAL_MS)
  {
    // Extend all three using current config
    // Sound will play after neck and torso finish (shoulder can continue)
    extendAllFor(TORSO_EXT_MS, NECK_EXT_MS, SHOULDER_EXT_MS);

    // Configurable delay between extend and retract
    delay(EXTEND_RETRACT_DELAY_MS);
    retractAllFor(TORSO_RET_MS, NECK_RET_MS, SHOULDER_RET_MS);

    // Update last cycle time
    lastCycleTime = millis();
  }

  delay(100); // Small delay to avoid tight loop
}
