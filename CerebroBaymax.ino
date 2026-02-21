//Universidad del Valle de Guatemala
//BE30323
// -----Proyecto-Baymax-----
// -----Versión 1.0- Prototipo y prueba de concepto-----
// -----Creador: Victor Soto 23497 -----

// -----Librerias Necesarias-----
#include <DFRobotDFPlayerMini.h>
#include <SoftwareSerial.h>
#include <Wire.h>
// ------------------------------

// ----- DFPlayer -----
SoftwareSerial softSerial(10, 11);//TX y RX
DFRobotDFPlayerMini reproductor;
// ----------------------


// -----Configuración I2C-----
#define LM75_ADDRESS 0x48
// ----------------------

// -----Variables-----
float temperature = 0.0;
// ----------------------

//-----Pines de componentes----
const int LEDrojo=2 ;
const int LEDamarillo=3 ;
const int LEDverde=4 ;
const int BotonI=7;
// ----------------------

//------Máquina de estados-----
enum Estado {Reposo,Midiendo,OK,ALERTA, ERROR_I2C};
Estado estado = Reposo;

unsigned long t0 = 0;//Variable para llevar un correcto manejo de tiempo
// ----------------------

//------Funciones extra para simplificar código----
void LEDS(bool r,bool a, bool v){
  digitalWrite(LEDrojo,r);
  digitalWrite(LEDamarillo,a);
  digitalWrite(LEDverde,v);
  //Asi ya no se usan más líneas de código y solo se manda:
  //LEDS(0,1,0) Para poder encender solo la LED amarilla 
}


void setup() {
  Serial.begin(9600);
  softSerial.begin(9600);

  if (!reproductor.begin(softSerial)) {
    Serial.println("Error DFPlayer");
    while (true);
  }
  //Esta parte es para verificar que el DFPlayer mini esté funcionando, si en dado caso no funciona muestra que hay un error.
  reproductor.volume(25);
  Serial.println("DFPlayer listo");

  Wire.begin();
  Serial.println("Escaneando I2C...");
  
  //Configuración de Pines
  //Entradas
  pinMode(BotonI, INPUT_PULLUP);
  //Salida
  pinMode(LEDrojo,OUTPUT);
  pinMode(LEDamarillo,OUTPUT);
  pinMode(LEDverde,OUTPUT);

  LEDS(0,0,0);
  Serial.println("Baymax V 1.0 listo, FMS Listo, I2C Listo");
  reproductor.play(1);
}

void loop(){

  static bool botonPrev=HIGH;
  bool botonNow = digitalRead(BotonI);

  bool presionado = (botonPrev == HIGH && botonNow == LOW);
  botonPrev = botonNow;

  switch(estado) {
    case Reposo:
    LEDS(0,0,0);
    if(presionado){
      Serial.println("Iniciando chequeo...");
      estado = Midiendo;//Cambio de estado
      reproductor.play(2);//Reproducir audio de cuales son las instrucciones
      t0 = millis();//Empieza a correr el tiempo
    }
    break;

    case Midiendo:
    LEDS(0,1,0);
    if (millis() - t0 >= 1500) {
    Wire.beginTransmission(LM75_ADDRESS);
    Wire.write(0x00); //Tomar temperatura
    Wire.endTransmission();

    Wire.requestFrom(LM75_ADDRESS, 2);

    if (Wire.available() == 2) {
      byte msb = Wire.read();
      byte lsb = Wire.read();

      temperature = ((msb << 8 | lsb) >> 5) * 0.125;
    
      Serial.print("Temperatura: ");
      Serial.print(temperature);
      Serial.println(" °C");
    }
      if (temperature>= 25.0){
        estado = ALERTA;
      }
      else{
        estado = OK;
      }
      t0 = millis();
    }
  break;
  case OK:
      LEDS(0,0,1);
      if (millis() - t0 >= 3000){
        Serial.println("Todo OK");
        estado=Reposo;
      }
  break;
    case ALERTA:
      LEDS(1,0,0);
      if (millis() - t0 >= 3000){
        Serial.println("Baymax te recomienda tener cuidado");
        estado =Reposo;
      }
  break;
  }
}