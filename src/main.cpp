#include <Arduino.h>
#include "libraries/Net_Elum/Button.h"
#include "libraries/Net_Elum/Switch.h"
#include "matrixScanner.h"
#include "analogScanner.h"
#include "rotaryScanner.h"
#include <Joystick.h>
#include <USBDesc.h>

MatrixScanner matrixScanner;
AnalogScanner analogScanner;
RotaryScanner rotaryScanner;

//All times are in ms
const uint8_t buttonDebounceTime = 8;     //Input must be steady for this long
const uint16_t toggleSendTime = 200;      //Length of the button press sent when a switch moves
const uint16_t rotaryOnTime = 35;         //Length of the button press sent for each encoder click
const uint16_t rotaryOffTime = 35;        //Gap after each press, so the sim sees separate presses
const uint16_t axisSendInterval = 10;     //Send slider changes at most this often
const uint16_t refreshInterval = 500;     //Resend the full state this often
const uint16_t usbSettleTime = 1000;      //Wait after USB connects before sending switch positions

//The joystick is the only pluggable USB device, so it gets the first endpoint after the serial port
const uint8_t joystickEndpoint = CDC_FIRST_ENDPOINT + CDC_ENPOINT_COUNT;

Joystick_ Joystick(
  JOYSTICK_DEFAULT_REPORT_ID, //hidReportId
  JOYSTICK_TYPE_JOYSTICK,     //joystickType
  26,                         //buttonCount
  0,                          //hatSwitchCount
  false,                      //includeXAxis
  true,                       //includeYAxis
  false,                      //includeZAxis
  false,                      //includeRxAxis
  true,                       //includeRyAxis
  false,                      //includeRzAxis
  false,                      //includeRudder
  false,                      //includeThrottle
  false,                      //includeAccelerator
  false,                      //includeBrake
  false                       //includeSteering
);

//A button handler for each of the 16 matrixed buttons and switches
Net_Elum::Button buttons[16] = {
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime),
    Net_Elum::Button(buttonDebounceTime)
};

/* Button mappings
[0..7] - Rotary Encoders
[8..11] - Rotary Buttons
[12..23] - Buttons and Switches
 - 15 & 19 are toggle inputs maping 15 -> [15, 24]   19 -> [19, 25]
*/

//The two toggles need to get the button state mapped over
// There is no debounce here as it happens in the button that handles the switch input
Net_Elum::Switch toggles[2] = {
  Net_Elum::Switch(toggleSendTime),
  Net_Elum::Switch(toggleSendTime)
};

//Use this to track if a button state change needs to be sent
bool buttonState[26] = {
  false, false, false, false, false, false, false, false, 
  false, false, false, false, false, false, false, false, 
  false, false, false, false, false, false, false, false, 
  false, false
};

//This is the last state of the buttons, diff used to check if anything needs to be sent
bool lastButtonState[26] = {
  false, false, false, false, false, false, false, false, 
  false, false, false, false, false, false, false, false, 
  false, false, false, false, false, false, false, false, 
  false, false
};

//Each encoder click is sent as a button press followed by a gap
enum RotaryPhase : uint8_t { RotaryIdle, RotaryOn, RotaryOff };
RotaryPhase rotaryPhase[4] = {RotaryIdle, RotaryIdle, RotaryIdle, RotaryIdle};
uint16_t rotaryPhaseStart[4] = {0,0,0,0};

//USB connection tracking
bool usbConfigured = false;     //Was USB configured on the last pass
bool usbSynced = false;         //Have the switch positions been sent since USB connected
uint16_t usbConfiguredAt = 0;

//There is something to send. These stay set until it has actually been sent
bool reportPending = false;
bool axisPending = false;
uint16_t lastReportAt = 0;

//Read the encoders on a timer so clicks aren't lost if loop() is held up
ISR(TIMER3_COMPA_vect) {
  rotaryScanner.Update();
}

void setup() {
  
  /*while (!Serial) {
    ; // wait for serial port to connect. Needed for native USB
  }*/
  

  //Call begin on each scanner to init the pinState
  matrixScanner.Begin();
  analogScanner.Begin();
  rotaryScanner.Begin();

  //Set the analog range to match the ADC
  //Physical values will be scaled.
  Joystick.setYAxisRange(0,1023);
  Joystick.setRyAxisRange(0,1023);
  Joystick.setYAxis(analogScanner.A0Val);
  Joystick.setRyAxis(analogScanner.A1Val);

  //Start the joystick
  Joystick.begin(false);
} 

//Switches are held until USB is ready, then both report their current position
void updateToggle(Net_Elum::Switch &toggle, bool isOn, bool syncNow, uint16_t now) {
  if (syncNow) {
    toggle.Announce(isOn, now);
  } else if (usbSynced) {
    toggle.UpdateState(isOn, now);
  }
}

