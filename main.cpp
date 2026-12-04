/*
* Teensy Microcontroller Embedded Audio Software
*   - Uses PT8211 DAC with Chorus, Flanger, and Bitcrusher effects
*   - Button 1 (pin 2) to change direction of notes to be played
*   - Button 2 (pin 10) to change effects
*   - Dial (pin 14) to change note speed
*   - Set to G phrygian dominant scale
*/

#include <Arduino.h>
#include "Audio.h"
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SerialFlash.h>
#include <iostream>
#include <string>

// create a synthwaveform object, the output object, and the connections
AudioSynthWaveform       waveform1;      //xy=110,75
AudioOutputPT8211        pt8211_1;          //xy=303,78

//audio effects
AudioEffectChorus        chorus;
AudioEffectFlange        flange;
AudioEffectBitcrusher    bitcrusher;

//stereo mixers
AudioMixer4              mixer1;
AudioMixer4              mixer2;

//initialize audio without effects
AudioConnection          patchCord1(waveform1, 0, mixer1, 0);
AudioConnection          patchCord2(waveform1, 0, mixer2, 0);

//chorus
AudioConnection          patchCord3(waveform1, 0, chorus, 0);
AudioConnection          patchCord4(chorus, 0, mixer1, 1);
AudioConnection          patchCord5(chorus, 0, mixer2, 1);

//flanger
AudioConnection          patchCord6(waveform1, 0, flange, 0);
AudioConnection          patchCord7(flange, 0, mixer1, 2);
AudioConnection          patchCord8(flange, 0, mixer2, 2);

//bitcrusher
AudioConnection          patchCord9(waveform1, 0, bitcrusher, 0);
AudioConnection          patchCord10(bitcrusher, 0, mixer1, 3);
AudioConnection          patchCord11(bitcrusher, 0, mixer2, 3);

//total mixer out
AudioConnection          patchCord12(mixer1, 0, pt8211_1, 0);
AudioConnection          patchCord13(mixer2, 0, pt8211_1, 1);

//constants
const u_int8_t kButtonPin = 2;
const u_int8_t kButton2Pin = 10;
const u_int8_t kDialPin = 14;

int effect = 0; //start without effect

//effects parameters
#define CHORUS_DELAY_LENGTH (16*AUDIO_BLOCK_SAMPLES)
  short delayline[CHORUS_DELAY_LENGTH];

#define FLANGER_DELAY_LENGTH (16*AUDIO_BLOCK_SAMPLES)
  short delaylineFlanger[FLANGER_DELAY_LENGTH];

//Am blues scale
float frequencies[8] = {440.0, 523.25, 587.33, 622.25, 659.26, 783.99, 830.61, 880.0};
//G phrygian dominant scale
float frequencies2[8] = {392.0, 415.30, 493.88, 523.25, 587.33, 622.25, 698.46, 783.99};


void setup() {
  //setup audio memory and Serial monitor
  Serial.begin(115200);
  AudioMemory(20);

  // load a sine waveform into waveform 1
  waveform1.begin(WAVEFORM_BANDLIMIT_SAWTOOTH);
  waveform1.frequency(440);
  waveform1.amplitude(0.7);

  // setup a digital pin as an input
  pinMode(kButtonPin, INPUT);
  pinMode(kButton2Pin, INPUT);

  //initialize effects
  chorus.begin(delayline, CHORUS_DELAY_LENGTH, 3);
  flange.begin(delaylineFlanger, FLANGER_DELAY_LENGTH, 3, 2, 0.3);
  bitcrusher.bits(3);
  bitcrusher.sampleRate(5000);

  Serial.println("setup complete!");
}

//changes mixer levels to adjust effect
void changeEffect() {
  mixer1.gain(0, 0.0);  // direct
  mixer1.gain(1, 0.0);  // chorus
  mixer1.gain(2, 0.0);  // flange
  mixer1.gain(3, 0.0);  // flange
  mixer2.gain(0, 0.0);
  mixer2.gain(1, 0.0);
  mixer2.gain(2, 0.0);
  mixer2.gain(3, 0.0);

  if (effect == 0) {
    mixer1.gain(0, 1.0);
    mixer2.gain(0, 1.0);
    Serial.println("No Effect");
  } else if (effect == 1) {
    mixer1.gain(1, 1.0);
    mixer2.gain(1, 1.0);
    Serial.println("Chorus");
  } else if (effect == 2) {
    mixer1.gain(2, 1.0);
    mixer2.gain(2, 1.0);
    Serial.println("Flanger");
  } else if (effect == 3) {
    mixer1.gain(3, 1.0);
    mixer2.gain(3, 1.0);
    Serial.println("Bitcrusher");
  }
}

void loop() {
  //read button (where should button connect?)
  int buttonStatus = digitalRead(kButtonPin);
  int button2Status = digitalRead(kButton2Pin);
  int prevStatus = -1;
  
  //read dial (where should dial connect?)
  float potValue = analogRead(kDialPin);

  // set the amplitude of the waveform
  waveform1.amplitude(0.25);
  
  //loops to play scale continuously
  int i = 0;
  while (true) {
    //ensures i stays in bounds of array
    if (i >= 8) {
      i = 7;
    } else if (i < 0) {
      i = 0;
    }

    //update button and dial vals
    prevStatus = button2Status;
    buttonStatus = digitalRead(kButtonPin);
    button2Status = digitalRead(kButton2Pin);
    potValue = analogRead(kDialPin);

    //adjust freq and delay
    waveform1.frequency(frequencies2[i]);
    delay(potValue / 5.0);

    //change note up/down
    if (buttonStatus == 0) {
      i--;
    } else {
      i++;
    }

    //change effects
    if (button2Status == HIGH && prevStatus == LOW) {
      if (effect > 3) {
        effect = 0;
      } else {
        effect++;
      }
      changeEffect();
    }
}
}
