#include <analogScanner.h>
/*  Analog Scanning Logic

Each reading goes through a smoothing filter, then a dead band. The reported value only
moves when the smoothed value is at least DeadBand counts away from it, so a slider that
isn't being touched doesn't generate a stream of USB reports.

DECISION: The ADC registers are used directly instead of analogRead(), which waits about 0.1ms
for each reading. Here a conversion is started, and the result is picked up on a later pass of
loop(). There is only one ADC, so the two sliders take turns.
*/

//ADC channel numbers. The Arduino pins A0 and A1 are channels 7 and 6 on this chip
#define ADCA1 B0110
#define ADCA0 B0111

//The ADSC bit stays on while a conversion is running
#define ADCWorking (ADCSRA & B01000000)

//DECISION: Smoothing by a power of 2 means the filter only needs shifts, no slow division.
//The largest sum is 1023 x 16 = 16368, which fits in 16 bits
const uint8_t FilterShift = 4;    //Smooth over ~16 readings
const int DeadBand = 4;           //ADC counts, out of 1023
const int AnalogMax = 1023;

void AnalogScanner::Begin() {
  DDRF &= B00111111;    // F7 & F6 as inputs
  PORTF &= B00111111;   // F7 & F6 no pullup

  ADCSRA = B10000111;   // turn ADC on with prescaler of 128
  ADMUX = B01000000;  // Voltage Reference Selection - AVcc with external capacitor on AREF pin = Default

  //DECISION: Fill the filters with real readings, otherwise the axes would sweep up from 0 at power on
  //Start from the real slider positions. The first conversion after power on is discarded.
  ReadBlocking(ADCA0);
  A0Val = ReadBlocking(ADCA0);
  A1Val = ReadBlocking(ADCA1);
  _A0Sum = (uint16_t)A0Val << FilterShift;
  _A1Sum = (uint16_t)A1Val << FilterShift;

  HasChanged = false;
  _modeA0 = true;
  Start(ADCA0);
}

void AnalogScanner::Update() {
  HasChanged = false;

  //Still converting, try again next loop
  if (ADCWorking) {
    return;
  }

  //Process the finished reading, then start on the other slider
  if (_modeA0) {
    HasChanged = Filter(_A0Sum, A0Val);
    _modeA0 = false;
    Start(ADCA1);
  } else {
    HasChanged = Filter(_A1Sum, A1Val);
    _modeA0 = true;
    Start(ADCA0);
  }
}

//Add the latest reading to the filter, returns true if the reported value moved
//sum and reported are references, so the same code updates the values for either slider
bool AnalogScanner::Filter(uint16_t &sum, int &reported) {
  //Running average: take away 1/16 of the sum and add the new reading. No history needs to be stored
  sum += ADC - (sum >> FilterShift);
  int value = sum >> FilterShift;

  if (value == reported) {
    return false;
  }

  //DECISION: Without the end stop check, the dead band could leave a slider stuck just short of 0 or 1023
  //The end stops are always reported so the full range can be reached
  if (abs(value - reported) >= DeadBand || value == 0 || value == AnalogMax) {
    reported = value;
    return true;
  }
  return false;
}

void AnalogScanner::Start(uint8_t adc_port) {
  ADMUX = (ADMUX & B11111000) | (B00000111 & adc_port);  //Set the port
  ADCSRA |= B01000000;              //Set ADSC to start conversion  
}

uint16_t AnalogScanner::ReadBlocking(uint8_t adc_port) {
  Start(adc_port);
  while (ADCWorking) {}
  return ADC;
}
