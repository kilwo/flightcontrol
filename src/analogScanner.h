#ifndef ANALOG_SCANNER
#define ANALOG_SCANNER

#include <Arduino.h>

//Reads the two sliders in the background and smooths out the noise
//Call Update() every loop, then use A0Val and A1Val when HasChanged is true
class AnalogScanner {
	public:
    //Set up the ADC and take the first readings. Waits for the ADC, so only call from setup()
		void Begin();
    //Collect a reading if one is ready, never waits
    void Update();

    //Filtered values, 0 to 1023
    int A0Val;
    int A1Val;

    //Did either value change in the last Update()
    bool HasChanged;

  private:
    //Start a conversion and return straight away
    void Start(uint8_t adc_port);
    //Start a conversion and wait for the result
    uint16_t ReadBlocking(uint8_t adc_port);
    bool Filter(uint16_t &sum, int &reported);

    //Running sums for the smoothing filters (16 x the smoothed value)
    uint16_t _A0Sum;
    uint16_t _A1Sum;

    //Which slider is being converted now, true for A0, false for A1
    bool _modeA0;

};

#endif
