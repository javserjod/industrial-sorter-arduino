// Librerías importadas
#include <Wire.h>        // Envío y recepción de información SDA y SCL
#include <LiquidCrystal_I2C.h>   // Manejo pantalla LCD
#include <DHT.h>         // Manejo sensor DHT22
#include <Servo.h>       // Manejo servomotor
#include <RTClib.h>      // Manejo RTC DS1307

// Constantes para conexión de pines y componentes
#define TRIG 3
#define ECHO 2
#define DHT_PIN 4
#define DHTTYPE DHT22
#define SERVO_PIN 9    // Debe ser PWM
#define BUZZER_PIN 13
#define LED_OK 11
#define LED_ERROR 12

// Parámetros sensor
const float ALTURA_SENSOR = 100.0;     // Altura del sensor a la cinta (cm)
const float UMBRAL_DETECCION = 95;     // Si se mide >, se considera cinta vacía. Considerar error de medición
const float UMBRAL_ALTURA = 30.0;      // Altura del paquete bajo, sin considerar cinta

// Parámetros del servomotor
const float ANG_ASC = 45.0;          // Ángulo servo para clase Ascensor
const float ANG_ESC = 135.0;         // Ángulo servo para clase Escalera
const float ANG_NEUTRAL = 90.0;      // Ángulo inicial y de parada de emergencia

// Parámetros de seguridad
const float TEMP_MAX = 45.0;      // Temperatura a partir de la que se activa alarma
const float HUM_MAX = 75.0;       // Humedad superior, si > se activa alarma
const float HUM_MIN = 20.0;       // Humedad inferior, si < se activa alarma

// Instanciar objetos
LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHT_PIN, DHTTYPE);
Servo clasificador;
RTC_DS1307 rtc;

// Variables de estado y control
int contadorPiezas = 0;         // Recuento de cajas detectadas
bool piezaEnTransito = false;   // Si caja en cinta y detectada
String tipoAnterior = "";       // Memoria de la última posición del servo


void setup() {
  // Iniciar comunicación serie
  Serial.begin(9600);
  
  // Configuración de pines
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_OK, OUTPUT);
  pinMode(LED_ERROR, OUTPUT);

  // Inicio/reinicio -> Led verde ON
  digitalWrite(LED_OK, HIGH);    

  // Inicialización de componentes
  dht.begin();
  clasificador.attach(SERVO_PIN);
  rtc.begin();

  // HMI del LCD inicial
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("SISTEMA ACME S.A.");
  lcd.setCursor(0, 1);
  lcd.print("INICIALIZADO");

  // Posición inicial neutral
  clasificador.write(ANG_NEUTRAL); 
  delay(1500);
  
  // Cabecera del Log de datos
  Serial.println("HH:MM:SS,Número,Altura_cm,Tipo,Temp_C,Hum_%");

  //lcd.clear();
}

void loop() {
  // Captura de condiciones ambientales
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  controlSeguridad(t, h);
  
  // Medir distancia con sensor ultrasónico
  float d_leida = medirDistancia();

  if (d_leida >= UMBRAL_DETECCION) {
    piezaEnTransito = false;
    // El servo mantiene la posición
  }
  else if (d_leida < UMBRAL_DETECCION && !piezaEnTransito) {
    // Cálculo altura real de la caja
    float alturaPieza = ALTURA_SENSOR - d_leida;

    // Medida incoherente, salir de la actual iteración
    if (alturaPieza < 0 || alturaPieza > ALTURA_SENSOR) return;
  
    // Si se llega hasta aquí, la caja es real
    piezaEnTransito = true;  // Bloqueo para no contar la misma caja varias veces
    contadorPiezas++;

    // Clasificación por niveles de altura
    String tipoActual = (alturaPieza >= UMBRAL_ALTURA) ? "Ascensor" : "Escalera";

    // Control del Actuador (Estado de memoria)
    if (tipoActual != tipoAnterior) {
      if (tipoActual == "Ascensor") {
        clasificador.write(ANG_ASC);  // Girar a vía A -> Ascensor
      } else {
        clasificador.write(ANG_ESC); // Girar a vía B -> Escalera
      }
      tipoAnterior = tipoActual;    // Guardar estado en memoria
      delay(500);                // Tiempo para completar movimiento
    }

    // Generación del LOG Serial (CSV)
    DateTime ahora = rtc.now();
    if(ahora.hour() < 10) Serial.print('0');
    Serial.print(ahora.hour()); Serial.print(":");
    if(ahora.minute() < 10) Serial.print('0');
    Serial.print(ahora.minute()); Serial.print(":");
    if(ahora.second() < 10) Serial.print('0');
    Serial.print(ahora.second()); Serial.print(",");
    Serial.print(contadorPiezas); Serial.print(",");
    Serial.print(alturaPieza);    Serial.print(",");
    Serial.print(tipoActual);     Serial.print(",");
    Serial.print(t);              Serial.print(",");
    Serial.println(h);

    // Actualización de HMI Local
    actualizarPantalla(contadorPiezas, tipoActual, t, h);
  }
  delay(100); // Estabilidad del bucle
}


