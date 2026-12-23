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

In the code A is "data" and B is "clock". The pins have pullups, so both are high at rest.

DECISION: The encoders are read by polling on a timer, not with pin change interrupts. Contact
bounce would trigger a burst of pin interrupts, while a timer has a fixed cost. 4kHz is fast
enough to see every step of a quick turn, even when loop() is busy.

*/

void RotaryScanner::Begin() {
  //Set pins as inputs with pullups
  DDRB  &= B11100001;    // B1 - B4 input
  PORTB |= B00011110;   // B1 - B4 pullup

  DDRD  &= B11110000;    // D0 - D3 input
  PORTD |= B00001111;   // D0 - D3 pullup

  //DECISION: Timer 3 is free to use, as Timer 0 runs millis(). Arduino has already set up Timer 3 for
  //PWM, so every setting is replaced. This means no analogWrite() on pin 5, which is a matrix row.
  //Interrupts are off during setup so it can't fire half configured.
  //Timer 3 interrupt at 4kHz, 16MHz / 8 / 500. The handler is in main.cpp
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    TCCR3A = 0;
    TCCR3B = _BV(WGM32) | _BV(CS31);    //CTC mode, prescaler of 8
    TCNT3 = 0;
    //Counts 0 to 499, which is 500 steps
    OCR3A = 499;
    TIFR3 = _BV(OCF3A);
    TIMSK3 = _BV(OCIE3A);
  }
}

//Runs inside the interrupt 4000 times a second, so keep it short
void RotaryScanner::Update() {
  //Line up both ports so bit 0 is the first encoder, bit 1 the second...
  uint8_t dataPins = (PINB & B00011110) >> 1;   // PinA shifted to the bottom nibble
  uint8_t clockPins = (PIND & B00001111);        //PinB in bottom nibble

  for (uint8_t i=0; i<4; i++) {
    int8_t change = readRotary(i, (clockPins & B00000001), (dataPins & B00000001));

    //DECISION: The queue is just a signed count. Turning back cancels clicks that haven't been sent yet
    //Don't let the queue overflow and change direction
    if ((change > 0 && _deltas[i] < 127) || (change < 0 && _deltas[i] > -127)) {
      _deltas[i] += change;
    }

    dataPins  = dataPins >> 1;
    clockPins = clockPins >> 1;
  }
}

/*
DECISION: Bounce is removed by checking the order of the steps, not with a timer, so quick turns
aren't missed.

1. The old and new pin states make a 4 bit code. In a real step only one pin changes, the table has
   a 1 for each of those codes. No change, or both pins changing at once, is ignored.
2. The last two valid codes are kept in _store. A click only counts when they are the final two steps
   back to rest (both high):
     0x2b = 0010 then 1011, A goes high first, then B  -> -1
     0x17 = 0001 then 0111, B goes high first, then A  -> +1

Only the end of the click is checked, so each click counts once and bounce earlier on is harmless.
If an encoder turns the wrong way, swap its A and B wires.
*/
int8_t RotaryScanner::readRotary(uint8_t id, bool clock, bool data) {
  static const int8_t rot_enc_table[] = {0,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0};

  //Move the current state to the old position, then add the new state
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

//Takes one click off the queue, moving the count towards 0
//DECISION: Interrupts are paused, otherwise a click arriving between the read and the write is lost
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

//No need to pause interrupts here, writing a single byte can't be interrupted part way
void RotaryScanner::Clear() {
  for (uint8_t i=0; i<4; i++) {
    _deltas[i] = 0;
  }
}
