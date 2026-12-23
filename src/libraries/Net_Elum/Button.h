#ifndef NET_ELUM_BUTTON
#define NET_ELUM_BUTTON

#include <Arduino.h>

namespace Net_Elum {
  //Debounces a single button. It knows nothing about pins, so it works with any input source
  class Button {
    public:
      //ctor
      Button(uint8_t debounceMs);

      //IsUp is also true while clicked, as the button has been released
      //IsClicked is true for one update after the release
      bool IsUp();
      bool IsDown();
      bool IsClicked();
      
      //Call Update State regularly with the raw input and the current millis()
      void UpdateState(bool buttonPressed, uint16_t now);

    private:
      uint8_t _state;              //1=Up, 2=Down, 4=Clicked
      uint8_t _debounceMs;         //How long the input must be steady to cause a button state change
      bool _lastPressed;           //Raw input at the last update
      uint16_t _changedAt;         //When the raw input last changed
  };
}
#endif
