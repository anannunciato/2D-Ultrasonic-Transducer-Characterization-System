// ============================================================================
// ARDUINO MEGA 1 - IHM (LCD SHIELD ENCAIXADO NATIVAMENTE)
// ============================================================================

#include <LiquidCrystal.h>

#define PASSOS_POR_MM 800.0   
#define LIMITE_MAX 100.0      

// Mapeamento padrão do LCD Keypad Shield sobre o Arduino
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);
const int pinoBotoes = A0; // Leitura nativa do teclado no pino A0

int digitosX[6] = {0, 0, 0, 0, 0, 0}; 
int digitosZ[6] = {0, 0, 0, 0, 0, 0}; 
int cursorLocal = 0;   
bool editandoX = true; 
bool modoRemoto = false;

unsigned long ultimaLeituraBotao = 0;
const int intervaloDebounce = 200; 

String comandoAcumulado = "";

int lerBotao(int valor) {
  if (valor < 60)  return 0; // RIGHT
  if (valor < 200) return 1; // UP
  if (valor < 400) return 2; // DOWN
  if (valor < 600) return 3; // LEFT
  if (valor < 850) return 4; // SELECT
  return -1;
}

float converterParaFloat(int d[]) {
  return (d[0] * 100.0) + (d[1] * 10.0) + d[2] + (d[3] * 0.1) + (d[4] * 0.01) + (d[5] * 0.001);
}

void imprimirLinha(int d[]) {
  lcd.print(d[0]); lcd.print(d[1]); lcd.print(d[2]);
  lcd.print(".");                   
  lcd.print(d[3]); lcd.print(d[4]); lcd.print(d[5]);
  lcd.print("mm"); 
}

void atualizarPainel() {
  lcd.setCursor(0, 0);
  lcd.print(editandoX ? ">X:" : " X:");
  imprimirLinha(digitosX);
  
  lcd.setCursor(0, 1);
  lcd.print(!editandoX ? ">Z:" : " Z:");
  imprimirLinha(digitosZ);
  
  int colFinal = 3 + cursorLocal; 
  if (cursorLocal > 2) colFinal++; 
  lcd.setCursor(colFinal, editandoX ? 0 : 1);
}

void movimentarEmTempoReal() {
  float valX = converterParaFloat(digitosX);
  float valZ = converterParaFloat(digitosZ);
  
  if (valX <= LIMITE_MAX) {
    Serial1.print("MX:");
    Serial1.println(valX * PASSOS_POR_MM);
  }
  if (valZ <= LIMITE_MAX) {
    Serial1.print("MZ:");
    Serial1.println(valZ * PASSOS_POR_MM);
  }
}

void enviarDadosSincronizacao() {
  float mmX = converterParaFloat(digitosX);
  float mmZ = converterParaFloat(digitosZ);
  
  long passosX = mmX * PASSOS_POR_MM;
  long passosZ = mmZ * PASSOS_POR_MM;

  // Transmite o comando de sincronização para o Mega 2 repassar via USB ao LabVIEW
  Serial1.print("SYNC:"); 
  Serial1.print(passosX);
  Serial1.print(","); 
  Serial1.print(passosZ);
  Serial1.println(";"); 

  lcd.setCursor(13, 0); 
  lcd.print("OK!");
  delay(300);
  atualizarPainel(); 
}

void processarBotao(int b) {
  int* d = editandoX ? digitosX : digitosZ;
  switch(b) {
    case 0: // RIGHT
      if (cursorLocal < 5) cursorLocal++; 
      else if (editandoX) { editandoX = false; cursorLocal = 0; }
      break;
    case 3: // LEFT
      if (cursorLocal > 0) cursorLocal--; 
      else if (!editandoX) { editandoX = true; cursorLocal = 5; }
      break;
    case 1: // UP
      d[cursorLocal] = (d[cursorLocal] + 1) % 10;
      movimentarEmTempoReal();
      break;
    case 2: // DOWN
      d[cursorLocal] = (d[cursorLocal] - 1 + 10) % 10;
      movimentarEmTempoReal();
      break;
    case 4: // SELECT
      enviarDadosSincronizacao();
      break;
  }
}

void setup() {
  Serial.begin(9600);
  Serial1.begin(9600); // Envia comandos pelo pino 18 (TX1) do Mega 1

  lcd.begin(16, 2);
  lcd.clear();
  lcd.cursor(); 
  lcd.blink();  
  atualizarPainel(); 
}

void loop() {
  // Recebe notificação se o LabVIEW assumiu o MODO REMOTO
  while (Serial1.available() > 0) {
    char c = Serial1.read();
    if (c == '\n') {
      if (comandoAcumulado.startsWith("REMOTO")) {
        modoRemoto = true;
        lcd.noCursor();
        lcd.noBlink();
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("MODO REMOTO");
        lcd.setCursor(0, 1);
        lcd.print("LABVIEW ATIVO");
      }
      comandoAcumulado = "";
    } else if (c != '\r') {
      comandoAcumulado += c;
    }
  }

  // Leitura contínua dos botões da IHM
  if (!modoRemoto) {
    if (millis() - ultimaLeituraBotao > intervaloDebounce) {
      int leitura = analogRead(pinoBotoes);
      int botao = lerBotao(leitura);
      
      if (botao != -1) {
        processarBotao(botao);
        atualizarPainel();
        ultimaLeituraBotao = millis();
      }
    }
  }
}