#include <DFRobotDFPlayerMini.h>
#include <HardwareSerial.h>

// PINOUT
#define HANDSET_SENSOR_PIN 2   
#define DF_BUSY_PIN        5   
#define DF_RX_PIN          44  
#define DF_TX_PIN          43  
#define DIAL_PULSE_PIN     3 
#define DIAL_READY_PIN     4 

// USTAWIENIA SYSTEMOWE
#define MAX_TRACKS 999
const unsigned long LONG_PRESS_TIME = 1000;
const unsigned long DEBOUNCE_DELAY = 50;
const unsigned long DIAL_TIMEOUT = 10000; 

// OBIEKTY 
HardwareSerial dfSerial(1);
DFRobotDFPlayerMini dfPlayer;

// SHUFFLE
uint16_t totalTracks = 0;
bool playedTracks[MAX_TRACKS + 1];
uint16_t playedCount = 0;
uint16_t currentTrack = 0;
bool isPaused = false;

// SŁUCHAWKA
bool isHandsetLifted = false;
unsigned long pressStartTime = 0;
bool lastBusyState = HIGH;

// TARCZA NUMERYCZNA
int pulseCount = 0;
bool isDialing = false;
int lastPulseState = HIGH;
unsigned long lastChangeTime = 0;
unsigned long nsaReturnTime = 0;

const int DIAL_DEBOUNCE = 10; 
const int END_OF_CYCLE_DELAY = 100;
const int NSA_GRACE_PERIOD = 60;
const int SAFETY_TIMEOUT = 2000; 

// LOGIKA WPISYWANIA NUMERU
String enteredDigits = "";
unsigned long lastDigitTime = 0;

// RESETOWANIE KOLEJKI
void resetShuffle() {
  Serial.println("Resetowanie kolejki");
  for (int i = 1; i <= MAX_TRACKS; i++) {
    playedTracks[i] = false;
  }
  playedCount = 0;
}

// LOSOWANIE UTWORU
uint16_t getRandomUnplayed() {
  if (totalTracks == 0) return 0;
  if (playedCount >= totalTracks) resetShuffle();

  uint16_t track;
  do {
    track = random(1, totalTracks + 1);
  } while (playedTracks[track]);

  playedTracks[track] = true;
  playedCount++;
  return track;
}

// ODTWARZANIE
void playNextRandom() {
  currentTrack = getRandomUnplayed();
  if (currentTrack == 0) return;
  dfPlayer.play(currentTrack);
  Serial.print("Losowe odtwarzanie: ");
  Serial.println(currentTrack);
  isPaused = false;
}

void playSpecificTrack(uint16_t trackNum) {
  if (trackNum < 1 || trackNum > totalTracks) {
    Serial.print("Numer poza zakresem (1-");
    Serial.print(totalTracks);
    Serial.println("). Losowanie utworu");
    playNextRandom();
    return;
  }

  currentTrack = trackNum;
  if (!playedTracks[trackNum]) {
    playedTracks[trackNum] = true;
    playedCount++;
  }

  dfPlayer.play(currentTrack);
  Serial.print("Odtwarzanie wybranego numeru: ");
  Serial.println(currentTrack);
  isPaused = false;
}

void resumePlayback() {
  if (currentTrack == 0) {
    playNextRandom();
    return;
  }
  Serial.print("Wznowienie: ");
  Serial.println(currentTrack);
  dfPlayer.start();
  isPaused = false;
}

void pausePlayback() {
  Serial.println("Pauza");
  dfPlayer.pause();
  isPaused = true;
}

// OBSŁUGA PINU BUSY
void handleBusyState() {
  bool busyState = digitalRead(DF_BUSY_PIN);
  if (lastBusyState == LOW && busyState == HIGH) {
    Serial.println("Utwór zakończony");
    if (!isPaused) playNextRandom();
  }
  lastBusyState = busyState;
}

