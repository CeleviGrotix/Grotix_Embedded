#include <AM2302-Sensor.h>

// --- PINES ---
constexpr unsigned int PIN_DHT = 14;      
const int PIN_SUELO = 34;                 
const int PIN_LUZ = 33;                   
const int PIN_ACTUADOR = 26;              

AM2302::AM2302_Sensor am2302{PIN_DHT};

unsigned long ultimaLecturaSensores = 0;
const unsigned long INTERVALO_SENSORES = 5000;

String comandoBuffer = "";

void setup() {
  Serial.begin(115200);
  
  // Configuración de pines
  pinMode(PIN_ACTUADOR, OUTPUT);
  // Inicializamos en HIGH porque tu relay es "Active-Low" (apagado al inicio)
  digitalWrite(PIN_ACTUADOR, HIGH); 
  
  pinMode(PIN_SUELO, INPUT);
  pinMode(PIN_LUZ, INPUT);
  analogSetPinAttenuation(PIN_SUELO, ADC_11db);
  analogSetPinAttenuation(PIN_LUZ, ADC_11db);
  
  if (am2302.begin()) {
    delay(2000);
  }
}

void loop() {
  unsigned long ahora = millis();

  // Control de comandos vía Serial
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n') {
      comandoBuffer.trim();
      if (comandoBuffer == "PUMP:1") {
        digitalWrite(PIN_ACTUADOR, LOW); // ENCENDIDO
      } else if (comandoBuffer == "PUMP:0") {
        digitalWrite(PIN_ACTUADOR, HIGH); // APAGADO
      }
      comandoBuffer = "";
    } else {
      comandoBuffer += c;
    }
  }

  // Lectura periódica de sensores
  if (ahora - ultimaLecturaSensores >= INTERVALO_SENSORES) {
    ultimaLecturaSensores = ahora;
    
    // DHT22
    auto dhtStatus = am2302.read();
    float tempAire = 0.0, humAire = 0.0;
    if (dhtStatus == 0) {
      tempAire = am2302.get_Temperature();
      humAire  = am2302.get_Humidity();
    }
    
    // Suelo:
    int sueloCrudo = analogRead(PIN_SUELO);
    int porcentajeSuelo = constrain(map(sueloCrudo, 2640, 1050, 0, 100), 0, 100);
    
    // Luz
    int luzCruda = analogRead(PIN_LUZ);
    int porcentajeLuz = constrain(map(luzCruda, 0, 3700, 0, 100), 0, 100);

    Serial.printf("{\"temp\":%.2f,\"humAir\":%.2f,\"humSoil\":%d,\"light\":%d}\n",
                  tempAire, humAire, porcentajeSuelo, porcentajeLuz);
  }
}