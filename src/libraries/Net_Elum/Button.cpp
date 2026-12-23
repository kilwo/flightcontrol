#include "Button.h"

namespace Net_Elum {

  //1=Up, 2=Down, 4=Clicked

  #define StateUp              B1
  #define StateDown           B10
  #define StateClicked       B100

  //A button changes state once the raw input has been steady for the debounce time
  //Clicked is reported for one update when the button is released

  Button::Button(uint8_t debounceMs) {
    _state = StateUp;
    _debounceMs = debounceMs;
    _lastPressed = false;
    _changedAt = 0;
  }

  bool Button::IsUp() {
    return (_state & (StateUp | StateClicked));
  }

  bool Button::IsDown() {
    return (_state & StateDown);
  }

  bool Button::IsClicked() {
    return (_state & StateClicked);
  }

  void Button::UpdateState(bool buttonPressed, uint16_t now) {
    //Stop reporting click
    if (_state == StateClicked) {
      _state = StateUp;
    } 

    if (buttonPressed != _lastPressed) {
      //Still bouncing, restart the timer
      _lastPressed = buttonPressed;
      _changedAt = now;
      return;
    }

    if (buttonPressed == IsDown()) {
      return;   //Nothing to change
    }

    if ((uint16_t)(now - _changedAt) >= _debounceMs) {
      _state = buttonPressed ? StateDown : StateClicked;
    }
  }
}
