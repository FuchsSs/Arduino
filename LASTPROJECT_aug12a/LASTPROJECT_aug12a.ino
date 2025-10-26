#include <IRremote.h>
#include <LiquidCrystal.h>
#include <EEPROM.h>

#define LED1 10                     //LED
#define LED2 11
#define LED3 12 
#define LED_ARRAY_SIZE 3
byte LEDArray[LED_ARRAY_SIZE] = {LED1, LED2, LED3};
byte LEDArrayState[LED_ARRAY_SIZE] = {LOW, LOW, LOW};

#define BUTTON 2

#define PHOTORESISTOR A0            // PHOTORESISTOR 


#define IR_RECEIVE 5               // IR
#define IR_BUTTON_0 12
#define IR_BUTTON_1 16
#define IR_BUTTON_2 17
#define IR_BUTTON_3 18
#define IR_BUTTON_FUNC_STOP 2
#define IR_BUTTON_START 0
#define IR_BUTTON_UP 10
#define IR_BUTTON_DOWN 8


#define LCD_RS A5           
#define LCD_E A4
#define LCD_D4 6
#define LCD_D5 7
#define LCD_D6 8
#define LCD_D7 9
LiquidCrystal lcd(LCD_RS, LCD_E, LCD_D4, LCD_D5, LCD_D6, LCD_D7);

#define ECHO 3                    
#define TRIGGER 4

#define EEPROM_LENGTHSTATE_DEFAULT true


unsigned long lasttimeUltrasonicTrigger = millis();
unsigned long ultrasonicTriggerDelay = 100;

volatile bool newDistanceAvailable = false;
volatile double previousDistance_cm = 400;
volatile double previousDistance_inches = 157.4;
volatile unsigned long pulseInTimeBegin;
volatile unsigned long pulseInTimeEnd;


unsigned long previousTimeLEDWarning_Blink = millis();     //LED
unsigned long previousTimeLED_Bink = millis();


bool length_state = true;
bool system_state = true;
bool warning_state = false;
String length;
double distance;
volatile byte channel = 0;

////////////////////////////////////////
void echoPinInterrupt(){
  if (digitalRead(ECHO) == HIGH){
    pulseInTimeBegin = micros();
  }
  else{
    pulseInTimeEnd = micros();
    newDistanceAvailable = true;
  }
}

void triggerUltrasonicSensor(){
  digitalWrite(TRIGGER, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIGGER, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIGGER, LOW);
}

double getDistanceUltrasonic_cm(){
  double durtationMicros = pulseInTimeEnd - pulseInTimeBegin;
  double distance = durtationMicros / 58.0;
  if(distance> 400){
    return previousDistance_cm;
  }
  distance = previousDistance_cm * 0.5 + distance * 0.5;  // (0.9 + 0.1 thì mượt hơn)
  previousDistance_cm = distance;
  return distance;
}

double getDistanceUltrasonic_inches(){
  double durtationMicros = pulseInTimeEnd - pulseInTimeBegin;
  double distance = durtationMicros / 148.0;
  if(distance> 157.4){
    return previousDistance_inches;         
  }
  distance = previousDistance_inches * 0.5 + distance * 0.5;  // (0.9 + 0.1 thì mượt hơn)
  previousDistance_inches = distance;
  return distance;
}

/////////////////////////////////////////

void LCD_Print_length(String length){
  lcd.setCursor(0, 0);
  lcd.print(length);
}
void LCD_Print_distance(double distance){
  lcd.setCursor(0, 1);
  lcd.print(distance);
  lcd.print("                        ");
}
////////////////////////////////////////

void PHOTORESISTOR_LED(double PHOTO){
  analogWrite(LEDArray[0], 255 - PHOTO/4);
  delay(100);
}

void DisplayLumosity(double PHOTO){
  lcd.setCursor(0, 0);
  lcd.print("LUMOSITY                   ");
  lcd.setCursor(0, 1);
  lcd.print(PHOTO);
}
////////////////////////////////////////
void Warning(){
  lcd.setCursor(0, 0);
  lcd.print("Warning!Warning!");
  lcd.setCursor(0, 1);
  lcd.print("Warning!Warning!");
}

