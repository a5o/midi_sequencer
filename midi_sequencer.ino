#include <MIDI.h>
#include <Wire.h>
#include <LCD.h>
#include <LiquidCrystal_I2C.h>
#include <Rotary.h>

LiquidCrystal_I2C lcd(0x27, 2, 1, 0, 4, 5, 6, 7, 3, POSITIVE); 

MIDI_CREATE_DEFAULT_INSTANCE();

// rotary encoder
int DT1 = 3;
int CLK1 = 2;
int rotaryButton1 = 4;
Rotary rotary1 = Rotary(DT1, CLK1);

// rotary button 1 last read
unsigned long lastread1 = 0;



//initialize variables
int menu = 0;
bool refresh_menu = true;
int nmenu = 2;

typedef enum {triade,seventh,nineth,thirteenth,sus} chord_kind;
typedef enum {down, up} arpeggio_kind;
const int channel = 1; //MIDI Channel 1 (out of 16)
int base_note = 60; //Center C
int scale_mode = 0;
int velocity = 127; //Max Velocity (range is 0-127) - Volume
int base_octave = 5; //from -5 to + 5
String base_note_labels[] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};

//int notes[] = {69, 72, 74, 76, 72, 81, 79};  // melody notes
//int vels[] = {127, 96, 64, 96, 32, 127, 64};  // velocity per note
//int rests[] = {50, 50, 50, 50, 50, 200, 50};  // rests between notes
//int note_mods[] = {0, 0, 0, 0, 3, 3, 3, 3, 0, 0, 0, 0, 5, 5, 3, 3};  // modifies notes for progression

//typedef enum {ionian, dorian, phrygian, lidian, mixolydian, aeolian, locrian} scale_mode;


void rbutton1() {
    // lettura bottone encoder 1
    int reading1 = digitalRead(rotaryButton1);
    if (reading1 == LOW){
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
        refresh_menu = true;
      }else if (result == DIR_CCW) {
        base_note -= 1;
        refresh_menu = true;
      }
      break; 
    }
        case 1:
    {
      if (result == DIR_CW) {
        scale_mode += 1;
        refresh_menu = true;
      }else if (result == DIR_CCW) {
        scale_mode -= 1;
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
    notes[i] = root_note + major_scale[pos] + oct*12;
    // printf("%d %d %d\n", pos, oct, root_note + major_scale[pos] + oct*12);
  }
}

void makeChord(int degree, unsigned int intervals[], unsigned int n_intervals, unsigned int scale_notes[], unsigned int n_scale_notes, unsigned int *notes, unsigned int n_notes)
{
  for (int i = 0; i < n_notes; i++){
    int j = i % n_intervals;
    int pos = (intervals[j]+degree) % n_scale_notes;
    int oct = i / n_intervals;
    notes[i] = scale_notes[pos]+oct*12;
    //printf("j=%d i=%d pos=%d oct=%d note=%d\n", j, i, pos, oct, scale_notes[pos]+oct*12);
  }
}

void makeChordType(int degree, chord_kind chord,unsigned int mode, int octave, unsigned int *notes, unsigned int n_notes) {
  unsigned int scale_notes[7];
  makeScale(60+12*octave,mode,scale_notes);
  switch (chord)
  {
    case triade:
    {
      int intervals[3] = {0, 2, 4};
      makeChord(degree,intervals,3,scale_notes,7,notes,n_notes);
      break;  
    }
    case seventh:
    {
      int intervals[4] = {0, 2, 4, 6};
      makeChord(degree,intervals,4,scale_notes,7,notes,n_notes);
      break;
    }
  }
}

void playNotes(){
  unsigned int notes[5];
  int j = 0;
  makeChordType(j,triade,1,-1,notes,5);
  for (int i=0; i<5; i++){
    MIDI.sendNoteOn(notes[i],127,1);
    delay(100);
    MIDI.sendNoteOff(notes[i],127,1);
    delay(100);
  }
}

void setup(){
    MIDI.begin(MIDI_CHANNEL_OMNI);
    lcd.begin(16, 2); 
    lcd.clear();
    lcd.setCursor(0, 0); 
    lcd.setBacklight(HIGH);
    pinMode(rotaryButton1, INPUT);
    digitalWrite(rotaryButton1, HIGH);
}

void loop() {
  rbutton1();
  rotate1();
  if (refresh_menu){
    switch (menu){
      case 0:
      {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Base note");
        lcd.setCursor(0, 1);
        lcd.print(base_note_labels[base_note/12]+base_note%12);
        refresh_menu = false;
        break;
      } 
      case 1:
      {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Scale mode");
        lcd.setCursor(0, 1);
        lcd.print(scale_mode);
        refresh_menu = false;
        break;
      }
    }
  }
}
