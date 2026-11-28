#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 10, 11, 12, 13);

const int pinVRy = A0;
const int pinVRx = A1;
const int pinSW  = 2;
const int pinBuzzer = 3;

byte heart[8] = {
  0b00000, 0b01010, 0b11111, 0b11111,
  0b11111, 0b01110, 0b00100, 0b00000
};

byte smiley[8] = {
  0b00000, 0b00000, 0b01010, 0b00000,
  0b00000, 0b10001, 0b01110, 0b00000
};

// Carattere custom 2: nota musicale
byte noteChar[8] = {
  0b00100, 0b00110, 0b00101, 0b00100,
  0b01100, 0b11100, 0b01000, 0b00000
};

const int COLS = 16;
const int HIT_COL = 1; // colonna di battuta

// Griglia delle note: [riga 0..1][colonna 0..15], 0 = vuota, >0 = frequenza nota
int noteGrid[2][COLS];
int freqGrid[2][COLS];

// Pattern melodico (frequenze in Hz, 0 = pausa)
const int MELODIA[] = {
  523, 0, 659, 0, 784, 0, 659, 523,
  587, 0, 698, 0, 880, 0, 784, 659,
  523, 659, 784, 1046, 0, 784, 659, 0
};
const int NUM_NOTE = sizeof(MELODIA) / sizeof(MELODIA[0]);
int indiceMelodia = 0;

int punti = 0;
int combo = 0;
int vite = 3;
bool gameOver = false;

unsigned long ultimoTick = 0;
unsigned long intervalloTick = 260;
unsigned long ultimoInput = 0;

void suonoHit(int freq) {
  if (freq > 0) {
    tone(pinBuzzer, freq, 110);
  } else {
    tone(pinBuzzer, 660, 80);
  }
}

void suonoMiss() {
  tone(pinBuzzer, 180, 180);
}

void suonoGameOver() {
  tone(pinBuzzer, 440, 140);
  delay(150);
  tone(pinBuzzer, 330, 140);
  delay(150);
  tone(pinBuzzer, 220, 280);
  delay(290);
  noTone(pinBuzzer);
}

void disegnaHUD() {
  // Colonne 12..15 dedicate a vite e punteggio senza clear totale
  lcd.setCursor(12, 0);
  lcd.print("P:");
  if (punti < 10) lcd.print(" ");
  lcd.print(punti);

  lcd.setCursor(12, 1);
  lcd.print("V:");
  lcd.print(vite);
  lcd.print(" ");
}

void disegnaGriglia() {
  for (int r = 0; r < 2; r++) {
    for (int c = 0; c < 12; c++) { // colonne 0..11 per le note, 12..15 per HUD
      lcd.setCursor(c, r);
      if (noteGrid[r][c] == 1) {
        lcd.write(byte(2)); // nota
      } else if (c == HIT_COL) {
        lcd.print(">"); // zona di battuta
      } else {
        lcd.print(" ");
      }
    }
  }
  disegnaHUD();
}

void resetGioco() {
  punti = 0;
  combo = 0;
  vite = 3;
  indiceMelodia = 0;
  intervalloTick = 260;
  gameOver = false;
  noTone(pinBuzzer);

  for (int r = 0; r < 2; r++) {
    for (int c = 0; c < COLS; c++) {
      noteGrid[r][c] = 0;
      freqGrid[r][c] = 0;
    }
  }

  lcd.clear();
  disegnaGriglia();
}

void attivaGameOver() {
  gameOver = true;
  lcd.clear();
  lcd.setCursor(3, 0);
  lcd.print("GAME OVER!");
  lcd.setCursor(1, 1);
  lcd.print("Punti:");
  lcd.print(punti);
  lcd.print(" [Premi]");
  suonoGameOver();
}

void tentaColpo(int rigaScelta) {
  // Controlla la zona di battuta (colonna 1) o appena prima/dopo (colonne 0, 1, 2)
  int colTrovata = -1;
  for (int c = HIT_COL + 1; c >= HIT_COL - 1; c--) {
    if (c >= 0 && c < 12 && noteGrid[rigaScelta][c] == 1) {
      colTrovata = c;
      break;
    }
  }

  if (colTrovata != -1) {
    int freq = freqGrid[rigaScelta][colTrovata];
    noteGrid[rigaScelta][colTrovata] = 0;
    freqGrid[rigaScelta][colTrovata] = 0;

    combo++;
    punti += 1 + (combo / 5);
    if (intervalloTick > 130) {
      intervalloTick -= 3;
    }

    suonoHit(freq);
    disegnaGriglia();
  } else {
    // Colpito a vuoto nella riga scelta: penalità leggera se c'era una nota sull'altra riga
    combo = 0;
    suonoMiss();
  }
}

void setup() {
  pinMode(pinSW, INPUT_PULLUP);
  pinMode(pinBuzzer, OUTPUT);
  randomSeed(analogRead(A2));

  lcd.begin(16, 2);
  lcd.createChar(0, smiley);
  lcd.createChar(1, heart);
  lcd.createChar(2, noteChar);

  resetGioco();
}

void loop() {
  if (gameOver) {
    if (digitalRead(pinSW) == LOW) {
      delay(200);
      resetGioco();
    }
    return;
  }

  int valY = analogRead(pinVRy);

  // Lettura su/giù con antirimbalzo per evitare doppi colpi accidentali
  if (millis() - ultimoInput > 150) {
    if (valY < 200) {
      ultimoInput = millis();
      tentaColpo(0); // corsia in alto
    } else if (valY > 820) {
      ultimoInput = millis();
      tentaColpo(1); // corsia in basso
    }
  }

  // Avanzamento ritmico delle note
  if (millis() - ultimoTick >= intervalloTick) {
    ultimoTick = millis();

    // Controlla se una nota ha superato la zona di battuta senza essere colpita
    for (int r = 0; r < 2; r++) {
      if (noteGrid[r][0] == 1) {
        noteGrid[r][0] = 0;
        freqGrid[r][0] = 0;
        vite--;
        combo = 0;
        suonoMiss();

        if (vite <= 0) {
          attivaGameOver();
          return;
        }
      }
    }

    // Sposta tutte le note verso sinistra di 1 colonna
    for (int r = 0; r < 2; r++) {
      for (int c = 0; c < 11; c++) {
        noteGrid[r][c] = noteGrid[r][c + 1];
        freqGrid[r][c] = freqGrid[r][c + 1];
      }
      noteGrid[r][11] = 0;
      freqGrid[r][11] = 0;
    }

    // Inserisce nuova nota dalla melodia a intervalli regolari
    int freqNuova = MELODIA[indiceMelodia];
    indiceMelodia = (indiceMelodia + 1) % NUM_NOTE;

    if (freqNuova > 0) {
      int rigaNuova = random(0, 2);
      noteGrid[rigaNuova][11] = 1;
      freqGrid[rigaNuova][11] = freqNuova;
    }

    disegnaGriglia();
  }
}