// Funciones

float medirDistancia() {
  // El sensor a un inicio debe estar en reposo 
  digitalWrite(TRIG, 0);
  delayMicroseconds(2);

  // Envio de la onda ultrasonica
  digitalWrite(TRIG, 1);
  delayMicroseconds(10);  
  digitalWrite(TRIG, 0);

  // Leer el tiempo que el pin ECHO permanece en alto
  long tiempo = pulseIn(ECHO, 1);

  // Calcular la distancia V = D / T
  // D = V * T / 2    // SE DIVIDE ENTRE 2 POR EL TIEMPO DE IDA Y VUELTA
  // V sonido = 340 m/s = 0.0340 cm / us en el vacío
  // V aumenta con la temperatura -> Consultar DHT22

  float velocidadSonido = (331.4 + 0.61*dht.readTemperature()) * 0.0001;
  float distancia = (tiempo * velocidadSonido) / 2;
  
  return distancia;
}


void actualizarPantalla(int total, String via, float temp, float hum) {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("C:"); lcd.print(total);      // Contador de cajas
  lcd.print(" Via:"); lcd.print(via.substring(0, 4));   // Clase detectada

  lcd.setCursor(0, 1);
  lcd.print("T:"); lcd.print(temp, 1); lcd.print("C ");  // Temperatura
  lcd.print("H:"); lcd.print(hum, 1); lcd.print("% ");  // Humedad relativa
}



void controlSeguridad(float temp, float hum) {

  // Alerta por error de medición del sensor DHT22
  if (isnan(temp) || isnan(hum)) {
    paradaEmergencia("ERROR SENSOR");
  }

  // Alerta por temperatura
  if (temp > TEMP_MAX) {
    paradaEmergencia("EXCESO CALOR");
  }

  // Alerta por humedad
  if (hum > HUM_MAX || hum < HUM_MIN) {
    paradaEmergencia("HUMEDAD CRITICA");
  }
}


void paradaEmergencia(String motivo) {
  digitalWrite(LED_OK, LOW);    // Apagar led verde
  clasificador.write(ANG_NEUTRAL); // Posición neutral de seguridad

// Obtener hora del error
  DateTime ahora = rtc.now();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("STOP SEGURIDAD");
  lcd.setCursor(0, 1);
  lcd.print(motivo);

  // LOG de emergencia con Timestamp
  Serial.print("!!! EMERGENCIA [");
  if(ahora.hour() < 10) Serial.print('0'); Serial.print(ahora.hour()); Serial.print(":");
  if(ahora.minute() < 10) Serial.print('0'); Serial.print(ahora.minute()); Serial.print(":");
  if(ahora.second() < 10) Serial.print('0'); Serial.print(ahora.second());
  Serial.print("]: ");
  Serial.print(motivo);
  Serial.println(" !!!");

  // Alerta sonora intermitente infinita + parpadeo led rojo
  while(true) {
    tone(BUZZER_PIN, 1000); // Tono de 1kHz
    digitalWrite(LED_ERROR, HIGH); // Encender led rojo

    delay(500);
    noTone(BUZZER_PIN);
    digitalWrite(LED_ERROR, LOW); // Apagar led rojo

    delay(500);
  }
}