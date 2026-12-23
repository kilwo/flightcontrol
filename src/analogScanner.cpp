#include <analogScanner.h>
/*  Analog Scanning Logic

Each reading goes through a smoothing filter, then a dead band. The reported value only
moves when the smoothed value is at least DeadBand counts away from it, so a slider that
isn't being touched doesn't generate a stream of USB reports.
*/

#define ADCA1 B0110
#define ADCA0 B0111

#define ADCWorking (ADCSRA & B01000000)

const uint8_t FilterShift = 4;    //Smooth over ~16 readings
const int DeadBand = 4;           //ADC counts, out of 1023
const int AnalogMax = 1023;

void AnalogScanner::Begin() {
  DDRF &= B00111111;    // F7 & F6 as inputs
  PORTF &= B00111111;   // F7 & F6 no pullup

  ADCSRA = B10000111;   // turn ADC on with prescaler of 128
  ADMUX = B01000000;  // Voltage Reference Selection - AVcc with external capacitor on AREF pin = Default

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

  if (ADCWorking) {
    return;
  }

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
bool AnalogScanner::Filter(uint16_t &sum, int &reported) {
  sum += ADC - (sum >> FilterShift);
  int value = sum >> FilterShift;

  if (value == reported) {
    return false;
  }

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