// Superloop - No delays!
void loop() {
  
  //16 bits is plenty for these timers, differences are still right when it wraps
  uint16_t now = millis();

  // ***** USB Connection ******
  bool configured = USBDevice.configured();
  if (configured && !usbConfigured) {
    //Just connected, give the computer time to start listening
    usbConfiguredAt = now;
  }
  if (!configured) {
    usbSynced = false;
  }
  usbConfigured = configured;

  bool syncNow = configured && !usbSynced && (uint16_t)(now - usbConfiguredAt) >= usbSettleTime;
  bool usbActive = configured && !USBDevice.isSuspended();

  if (!usbActive || !usbSynced) {
    //Nobody is listening, don't save up encoder clicks to send later
    rotaryScanner.Clear();
  }
  // ***** End USB Connection ******

  //copy the button state from this to last
  memcpy(lastButtonState, buttonState, sizeof(buttonState[0])*26);  
  
  // ***** Rotary Encoders ******
  for (uint8_t i=0; i<4; i++) {
    uint8_t upIndex = i << 1;     //Multiply by two
    uint8_t downIndex = upIndex + 1;
    uint16_t elapsed = now - rotaryPhaseStart[i];

    if (rotaryPhase[i] == RotaryOn && elapsed >= rotaryOnTime) {
      //End of the press, start the gap
      buttonState[upIndex] = false;
      buttonState[downIndex] = false;
      rotaryPhase[i] = RotaryOff;
      rotaryPhaseStart[i] = now;
    } else if (rotaryPhase[i] == RotaryOff && elapsed >= rotaryOffTime) {
      rotaryPhase[i] = RotaryIdle;
    }

    if (rotaryPhase[i] == RotaryIdle) {
      //Check if there is any action to send
      int8_t delta = rotaryScanner.NextDelta(i);

      if (delta != 0) {
        buttonState[delta > 0 ? upIndex : downIndex] = true;
        rotaryPhase[i] = RotaryOn;
        rotaryPhaseStart[i] = now;
      }
    }
  }  
  // ***** End Rotary Encoders ******

  // ***** Button Matrix ******
  matrixScanner.UpdateMatrix();                         //Update internal state to match physical state
  
  if (matrixScanner.IsValid) {                          //Matrix only valid once every 4 loops after all cols and rows scanned
    uint16_t localstate = matrixScanner.MatrixState;

    //Map matrix onto button array
    for (uint8_t i=0; i<16; i++) {
      buttons[i].UpdateState(localstate & B00000001, now);
      localstate = localstate >> 1;

      //Four rotary encoders up/down rotation are button 0-7, map above that
      uint8_t buttonIndex = i+8;

      if (buttonIndex == 15) {
        //Button index 15 maps to switch buttons 15 and 24
        //15 is the off event, 24 is the on event
        updateToggle(toggles[0], buttons[i].IsDown(), syncNow, now);
        
        buttonState[15] = false;
        buttonState[24] = false;

        if (toggles[0].IsOff()) {
          buttonState[15] = true;
        }
        if (toggles[0].IsOn()) {
          buttonState[24] = true;
        }

      } else if (buttonIndex == 19) {
        //Button index 19 maps to switch buttons 19 and 25
        //19 is the off event, 25 is the on event
        updateToggle(toggles[1], buttons[i].IsDown(), syncNow, now);

        buttonState[19] = false;
        buttonState[25] = false;

        if (toggles[1].IsOff()) {
          buttonState[19] = true;
        }
        if (toggles[1].IsOn()) {
          buttonState[25] = true;
        }
        
      } else {
        if (buttons[i].IsDown()) {
          buttonState[buttonIndex] = true;
        } else {
          buttonState[buttonIndex] = false;
        }
      }
    }

    if (syncNow) {
      usbSynced = true;
    }
  }

  for (uint8_t i=0; i<26; i++) {
    if (buttonState[i] != lastButtonState[i]) {
      //It has changed, we need to send it
      Joystick.setButton(i, buttonState[i]);
      reportPending = true;
    }
  }
  // ***** End Button Matrix ******

  // ***** Analog Sliders ******
  analogScanner.Update();
  if (analogScanner.HasChanged) {
    Joystick.setYAxis(analogScanner.A0Val);
    Joystick.setRyAxis(analogScanner.A1Val);
    axisPending = true;
  }
  // ***** End Analog Sliders ******

  // ***** Joystick sender ******
  // Button changes go straight away, slider changes are rate limited, and everything is
  // resent now and then in case the computer missed something
  uint16_t sinceReport = now - lastReportAt;
  if ((axisPending && sinceReport >= axisSendInterval) || sinceReport >= refreshInterval) {
    reportPending = true;
  }

  // sendState() wakes a sleeping computer, and blocks if the USB buffer is full. Avoid both,
  // the report stays pending until it can be sent
  if (reportPending && usbActive && USB_SendSpace(joystickEndpoint) > 0) {
    Joystick.sendState();
    reportPending = false;
    axisPending = false;
    lastReportAt = now;
  }
}
