#include <MIDI.h>
#include <Wire.h>
#include <LCD.h>
#include <LiquidCrystal_I2C.h>
#include <Rotary.h>
//#include <SoftwareSerial.h>

LiquidCrystal_I2C lcd(0x27, 2, 1, 0, 4, 5, 6, 7, 3, POSITIVE); 

MIDI_CREATE_DEFAULT_INSTANCE();

// rotary encoder
int DT1 = 3;
int CLK1 = 2;
int rotaryButton1 = 4;
Rotary rotary1 = Rotary(DT1, CLK1);

// rotary button 1 last read
unsigned long lastread1 = 0;

int prevButton = 5;
unsigned long lastread2 = 0;
int nextButton = 6;
unsigned long lastread3 = 0;
int skipButton = 7;
unsigned long lastread4 = 0;

//initialize variables
int menu = 0;
bool refresh_menu = true;
int nmenu = 4; // 0: base_note; 1: scale mode; 2: steps; 3: play

int bpm = 120;
long period;
unsigned long counter = micros();

float duty = 0.5;

const int channel = 1; //MIDI Channel 1 (out of 16)
unsigned int base_note = 0; //Center C
String base_note_labels[] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
unsigned int octave = 5; //from 0 to 10
unsigned int scale_mode = 0;
String scale_mode_labels[] = {"ionian", "dorian", "phrygian", "lidian", "mixolydian", "aeolian", "locrian"};
unsigned int steps[16];
unsigned int curstep = 0;
unsigned int curnote = 60;
bool noteon = false;

void initializeSteps (){
  for (int i = 0; i<16; i++){
    steps[i] = NULL;
  }
}

int findIndex( const int a[], int size, int value )
{
    int index = 0;
    while ( index < size && a[index] != value ) ++index;
    return ( index == size ? -1 : index );
}

void nextbutton() {
  if (menu == 2) {
    // lettura pulsante next
    int reading = digitalRead(nextButton);
    if (reading == LOW){
      // debouncing
      if ((millis() - lastread2) > 250){
        steps[curstep] = curnote;
        curstep += 1;
        if (curstep > 15) {
          curstep = 15;
        }
        lastread2 = millis();
        refresh_menu = true;
      }
    }
  }
}

void prevbutton() {
  if (menu == 2) {
    // lettura pulsante next
    int reading = digitalRead(prevButton);
    if (reading == LOW){
      // debouncing
      if ((millis() - lastread3) > 250){
        steps[curstep] = curnote;
        if (curstep == 0) {
          curstep = 0;
        }else{
          curstep -= 1;
        }
        lastread3 = millis();
        refresh_menu = true;
      }
    }
  }
}

void rbutton1() {
    // lettura pulsante encoder 1
    int reading = digitalRead(rotaryButton1);
    if (reading == LOW){
      // debouncing
      if ((millis() - lastread1) > 250){
        menu += 1;
        if (menu > nmenu-1) {
          menu = 0;
        }
        lastread1 = millis();
        refresh_menu = true;
      }
    }
}

void rotate1() {
  unsigned char result = rotary1.process();
  switch(menu){
    case 0:
    {
      if (result == DIR_CW) {
        base_note += 1;
        if (base_note > 11) {
          base_note = 0;
        }
        curnote = base_note+60;
        refresh_menu = true;
      }else if (result == DIR_CCW) {
        if (base_note == 0){
          base_note = 11;
        }else{
          base_note -= 1;
        }
        curnote = base_note+60;
        refresh_menu = true;
      }
      break; 
    }
    case 1:
    {
      if (result == DIR_CW) {
        scale_mode += 1;
        if (scale_mode > 6){
          scale_mode = 0;
        }    
        refresh_menu = true;
      }else if (result == DIR_CCW) {  
        if (scale_mode == 0){
          scale_mode = 6;
        }else{
          scale_mode -= 1;
        }
        refresh_menu = true;
      }
      break; 
    }
    case 2:
    {
      if (result == DIR_CW) {
        int cur_scale_note = curnote%12+60;
        octave = curnote/12;
        int notes[7];
        makeScale(base_note,scale_mode,notes);
        int idx = findIndex(notes,7,cur_scale_note); 
        idx +=1;
        if (idx > 6) {
          idx = 0;
          octave += 1;
        }
        //if (octave > 10){
          //octave=10;
        //}
        curnote = notes[idx]-60+12*octave;
        if (curnote>127){
          curnote = 127;
          octave = 10;
        }        
        steps[curstep] = curnote;
        refresh_menu = true;
      }else if (result == DIR_CCW) {
        int cur_scale_note = curnote%12+60;
        octave = curnote/12;
        int notes[7];
        makeScale(base_note,scale_mode,notes);
        int idx = findIndex(notes,7,cur_scale_note); 
        idx -=1;
        if (idx < 0) {
          idx = 6;
          octave -= 1;
        }
        //if (octave < 0){
          //octave = 0;
        //}
        curnote = notes[idx]-60+12*octave;
        if (curnote<0){
          curnote = 0;
          octave = 0;
        }
        steps[curstep] = curnote;
        refresh_menu = true;
      }
      break; 
    }    
  }
}

