#include <matrixScanner.h>
/*  Matrix Scanning Logic

All columns are input with pullup

All Rows are high when not in use 
=> high on row and col means nothing happening

For each row:
  Set the row to low, then check each column
  If it's low, buttton pressed

so Row's are out, Cols are in

The diodes (see pinouts.txt) stop current flowing back through other pressed buttons, so any
combination can be held without false presses.

DECISION: The port registers are used directly instead of digitalRead() and digitalWrite(). It is
much faster, and all the columns on a port are read at the same moment. The catch is that the
pins are fixed here, so a wiring change means changing these masks.

DECISION: The bits within a row follow the port pins, not the column numbers:
  bit 0 = D4 (Col 3),  bit 1 = B5 (Col 1),  bit 2 = B6 (Col 2),  bit 3 = D7 (Col 4)
This lets both ports be combined with one OR and one shift.
*/

void MatrixScanner::Begin() {
  
  //Setup Columns

  DDRB &= B10011111;    // B5 & B6
  DDRD &= B01101111;    // D7 & D4
  PORTB |= B01100000;   // B5 & B6 pullup
  PORTD |= B10010000;   // D7 & D4 pullup

  //Setup Rows
  DDRC |= B01000000;    // C6
  DDRE |= B01000000;    // E6
  DDRF |= B00110000;    // F5 & F4

  PORTC |= B01000000;   //Set rows high
  PORTE |= B01000000;
  PORTF |= B00110000;

  rowNum = 0;   //Start at the first row
  MatrixState = 0;  //Default that all the buttons are up
  innerState = 0;
  IsValid = true;
}

//This scans one row, must be called repeatedly. Four calls make a full scan
//DECISION: One row per call keeps each pass of loop() short
void MatrixScanner::UpdateMatrix() {
  IsValid = false;

  //Set the correct row to low
  if (rowNum == 0) {
    PORTC &= B10111111;
  } else if (rowNum == 1) {
    PORTE &= B10111111;
  } else if (rowNum == 2) {
    PORTF &= B11101111;
  } else {
    PORTF &= B11011111;
  }

  //DECISION: A pressed column needs a moment to be pulled low through its diode and wiring. This short
  //wait is the one exception to the "no delays" rule in loop(). The slower change, a column rising
  //back up through its weak internal pullup, happens between calls while the rest of loop() runs
  delayMicroseconds(3);   //Let the column lines settle before reading them

  uint8_t rowShift = rowNum << 2;    //Multiply by 4
  //The columns use different bits on each port (B5, B6 and D4, D7), so they combine without clashing
  uint16_t row = (PINB & B01100000) | (PIND & B10010000);
  uint16_t mask = B00001111;      //Mask for last four bits

  row = row >> 4;           //Shift into lower nibble
  row = ~row;               //Turn low state on into a 1
  row &= mask;              //Keep only the last nibble
  if (rowShift > 0) {
    row = row << rowShift;    //Shift to the correct place
    mask = mask << rowShift;  //Also shift the mask
  }

  //Replace just this row, leaving the other rows as they were
  innerState &= ~(mask);   //Turn off all the bits I'm thinking off
  innerState |= row;       //Turn them back on if needed

  rowNum++;
  if (rowNum == 4) {
    //All the rows are done, publish the result
    //DECISION: Only complete scans are published, so MatrixState never mixes old and new rows
    rowNum = 0;  
    MatrixState = innerState;
    IsValid = true;   
  }
    
  // Set the rows high
  PORTC |= B01000000;   //Set rows high
  PORTE |= B01000000;
  PORTF |= B00110000;
}