// OBSŁUGA SŁUCHAWKI
void handleHandset() {
  static bool lastReading = LOW;
  static unsigned long lastDebounceTime = 0;

  bool reading = digitalRead(HANDSET_SENSOR_PIN);

  if (reading != lastReading) lastDebounceTime = millis();

  if ((millis() - lastDebounceTime) > DEBOUNCE_DELAY) {
    // Słuchawka odłożona (HIGH)
    if (reading == HIGH && !isHandsetLifted) {
      isHandsetLifted = true;
      pressStartTime = millis();
      pausePlayback();
    }

    // Słuchawka podniesiona (LOW)
    if (reading == LOW && isHandsetLifted) {
      isHandsetLifted = false;
      unsigned long pressDuration = millis() - pressStartTime;

      if (pressDuration < LONG_PRESS_TIME) {
        if (enteredDigits.length() > 0) {
          Serial.print("Zatwierdzono numer: ");
          Serial.println(enteredDigits);
          playSpecificTrack(enteredDigits.toInt());
          enteredDigits = ""; 
        } else {
          Serial.println("Następny (krótkie kliknięcie)");
          playNextRandom();
        }
      } else {
        Serial.println("Podniesiono słuchawkę");
        resumePlayback();
      }
    }
  }
  lastReading = reading;
}

// OBSŁUGA TARCZY NUMERYCZNEJ
void handleDialing() {
  int pulseState = digitalRead(DIAL_PULSE_PIN);
  int readyState = digitalRead(DIAL_READY_PIN);
  unsigned long now = millis();

  // Resetowanie wpisywania po czasie bezczynności
  if (enteredDigits.length() > 0 && (now - lastDigitTime > DIAL_TIMEOUT)) {
    Serial.println("Przekroczono czas oczekiwania - reset wpisanych cyfr.");
    enteredDigits = "";
  }

  // Wykrycie startu ruchu tarczy
  if (readyState == LOW && !isDialing) {
    delay(10);
    if (digitalRead(DIAL_READY_PIN) == LOW) {
      isDialing = true;
      pulseCount = 0;
      lastChangeTime = now;
      lastPulseState = digitalRead(DIAL_PULSE_PIN);
    }
  }

  // Zliczanie impulsów w trakcie ruchu
  if (isDialing) {
    if (pulseState != lastPulseState && (now - lastChangeTime > DIAL_DEBOUNCE)) {
      if (pulseState == LOW) {
        pulseCount++;
      }
      lastPulseState = pulseState;
      lastChangeTime = now;
    }
  }

  // Wykrycie zakończenia obrotu tarczy
  if (isDialing) {
    bool nsaReturned = (readyState == HIGH);
    bool forcedTimeout = (now - lastChangeTime > SAFETY_TIMEOUT);

    if (nsaReturned && nsaReturnTime == 0) {
      nsaReturnTime = now;
    } else if (!nsaReturned) {
      nsaReturnTime = 0;
    }

    bool nsaDelayPassed = (nsaReturned && nsaReturnTime > 0 && (now - nsaReturnTime > NSA_GRACE_PERIOD));
    bool activityStopped = (now - lastChangeTime > END_OF_CYCLE_DELAY);

    if ((nsaDelayPassed && activityStopped) || forcedTimeout) {
      if (pulseCount > 0) {
        int digit = (pulseCount == 10) ? 0 : pulseCount;
        Serial.print("Wykryto cyfrę: ");
        Serial.println(digit);

        enteredDigits += String(digit);
        lastDigitTime = millis(); 

        if (enteredDigits.length() == 3) {
          Serial.print("Wprowadzono pełny numer: ");
          Serial.println(enteredDigits);
          playSpecificTrack(enteredDigits.toInt());
          enteredDigits = ""; 
        }
      }

      isDialing = false;
      pulseCount = 0;
      nsaReturnTime = 0; 
      lastPulseState = digitalRead(DIAL_PULSE_PIN);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n System Retro Telefonu");

  pinMode(HANDSET_SENSOR_PIN, INPUT_PULLUP);
  pinMode(DF_BUSY_PIN, INPUT);
  pinMode(DIAL_PULSE_PIN, INPUT_PULLUP);
  pinMode(DIAL_READY_PIN, INPUT_PULLUP);

  dfSerial.begin(9600, SERIAL_8N1, DF_RX_PIN, DF_TX_PIN);
  delay(1000);

  if (!dfPlayer.begin(dfSerial)) {
    Serial.println("BŁĄD DFPlayer");
    while (true);
  }

  Serial.println("DFPlayer gotowy");
  
  totalTracks = dfPlayer.readFileCounts();
  if (totalTracks <= 0 || totalTracks > MAX_TRACKS) {
    Serial.println("Nie odczytano liczby plików. Ustawienie domyślne = 100.");
    totalTracks = 100;
  }
  
  Serial.print("Liczba utworów na karcie: ");
  Serial.println(totalTracks);

  dfPlayer.volume(19);
  randomSeed(millis());

  resetShuffle();
  playNextRandom();
}

void loop() {
  handleBusyState();
  handleHandset();
  handleDialing();
}