void makeScale(unsigned int root_note, unsigned int mode, unsigned int *notes)
{
  // mode:
  // 0: ionian
  // 1: dorian
  // 2: phrygian
  // 3: lidian
  // 4: mixolydian
  // 5: aeolian
  // 6: locrian
  unsigned int major_scale[7] = {0,2,4,5,7,9,11}; 
  for (int i = 0; i < 7; i++) {
    int pos = (i+mode) % 7;
    int oct = (i+mode) / 7;
    notes[i] = root_note+60 + major_scale[pos] + oct*12;
    // printf("%d %d %d\n", pos, oct, root_note + major_scale[pos] + oct*12);
  }
}

void playNotes(){
  unsigned int notes[5];
  for (int i=0; i<5; i++){
    MIDI.sendNoteOn(notes[i],127,1);
    delay(100);
    //MIDI.sendNoteOff(notes[i],127,1);
    delay(100);
  }
}

void setup(){
    period = 60000000/(bpm);
    initializeSteps();
    MIDI.begin(MIDI_CHANNEL_OMNI);
    //Serial.begin(9600);
    lcd.begin(16, 2); 
    lcd.clear();
    lcd.setCursor(0, 0); 
    lcd.setBacklight(HIGH);
    pinMode(rotaryButton1, INPUT);
    digitalWrite(rotaryButton1, HIGH);
    pinMode(prevButton, INPUT);
    digitalWrite(prevButton, HIGH);
    pinMode(nextButton, INPUT);
    digitalWrite(nextButton, HIGH); 
}

void play(){
  curnote = steps[curstep];
  if (noteon) {
    if ((micros() - counter)>=duty*(0.25*60000000/bpm)){
      MIDI.sendNoteOff(curnote,127,1);
      curstep += 1;
      if (curstep >15) {
        curstep = 0;
      }
      noteon=false;
    }
  }else{
    if ((micros() - counter)>(0.25*60000000/bpm)){
      MIDI.sendNoteOn(curnote,127,1);
      counter = micros();
      noteon=true;
    }
  }
}

void loop() {
  rbutton1();
  nextbutton();
  prevbutton();
  rotate1();
  if ((menu != 3) and (noteon)) {
    MIDI.sendNoteOff(curnote,127,1);
  }
  if (menu == 3){
    play();
  }
  if (refresh_menu){
    switch (menu){
      case 0:
      {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Base note");
        lcd.setCursor(0, 1);
        lcd.print(base_note_labels[base_note]);
        refresh_menu = false;
        break;
      } 
      case 1:
      {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Scale mode");
        lcd.setCursor(0, 1);
        lcd.print(scale_mode_labels[scale_mode]);
        refresh_menu = false;
        break;
      }
      case 2:
      {
        if (steps[curstep] != NULL){
           curnote = steps[curstep];
        }
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Step: ");
        lcd.print(curstep+1);
        lcd.setCursor(0, 1);
        lcd.print(base_note_labels[curnote%12]);
        lcd.print(" octave:");
        lcd.print(curnote/12+1);
        refresh_menu = false;
        break;
      }
      case 3:
      {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Play");
        refresh_menu = false;
      }
    }
  }
}
