#ifndef NET_ELUM_SWITCH
#define NET_ELUM_SWITCH

#include <Arduino.h>

namespace Net_Elum {
  class Switch {
    public:
      //ctor
      Switch(uint16_t newSendTime);

      bool IsOn();
      bool IsOff();

      //Call Update State regularly with the debounced input and the current millis()
      void UpdateState(bool switchOn, uint16_t now);

      //Report the current position, even if it hasn't changed
      void Announce(bool switchOn, uint16_t now);

    private:
      uint8_t state;               // 1=Off-Reporting  2=Off-Idle  4=On-Reporting  8=On-Idle
      uint16_t sendTime;           //How long, in ms, will this toggle report on or off
      uint16_t startedAt;          //When reporting started
  };
}
#endif
