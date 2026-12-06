// Libraries

#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_SSD1306.h>
#include <MFRC522.h>
#include <SD.h>
#include <Adafruit_BMP280.h>
#include <Wire.h>

// Pins
#define GREEN_LED 25
#define RED_LED 26
#define BUZZER 27
#define BUTTON_Call 13
#define BUTTON_Con 14
#define POT 35
#define FAN 21

#define SCL 32 // i2c communication BMP280
#define SDA 33

#define MOSI 23    // shared spi pins  // mosi or/and D1
#define MISO 19
#define SCK 18  // D0

#define RESET_MFRC522 5
#define RESET_OLED 22
#define IRQ 0 // inturupt pin for MRC522

#define CS_MFRC552 15 // device select
#define CS_OLED 16
#define CS_SD_CARD 17

#define DC_OLED 4
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// object creation
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &SPI, DC_OLED, RESET_OLED, CS_OLED); // lab 8
Adafruit_BMP280 BMP;

WebServer server(80); // lab 7

// Global variables
const char* ssid = "PBL_WiFi"; // lab7
const char* password = "password"; //lab7
uint8_t recordbyte = 0; //byte recording states
unsigned long currentTime = 0;
unsigned long buzzerStartTime = 0; //buzzer start time
const unsigned long buzzerDuration = 500; //duration for buzzer
bool buzzerOn = false; //buzzer on or off status, make an ISR

const int PWM_FREQ = 20000;     // PWM frequency (Hz)
const int PWM_RES = 11;         // 8 bits: duty 0 – 2047

const unsigned long DEBOUNCE_TIME = 50; //lab10
volatile bool helpbuttonflag = false; //lab10
volatile unsigned long lastInterrupthelp = 0; //lab10

String authorizedUIDs[] = {"D0 14 AF 5F"}; //lab9
int numAuthorized = 1; //lab9
MFRC522 rfid(CS_MFRC552, RESET_MFRC522); //lab9

String lastUID = ""; //lab9
unsigned long lastScanTime = 0; //lab9 for debouncing purposes

const unsigned int SAMPLE_PERIOD = 2000; // length between samples lab 11-12
const int NUM_SAMPLES = 10; //lab 11
float samples[NUM_SAMPLES];  //lab11
int sampleIndex = 0;
int sampleCount = 0; //lab12
unsigned long lastSampleTime = 0;
int POT_TEMP_SET =0;

unsigned long oledrefreshtime = 0;



// Functions

    //Bitwise Manipulation

void setBit0(){ //set bit 0 to 1
    recordbyte |= 0b00000001;
}

void setBit1(){ //set bit 1 to 1
    recordbyte |= 0b00000010;
}

void setBit2(){ //set bit 2 to 1
    recordbyte|= 0b00000100;
}

void clearBit0(){ //clear bit 0
    recordbyte &= ~(1 << 0);
}

void clearBit1(){
    recordbyte &= ~(1 << 1); //clear bit 1
}

void clearBit2(){
    recordbyte &= ~(1 << 2); //clear bit 2
}

// Room Occupation & Authorization

void authorizedEntry(){ //lab 9-10
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(RED_LED, LOW);
    digitalWrite (BUZZER, LOW);
    buzzerOn = false;
    setBit0();

    currentTime = millis();//track time somehow

    File dataFile = SD.open("/report.csv", FILE_APPEND);

    if (dataFile){
        dataFile.print("Check-in: "); //lab5
        dataFile.println(millis()); //lab5
        dataFile.close(); //lab5
    }
}

void unauthorizedEntry(){ //lab 9-10
    digitalWrite (RED_LED, HIGH);
    digitalWrite(BUZZER, HIGH);

    buzzerStartTime = millis(); //lab10 (to be used in loop)
    buzzerOn = true; //lab10 (to be used in loop)

}

void emptyRoom(){ //used when authorizedEntry is not being used
    digitalWrite (GREEN_LED, LOW);
    digitalWrite (RED_LED, LOW);
    clearBit0(); //clear bit 0

    // Room Occupation & Authorization

    File dataFile = SD.open("/report.csv", FILE_APPEND); //lab5

    if (dataFile)
    {
        dataFile.print("Check-out: "); //lab5
        dataFile.println(millis()); //lab5
        dataFile.close(); //lab5
    }
}

String getUID() //lab9 turn the scanned UID into a string that can be used
{
    String uid = "";

    for (byte i = 0; i < rfid.uid.size; i++) //for loop to parse through the UID
    {
        if (rfid.uid.uidByte[i] < 0x10) //one hexadecimal
        {
            uid = uid + "0"; //
        }

        uid = uid + String(rfid.uid.uidByte[i], HEX);

        if (i < rfid.uid.size - 1)
        {
            uid = uid + " ";
        }
    }

    uid.toUpperCase();
    return uid;
}

bool isAuthorized(String uid) //lab9
{
    for (int i = 0; i < numAuthorized; i++)
    {
        if (uid == authorizedUIDs[i])
        {
            return true;
        }
    }

    return false;
}