void toogleLED_Warning(){
  unsigned long timeNow = millis();
  if(timeNow - previousTimeLEDWarning_Blink >= 300){
  LEDArrayState[1] = !LEDArrayState[1];
  LEDArrayState[2] = !LEDArrayState[2];
  digitalWrite(LEDArray[1], LEDArrayState[1]);
  digitalWrite(LEDArray[2], LEDArrayState[2]);
  previousTimeLEDWarning_Blink = timeNow;
  }
}
//////////////////////////////////////
void blink_LED_Distance(unsigned long timeNow){
  if(!warning_state){
    if(timeNow - previousTimeLED_Bink >= distance*4){
      previousTimeLED_Bink = timeNow;
      for(int i = 1; i < 3; i++){
      LEDArrayState[i] = !LEDArrayState[i];
      digitalWrite(LEDArray[i], LEDArrayState[i]);
      }
    }
  }
}




//////////////////////////////////////////////////////////
byte Switch_channel(byte channel){
  if(channel < 0){       // switch channel
    channel = 2;

  }
  else if(channel > 2){
    channel = 0;
  }
  return channel;
}

byte Switch_Command(){
  if (IrReceiver.decode()){
    IrReceiver.resume();
    byte command = IrReceiver.decodedIRData.command;
    
    switch(command) {
      case IR_BUTTON_FUNC_STOP: {
        if(system_state){
        length_state = !length_state;
        }
        EEPROM.write(EEPROM_LENGTHSTATE_DEFAULT, length_state);
        lcd.clear();
        break;
      }
      case IR_BUTTON_START: {
        if(warning_state){
          warning_state = false;
        }
        else{
          system_state = !system_state;
        }
        break;
      }
      case IR_BUTTON_UP: {
        channel ++;
        lcd.clear();
        channel = Switch_channel(channel);
        break;
      }
        case IR_BUTTON_DOWN: {
          channel --;
          lcd.clear();
          channel = Switch_channel(channel);
        break;
      }
    }
    return channel;
  }
}


void Display_channel(unsigned long timeNow, double PHOTO){
  switch(channel) {
    case 0: {
      if(warning_state){
        Warning();
        toogleLED_Warning();
      }
      else if(system_state){
        if(timeNow - lasttimeUltrasonicTrigger >= ultrasonicTriggerDelay){
          lasttimeUltrasonicTrigger = timeNow;
          triggerUltrasonicSensor();
        }

        if(newDistanceAvailable){
          newDistanceAvailable = false;
          if(length_state){                               
            distance = getDistanceUltrasonic_cm();
            length = "cm                       ";
            if(distance > 50){
              LCD_Print_length(length);
              LCD_Print_distance(distance);
            }
            else{
              warning_state = true;
            }
          }
          else{
            distance = getDistanceUltrasonic_inches();
            length = "inches                  ";
            if(distance > 19.6){
              LCD_Print_length(length);
              LCD_Print_distance(distance);
            }
            else{
              warning_state = true;
            }
          }
        }
      }
      break;
    }
    case 1:{
      if(system_state){
      DisplayLumosity(PHOTO);
      break;
      }
    }
      case 2:{
        lcd.setCursor(0, 0);
        lcd.print("RESET MODE");
        
      break;
    }
  }
}

//////////////////////////////////////////////////////////
void setup() {
  Serial.begin(9600);



  IrReceiver.begin(IR_RECEIVE);                    // IR REMOTE

  lcd.begin(16,2);                             //LCD

  pinMode(ECHO, INPUT);                           //PINMODE ULTRASONIC
  pinMode(TRIGGER, OUTPUT);
  attachInterrupt(digitalPinToInterrupt(ECHO), echoPinInterrupt, CHANGE);

  for(int i = 0; i < LED_ARRAY_SIZE; i++){
  pinMode(LEDArray[i], OUTPUT);
  }
  
  pinMode(BUTTON, INPUT);
  length_state = EEPROM.read(EEPROM_LENGTHSTATE_DEFAULT);
}


void loop() {  
  double PHOTO = analogRead(PHOTORESISTOR);
  unsigned long timeNow = millis();
  PHOTORESISTOR_LED(PHOTO);
  Switch_Command();
  Display_channel(timeNow, PHOTO);
  blink_LED_Distance(timeNow);

}
