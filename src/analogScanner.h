#ifndef ANALOG_SCANNER
#define ANALOG_SCANNER

#include <Arduino.h>

class AnalogScanner {
	public:
		void Begin();
    void Update();

    //Filtered values, 0 to 1023
    int A0Val;
    int A1Val;

    bool HasChanged;

  private:
    void Start(uint8_t adc_port);
    uint16_t ReadBlocking(uint8_t adc_port);
    bool Filter(uint16_t &sum, int &reported);

    //Running sums for the smoothing filters (16 x the smoothed value)
    uint16_t _A0Sum;
    uint16_t _A1Sum;

    bool _modeA0;

};

#endif
