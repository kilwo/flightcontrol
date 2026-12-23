#ifndef ROTARY_SCANNER
#define ROTARY_SCANNER

#include <Arduino.h>

//Decodes the four rotary encoders and queues up their clicks
//Update() adds clicks from the interrupt, loop() takes them out one at a time with NextDelta()
class RotaryScanner {
	public:
    //Set up the pins and start the Timer 3 interrupt
		void Begin();

    //Called from the Timer 3 interrupt, so steps aren't lost when loop() is busy
    void Update();

    //Take the next queued click: 1, -1, or 0 if there are none
    int8_t NextDelta(uint8_t id);

    //Throw away any queued clicks
    void Clear();
    
  private:
    //Decode one encoder: 1 or -1 when a click completes, otherwise 0
    int8_t readRotary(uint8_t id, bool clock, bool data);

    //The previous and current pin states for each encoder, as 4 bits: old data, old clock, data, clock
    uint8_t _prevNextCode[4] = {0,0,0,0};
    //The last two valid steps for each encoder, 4 bits each
    uint8_t _store[4] = {0,0,0,0};
    //DECISION: volatile as this is shared between the interrupt and loop()
    volatile int8_t _deltas[4] = {0,0,0,0};     //Deltas are the changes that need to be sent for each encoder
};

#endif
