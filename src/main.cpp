// Libraries

#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_SSD1306.h>
#include <MFRC522.h>
#include <SD.h> 
#include <Adafruit_BMP280.h>


// pins
<<<<<<< HEAD
#define GREEN_LED //??
#define RED_LED //??
#define BUZZER //??
#define BUTTON //??
#define POT //??
=======
#define GREEN_LED 25
#define RED_LED 26
#define BUZZER 27
#define BUTTON_Call 13
#define BUTTON_Con 12
#define POT 2
#define FAN 21
>>>>>>> 7ad02771508ce4b7f4fb84b5c4e154c851b0003e

#define SCL 32 // i2c communication MPE280
#define SDA 33

#define MOSI 23    // shared spi pins  // mosi or/and D1
#define MISO 19
#define SCK 18  // D0

#define RESET_MFRC522 5 
#define RESET_OLED 22 
#define IRQ 0 // inturupt pin for MRC522

<<<<<<< HEAD
#define CS_MFRC552 21 // device select
=======
#define CS_MFRC552 15 // device select
>>>>>>> 7ad02771508ce4b7f4fb84b5c4e154c851b0003e
#define CS_OLED 16
#define CS_SD_CARD 17

#define DC_OLED 4
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// object creation
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &SPI, DC_OLED, RESET_OLED, CS_OLED); // lab 8

WebServer server(80); // lab 7

// Global variables

const char* ssid = ""; // lab7
const char* password = "password";
uint8_t recordbyte = 0; //byte recording states
unsigned long currentTime = 0;
unsigned long buzzerStartTime = 0; //buzzer start time
const unsigned long buzzerDuration = 3000; //duration for buzzer
bool buzzerOn = false; //buzzer on or off status, make an ISR
<<<<<<< HEAD

unsigned long lastChangeA = 0; //lab 10
const unsigned long DEBOUNCE_TIME = 50; //lab10
volatile bool buttonBFlag = false; //lab10
volatile unsigned long lastInterruptB = 0; //lab10

String authorizedUIDs[] = {"D0 14 AF 5F"}; //lab9
int numAuthorized = 1; //lab9
MFRC522 rfid(CS_MFRC552, RESET); //lab9

String lastUID = ""; //lab9
unsigned long lastScanTime = 0; //lab9 for debouncing purposes
=======
const int NUM_SAMPLES = 10; //number of samples to save
int samples[NUM_SAMPLES];
time = millis() *1000;
>>>>>>> 7ad02771508ce4b7f4fb84b5c4e154c851b0003e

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

<<<<<<< HEAD
// Room Occupation & Authorization

void authorizedEntry(){ 
	digitalWrite(GREEN_LED, HIGH);
	digitalWrite(RED_LED, LOW);
	digitalWrite (BUZZER, LOW);
	buzzerOn = false;
	setBit0();

	currentTime = millis();//track time somehow

	File dataFile = SD.open("/report.txt", FILE_APPEND);

	if (dataFile){
		dataFile.print("Check-in: "); //lab5
		dataFile.println(millis()); //lab5
		dataFile.close(); //lab5
	}
}

void unauthorizedEntry(){
	digitalWrite (GREEN_LED, LOW);
	digitalWrite (RED_LED, HIGH);
	digitalWrite(BUZZER, HIGH);

	buzzerStartTime = millis(); //lab10 (to be used in loop)
	buzzerOn = true; //lab10 (to be used in loop)

}

void emptyRoom(){ //used when authorizedEntry is not being used
	digitalWrite (GREEN_LED, LOW);
	digitalWrite (RED_LED, LOW);

	clearBit0(); //clear bit 0
=======
	
	

	// Room Occupation & Authorization
>>>>>>> 7ad02771508ce4b7f4fb84b5c4e154c851b0003e
	
	File dataFile = SD.open("/report.txt", FILE_APPEND); //lab5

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
        authorizedEntry(); //function from earlier
    }
    else
    {
        unauthorizedEntry(); //function from earlier
    }
}






	//bmp280 readings
	void takeSamples(){ //function from lab 11 
  for (int i = 0; i < NUM_SAMPLES; i++){
    samples[i] = BMP.readTemperature();
    delay(2000);
  }
	}

	float getAverage(){ //function from lab 11
  long sum = 0;                        // the total starts at 0
  for (int i = 0; i < NUM_SAMPLES; i++){
    sum = sum + samples[i];          // add element i to the total
  }
  return (float)sum / NUM_SAMPLES;    // (float) keeps the decimals
	}

	// oled display from lab 6
	oledshow(){
	float average = getAverage();
	Display.clear();
	display.setCursor(0,0);
	Display.print("current temp : ");
	Display.print(average);
	if(byte &= ~(1 << 1)){ //checks if bit 1 is high
	Display.print("room occupied");
	}
	else{
	Display.print("room unoccupied");
	}
	Display.Display
	}

	//read pot (ADC) lab12
	potfunction(){
	 float average = getAverage();
	 int POT_TEP_SET = map(POT, 0, 4096, 18, 28); //lab 11 dont know if its going to work
	 ledcWrite(Fan, duty); 
	 if(<= ){

	 }

	}



void setup() {
	//initialize serial monitor for testing
	Serial.begin(115200);

	//initialize WiFi functionality
	WiFi.softAP(ssid,password);
	Serial.print("IP Address = ");
	Serial.println(WiFi.softAPIP());

    server.begin();
	Serial.println("web server started");

	//set pinmode outputs
	pinMode(GREEN_LED, OUTPUT); 
	pinMode(BUZZER, OUTPUT); 
	pinMode(RED_LED, OUTPUT);
	pinmode(BUTTON, INPUT_PULLDOWN);
	pinMode(POT, INPUT);

	//set spi device selection outputs & initialization
	pinMode(CS_MFRC552, OUTPUT);
	pinMode(CS_OLED, OUTPUT);
	pinMode(CS_SD_CARD, OUTPUT);

	digitalWrite(CS_MFRC552, HIGH);
	digitalWrite(CS_OLED, HIGH);
	digitalWrite(CS_SD_CARD, HIGH);

	SPI.begin(SCK, MISO, MOSI); //lab9

	//initialize SD reader	

	if (!SD.begin(CS_SD_CARD)) { //lab5 check if sd initialization worked
    	Serial.println("SD Card initialization failed");
	}
	else { //otherwise (if the sd initialized)
		Serial.println("SD Card initialized");
	}


	rfid.PCD_Init(); //lab9
	delay(10); //lab9
	rfid.PCD_DumpVersionToSerial(); //lab9
}

void loop() {
	// Card detection LAB9
	if (rfid.PICC_IsNewCardPresent() == true && rfid.PICC_ReadCardSerial() == true) {//lab9
		String uid = getUID(); //lab9
		onCardScanned(uid); //lab9
		rfid.PICC_HaltA(); //lab9
		rfid.PCD_StopCrypto1(); //lab9
	}

<<<<<<< HEAD
	//buzzer timer
	if (buzzerOn == true && millis() - buzzerStartTime >= buzzerDuration) {
		digitalWrite(BUZZER, LOW);
		buzzerOn = false;
	}
}

=======
 Serial.println(byte)
}
>>>>>>> 7ad02771508ce4b7f4fb84b5c4e154c851b0003e
