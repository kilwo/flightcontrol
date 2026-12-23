#include <rotaryScanner.h>
#include <util/atomic.h>

/*

     Clockwise ->
     _______     _______
A ___|     |_____|     |____

        _______     _______
B ______|     |_____|     |____

     <- Counter Clockwise

https://www.best-microcontroller-projects.com/rotary-encoder.html

*/

void RotaryScanner::Begin() {
  //Set pins as inputs with pullups
  DDRB  &= B11100001;    // B1 - B4 input
  PORTB |= B00011110;   // B1 - B4 pullup

  DDRD  &= B11110000;    // D0 - D3 input
  PORTD |= B00001111;   // D0 - D3 pullup

  //Timer 3 interrupt at 4kHz, 16MHz / 8 / 500. The handler is in main.cpp
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    TCCR3A = 0;
    TCCR3B = _BV(WGM32) | _BV(CS31);    //CTC mode, prescaler of 8
    TCNT3 = 0;
    OCR3A = 499;
    TIFR3 = _BV(OCF3A);
    TIMSK3 = _BV(OCIE3A);
  }
}

void RotaryScanner::Update() {
  uint8_t dataPins = (PINB & B00011110) >> 1;   // PinA shifted to the bottom nibble
  uint8_t clockPins = (PIND & B00001111);        //PinB in bottom nibble

  for (uint8_t i=0; i<4; i++) {
    int8_t change = readRotary(i, (clockPins & B00000001), (dataPins & B00000001));

    //Don't let the queue overflow and change direction
    if ((change > 0 && _deltas[i] < 127) || (change < 0 && _deltas[i] > -127)) {
      _deltas[i] += change;
    }

    dataPins  = dataPins >> 1;
    clockPins = clockPins >> 1;
  }
}

int8_t RotaryScanner::readRotary(uint8_t id, bool clock, bool data) {
  static const int8_t rot_enc_table[] = {0,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0};

  _prevNextCode[id] <<= 2;
  if (data) {_prevNextCode[id] |= 0x02;}
  if (clock) {_prevNextCode[id] |= 0x01;}
  _prevNextCode[id] &= 0x0f;

  if (rot_enc_table[_prevNextCode[id]] ) {
    _store[id] = _store[id] << 4;
    _store[id] = _store[id] | _prevNextCode[id];
    if (_store[id] == 0x2b) return -1;
    if (_store[id] == 0x17) return 1;
  }
  return 0;
}

int8_t RotaryScanner::NextDelta(uint8_t id) {
  int8_t delta = 0;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    if (_deltas[id] > 0) {
      _deltas[id]--;
      delta = 1;
    } else if (_deltas[id] < 0) {
      _deltas[id]++;
      delta = -1;
    }
  }
  return delta;
}

void RotaryScanner::Clear() {
  for (uint8_t i=0; i<4; i++) {
    _deltas[i] = 0;
  }
}
