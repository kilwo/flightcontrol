#ifndef MATRIX_SCANNER
#define MATRIX_SCANNER

#include <Arduino.h>

//Reads the 4x4 matrix of buttons and switches, one row at a time
//Call UpdateMatrix() every loop, then use MatrixState when IsValid is true
//There is no debounce here, that happens in Button
class MatrixScanner {
	public:
    //Set up the pins
		void Begin();
    //Scan the next row
    void UpdateMatrix();

    //True when the last UpdateMatrix() finished a full scan
    bool IsValid;
    //One bit for each input, 1 is pressed. Row 1 is the lowest 4 bits
    uint16_t MatrixState;

	private:
    //The next row to scan, 0 to 3
    uint8_t rowNum;
    //The scan in progress, copied to MatrixState once all the rows are done
    uint16_t innerState;

};

#endif