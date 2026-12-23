#ifndef ROTARY_SCANNER
#define ROTARY_SCANNER

#include <Arduino.h>

class RotaryScanner {
	public:
		void Begin();

    //Called from the Timer 3 interrupt, so steps aren't lost when loop() is busy
    void Update();

    //Take the next queued click: 1, -1, or 0 if there are none
    int8_t NextDelta(uint8_t id);

    //Throw away any queued clicks
    void Clear();
    
  private:
    int8_t readRotary(uint8_t id, bool clock, bool data);

    uint8_t _prevNextCode[4] = {0,0,0,0};
    uint8_t _store[4] = {0,0,0,0};
    volatile int8_t _deltas[4] = {0,0,0,0};     //Deltas are the changes that need to be sent for each encoder
};

#endif