void onCardScanned(String uid) //lab9 connects UID reading and authorization
{
    // Ignore repeated scans within 2 seconds
    if (uid == lastUID && millis() - lastScanTime < 2000)
    {
        Serial.println("Repeat ignored");
        return;
    }

    lastUID = uid;
    lastScanTime = millis();

    Serial.print("Card UID: ");
    Serial.println(uid);

    if (isAuthorized(uid) == true)
    {
        if(recordbyte & 0b000001)
        {
            emptyRoom();
        }
        else{
            authorizedEntry();
        }
    }
    else {
        unauthorizedEntry();
    }
}


    //bmp280 readings
    void takeSamples() { //11
    if (millis() - lastSampleTime >= SAMPLE_PERIOD) { //12
        lastSampleTime = millis();
        samples[sampleIndex] = BMP.readTemperature();          // store the reading
        sampleIndex = (sampleIndex + 1) % NUM_SAMPLES;         // wrap around after 10
        if (sampleCount < NUM_SAMPLES) sampleCount++;          // count up to 10
    }
}

    float getAverage(){ //function from lab 11
        float sum = 0; // the total starts at 0
        for (int i = 0; i < sampleCount; i++){
            sum += samples[i]; // add element i to the total
        }
        return sum / sampleCount;
    }

    // oled display from lab 6
    void oledshow(){
        float average = getAverage();
        display.clearDisplay();
        display.setCursor(0,0);
        display.print("current temp : ");
        display.println(average);
        display.print("set temp : ");
        display.println(POT_TEMP_SET);
        display.print("status bit : ");
        display.println(recordbyte);
        if(recordbyte & (1 << 0)){ //checks if bit 1 is high
            display.print("room occupied");
        }
        else{
            display.println("room unoccupied");
        }
        display.display();
    }

    //read pot (ADC) lab12
    int pot_temp_threshold(){

        float pot_value = analogRead(POT);
        POT_TEMP_SET = map(pot_value, 0, 4096, 18, 28); //lab 11 dont know if its going to work
        return POT_TEMP_SET;
    }

    float fanPWM(){ //lab 12ish
        int temp = pot_temp_threshold();
        float avg = getAverage();
        int duty = ((avg - temp)/ 5 * 2047);
        return duty;
    }

    void IRAM_ATTR helpbutton_ISR(){ //lab 10
    if (millis() - lastInterrupthelp > 200){
        lastInterrupthelp = millis();
        helpbuttonflag = true;
    }
}


    void handleRoot() { //lab 7

        JsonDocument doc; //lab11
        doc["room_occupied"] = (recordbyte & (1 << 0));
        doc["recordbyte"] = recordbyte;
        doc["average_temperature"] = getAverage();
        doc["fan_level"] = PWM_RES;

        String json;
        serializeJson(doc, json);
        server.send(200, "application/json", json); //lab7
    }


void setup() {
    //initialize serial monitor for testing
    Serial.begin(115200);

    //initialize WiFi/server functionality
    WiFi.softAP(ssid,password); //lab 7
    Serial.print("IP Address = ");
    Serial.println(WiFi.softAPIP());

    server.on("/data", handleRoot); //lab 7
    server.begin(); //lab 7

    //set pinmode outputs
    pinMode(GREEN_LED, OUTPUT);
    pinMode(BUZZER, OUTPUT);
    pinMode(RED_LED, OUTPUT);
    pinMode(BUTTON_Call, INPUT_PULLDOWN);
    pinMode(BUTTON_Con, INPUT_PULLDOWN);
    pinMode(POT, INPUT);

    //set spi device selection outputs & initialization
    pinMode(CS_MFRC552, OUTPUT);
    pinMode(CS_OLED, OUTPUT);
    pinMode(CS_SD_CARD, OUTPUT);

    digitalWrite(CS_MFRC552, HIGH);
    digitalWrite(CS_OLED, HIGH);
    digitalWrite(CS_SD_CARD, HIGH);

    //spi initialization lab 9
    SPI.begin(SCK, MISO, MOSI);

    //oled initialization lab 6
    display.begin(SSD1306_SWITCHCAPVCC);
    display.setTextSize(1); 
    display.setTextColor(SSD1306_WHITE);

    //initialize SD reader lab 5
    if (!SD.begin(CS_SD_CARD)) { //lab5 check if sd initialization worked
        Serial.println("SD Card initialization failed");
    }
    else { //otherwise (if the sd initialized)
        Serial.println("SD Card initialized");
    }

    //wire initialization lab 6-7
    Wire.begin(SDA, SCL);
    
    //initialize bmp lab 6-7
    if (!BMP.begin(0x76)){
        Serial.println("BMP280 initialization failed");
    }
    else {
        Serial.println("BMP280 initialized");
    }

    rfid.PCD_Init(); //lab9
    delay(10); //lab9
    rfid.PCD_DumpVersionToSerial(); //lab9

    ledcAttach(FAN, PWM_FREQ, PWM_RES);   // pin, frequency, resolution lab12

    attachInterrupt(digitalPinToInterrupt(BUTTON_Call), helpbutton_ISR, FALLING); //lab 10
}

void loop() {
    // Card detection lab 9
    if (rfid.PICC_IsNewCardPresent() == true && rfid.PICC_ReadCardSerial() == true) {//lab 9
        String uid = getUID(); //lab 9
        onCardScanned(uid); //lab 9
        rfid.PICC_HaltA(); //lab 9
        rfid.PCD_StopCrypto1(); //lab 9
    }


    //buzzer timer lab 9
    if (buzzerOn == true && millis() - buzzerStartTime >= buzzerDuration) {
        digitalWrite(BUZZER, LOW);
        digitalWrite(RED_LED, LOW);
        buzzerOn = false;
    }

    server.handleClient(); //lab 7

    if(getAverage() >= pot_temp_threshold()){
        ledcWrite(FAN, fanPWM()); //lab 12
        setBit1();
    }
    else{
        clearBit1();
    }

  if (helpbuttonflag == true){ //lab 10
    helpbuttonflag = false;
    setBit2();
    digitalWrite(BUZZER,HIGH);

  }
  if (digitalRead(BUTTON_Con) == HIGH){ //lab 10
    clearBit2();
    digitalWrite(BUZZER, LOW);
  }

if (millis() - oledrefreshtime >= 500){ //lab 10
    oledrefreshtime = millis();
    oledshow(); //lab 6

}
 takeSamples();
 Serial.print("Status: ");
 Serial.println(recordbyte);
}
