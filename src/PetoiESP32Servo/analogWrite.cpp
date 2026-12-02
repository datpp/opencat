/*
 * analogWrite.cpp
 *
 *  Created on: Sep 17, 2018
 *      Author: Harry-Laptop
 */

#include "analogWrite.h"
#include "soc/soc_caps.h"
#include "ESP32PWM.h"
boolean ESP32PWM::DISABLE_DAC=false;

void analogWrite(uint8_t APin, uint16_t AValue) {
#if SOC_DAC_SUPPORTED  // the original ESP32 has a DAC on GPIO 25/26; ESP32-S3 has none
	if((APin== 25 ||APin==26)&&!ESP32PWM::DISABLE_DAC){
		dacWrite(APin, AValue);
		return;
	}
#endif
	ESP32PWM* chan = pwmFactory(APin);
	if (AValue == 0) {
		if ((chan != NULL) && chan->attached()) {
			chan->detachPin(APin);
			delete chan;
			pinMode(APin, OUTPUT);
		}
		digitalWrite(APin, 0);
	} else if (AValue >= 255) {
		if ((chan != NULL) && chan->attached()) {
			chan->detachPin(APin);
			delete chan;
			pinMode(APin, OUTPUT);
		}
		digitalWrite(APin, 1);
	} else
	{
		if (chan == NULL) {
			chan = new ESP32PWM();
		}
		if(!chan->attached()){
			chan->attachPin(APin,1000, 8); // This adds the PWM instance to the factory list
			//Serial.println("Attaching AnalogWrite : "+String(APin)+" on PWM "+String(chan->getChannel()));
		}
		chan->write(AValue);
		//    Serial.print( "ledcWrite: " ); Serial.print(  CESP32PWMPinMap[ APin ] - 1 ); Serial.print( " " ); Serial.println( AValue );
	}
}
