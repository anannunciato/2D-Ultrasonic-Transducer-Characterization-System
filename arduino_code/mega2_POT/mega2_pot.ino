// ============================================================================
// ARDUINO MEGA 2 - CAIXA DE POTÊNCIA (AJUSTE DE TRANSMISSÃO E TIMING USB)
// ============================================================================

#include <AccelStepper.h>

const int pinoTrigger = 50; 
const int pinoFimDeCursoX = 48; 
const int pinoFimDeCursoZ = 49; 

AccelStepper stepperX(1, 2, 5); 
AccelStepper stepperZ(1, 4, 7); 
const int enPin = 8; 

bool sistemaIniciouPulsos = false; 
bool modoRemoto = false;
bool aguardandoParadaParaPulso = false;

unsigned long ultimoPulsoMovimento = 0;
const int intervaloPulsoMovimento = 10; // 100 Hz

String comandoLabVIEW = "";
String comandoIHM = "";

void dispararPulso() {
  digitalWrite(pinoTrigger, HIGH);
  delayMicroseconds(50); 
  digitalWrite(pinoTrigger, LOW);
}

void processarComandoLabVIEW(String comando) {
  if (!modoRemoto) {
    modoRemoto = true;
    sistemaIniciouPulsos = false; 
    Serial1.println("REMOTO"); 
  }

  int pinoDoisPontos = comando.indexOf(':');
  int pinoVirgula = comando.indexOf(',');
  
  if (pinoDoisPontos != -1 && pinoVirgula != -1) {
    long alvoX = comando.substring(pinoDoisPontos + 1, pinoVirgula).toInt();
    long alvoZ = comando.substring(pinoVirgula + 1).toInt();
    
    stepperX.moveTo(alvoX);
    stepperZ.moveTo(alvoZ);
    
    aguardandoParadaParaPulso = true; 
  }
}

void processarComandoIHM(String comando) {
  comando.trim();
  
  if (comando.startsWith("MX:")) {
    long passosX = comando.substring(3).toFloat();
    stepperX.moveTo(passosX);
    sistemaIniciouPulsos = true;
  }
  else if (comando.startsWith("MZ:")) {
    long passosZ = comando.substring(3).toFloat();
    stepperZ.moveTo(passosZ);
    sistemaIniciouPulsos = true;
  }
  else if (comando.startsWith("SYNC:")) {
    int virgula = comando.indexOf(',');
    int pontoVirgula = comando.indexOf(';');
    
    if (virgula != -1 && pontoVirgula != -1) {
      long passosX = comando.substring(5, virgula).toInt();
      long passosZ = comando.substring(virgula + 1, pontoVirgula).toInt();

      // Limpa qualquer resíduo anterior do buffer de saída
      Serial.flush();

      // Envia a string limpa nos moldes que o Scan From String aguarda:
      Serial.print("POSX:"); 
      Serial.print(passosX);
      Serial.print(";POSZ:"); 
      Serial.print(passosZ);
      Serial.println(";"); 

      stepperX.moveTo(passosX);
      stepperZ.moveTo(passosZ);

      sistemaIniciouPulsos = true;
    }
  }
}

void verificarFinsDeCurso() {
  if (digitalRead(pinoFimDeCursoX) == LOW) {
    if (stepperX.isRunning()) {
      stepperX.stop(); 
      stepperX.setCurrentPosition(stepperX.currentPosition()); 
    }
  }

  if (digitalRead(pinoFimDeCursoZ) == LOW) {
    if (stepperZ.isRunning()) {
      stepperZ.stop(); 
      stepperZ.setCurrentPosition(stepperZ.currentPosition()); 
    }
  }
}

void setup() {
  Serial.begin(9600);   
  Serial1.begin(9600);  
  
  pinMode(pinoTrigger, OUTPUT);
  digitalWrite(pinoTrigger, LOW); 

  pinMode(enPin, OUTPUT);
  digitalWrite(enPin, LOW); 

  pinMode(pinoFimDeCursoX, INPUT_PULLUP);
  pinMode(pinoFimDeCursoZ, INPUT_PULLUP);

  stepperX.setMaxSpeed(600.0);       
  stepperX.setAcceleration(400.0);  
  stepperZ.setMaxSpeed(600.0);     
  stepperZ.setAcceleration(400.0); 
}

void loop() {
  // 1. Recebe do LabVIEW
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n') { 
      if (comandoLabVIEW.startsWith("GOTO:")) {
        processarComandoLabVIEW(comandoLabVIEW);
      }
      comandoLabVIEW = ""; 
    } else if (c != '\r') {
      comandoLabVIEW += c; 
    }
  }

  // 2. Recebe da IHM (Cabo Manga)
  while (Serial1.available() > 0) {
    char c = Serial1.read();
    if (c == '\n') { 
      processarComandoIHM(comandoIHM);
      comandoIHM = ""; 
    } else if (c != '\r') {
      comandoIHM += c; 
    }
  }

  // 3. Fins de curso
  verificarFinsDeCurso();

  // 4. Motores
  stepperX.run();
  stepperZ.run();

  // 5. Autônomo
  if (modoRemoto && aguardandoParadaParaPulso) {
    if ((stepperX.distanceToGo() == 0) && (stepperZ.distanceToGo() == 0)) {
      dispararPulso();
      aguardandoParadaParaPulso = false;
    }
  }

  // 6. Manual
  if (!modoRemoto && sistemaIniciouPulsos) {
    if (millis() - ultimoPulsoMovimento >= intervaloPulsoMovimento) {
      dispararPulso();
      ultimoPulsoMovimento = millis(); 
    }
  }
}