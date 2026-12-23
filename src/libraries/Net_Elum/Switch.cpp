#include "Switch.h"

namespace Net_Elum {

  //DECISION: Each idle state is the bit after its reporting state, UpdateState relies on this order
  #define StateOffReporting   B1
  #define StateOffIdle       B10
  #define StateOnReporting  B100
  #define StateOnIdle      B1000

  //A switch will indicate a change of state for sendTime ms when it is moved from off to on or vice versa

  Switch::Switch(uint16_t newSendTime) {
    state = StateOffIdle;
    sendTime = newSendTime;
    startedAt = 0;
  }

  //Report nothing if the switch is idle
  bool Switch::IsOn() {
    return (state == StateOnReporting);
  }

  bool Switch::IsOff() {
    return (state == StateOffReporting);
  }

  //Start (or restart) reporting. Also used by UpdateState when the switch moves
  void Switch::Announce(bool switchOn, uint16_t now) {
    state = switchOn ? StateOnReporting : StateOffReporting;
    startedAt = now;
  }

  //1=Off-Reporting  2=Off-Idle  4=On-Reporting  8=On-Idle
  void Switch::UpdateState(bool switchOn, uint16_t now) {
    //The position at the last update, whether or not it is still reporting
    bool wasOn = state & (StateOnReporting | StateOnIdle);

    if (switchOn != wasOn) {
      //Moved. If the last movement is still being reported, this replaces it
      Announce(switchOn, now);
    } else if ((state & (StateOffReporting | StateOnReporting)) && (uint16_t)(now - startedAt) >= sendTime) {
      //Stop reporting
      state = state << 1;   //Idles are always double reporting
    }
  }
}
