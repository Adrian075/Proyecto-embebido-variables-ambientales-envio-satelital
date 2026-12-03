// Código de adquisición de datos y envío satelital 
// ESP32 <> Notecard + BME280 + Starnote (Modo Satelital)
// La plantilla ya fue configurada con el código de MODO WIFI

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BME280.h>

#define NOTECARD_SERIAL 115200
#define SERIAL_IDE 115200

// Pines UART2
#define ESP_RX_PIN 16
#define ESP_TX_PIN 17

// BME280
#define SDA 21
#define SCL 22
#define LED_CALIBRACION 2 // led indicativo de calibracion de la altitud
#define LED_SATELITE 4 // led para indicar conexión satelital

Adafruit_BME280 bme;
float PRESION_NIVEL_MAR = 0.0;

HardwareSerial NoteSerial(2);

// Temporizadores
unsigned long ultimoCiclo = 0;
const unsigned long intervaloCiclo = 30000; // 30 segundos

// Timeouts
const unsigned long timeoutRespuesta = 3000;  // 3s por comando
const unsigned long timeoutGPS = 12000; // 12 segundos para GPS

// Variable para estado de conexion NTN
bool conectadoSatelite = false;

// Funcion para leer una línea completa desde NoteSerial hasta '\n' o timeout --------------------------------------------------------------------------------------------------------------------------------
String leerLinea(unsigned long timeout) {
  String linea = "";
  unsigned long inicio = millis();
  while (millis() - inicio < timeout) {
    while (NoteSerial.available()) {
      char c = (char)NoteSerial.read();
      if (c == '\r') continue;  //  Ignora retorno de carro 
      if (c == '\n') {   // Salto de linea
        linea.trim();  // Limpia espacios en blanco
        return linea;
      } else {
        linea += c;  // Agrega el caracter al string 
      }
    }
    delay(1);
  }
    linea.trim();  // Devuelve lo que se haya leido
  return linea;
}

// Funcion para enviar comando y devuelver la respuesta completa (o "" si timeout) ---------------------------------------------------------------------------------------------------------------------------
String enviarCmd_obtenerResp(const char* cmd, unsigned long timeout) {
  
  while (NoteSerial.available()) NoteSerial.read();  // Vacia buffer previo

  NoteSerial.print(cmd);  // Envia comando a la Notecard
  NoteSerial.print("\r\n");  // Esto es necsario en el protocolo de la Notecard

  String resp = leerLinea(timeout);  // Espera respuesta
  return resp;  // Devuelve lo que recibio
}

// Función para extraer valor especifico de JSON -------------------------------------------------------------------------------------------------------------------------------------------------------------
String extraerValorJson(const String &json, const String &buscando) {

  // busca valores numericos (sin comillas): por ejemplo "lat":valor
  String patron = "\"" + buscando + "\":";
  int indice = json.indexOf(patron);  // Busca el patron en el JSON

  if (indice >= 0) {
    int inicio = indice + patron.length();  // Posicion donde empieza el valor
    int fin = inicio;

    // Avanza hasta encontrar el final del número [coma (,) o llave de cierre (})]
    while (fin < json.length() && json.charAt(fin) != ',' && json.charAt(fin) != '}') {
    fin++;
    }

    if (fin > inicio) { 
      return json.substring(inicio, fin);  // Extrae el valor
    }
    return "";  // Si no encuentra deja en blanco
  }
  return "";
}

// Función para calibrar la presión de referencia del BME280 -------------------------------------------------------------------------------------------------------------------------------------------------
void tomarPresionReferencia() {
  float sumaPresion = 0.0;
  
  Serial.println("=== CALIBRANDO ALTÍMETRO BME280 ===");
  Serial.println("Coloca el sensor en el suelo sin moverlo");
  Serial.println("Midiendo presión durante 20 segundos...");
  Serial.println();
  
  for (int i = 1; i <= 20; i++) {
    float presion = bme.readPressure() / 100.0F;
    sumaPresion += presion;
    
    Serial.print("  Muestra ");
    Serial.print(i);
    Serial.print("/20: ");
    Serial.print(presion);
    Serial.println(" hPa");
    
    delay(1000);
  }
  
  PRESION_NIVEL_MAR = sumaPresion / 20.0;
  
  // Parpadeo por 5 segundos al terminar la calibración
  unsigned long inicio = millis();
  while (millis() - inicio < 5000) {
    digitalWrite(LED_CALIBRACION, HIGH);
    delay(500);
    digitalWrite(LED_CALIBRACION, LOW);
    delay(500);
  }
  
  Serial.println();
  Serial.print("Presión de referencia: ");
  Serial.print(PRESION_NIVEL_MAR);
  Serial.println(" hPa");
  Serial.println("(Altitud marcará aprox 0 metros en el suelo)");
  Serial.println();
}

// Configuracion Notecard+StarNote (SATELITAL) ---------------------------------------------------------------------------------------------------------------------------------------------------------------
void configurarSatelite() {
  Serial.println("Configurando modo satelital...");
  
  // 1. Transporte satelital
  const char* cmd = "{\"req\":\"card.transport\",\"method\":\"ntn\"}";
  String r = enviarCmd_obtenerResp(cmd, timeoutRespuesta);
  Serial.print("> Enviado: ");
  Serial.println(cmd);

  if (r.length()) { 
    Serial.print("< Resp: "); 
    Serial.println(r); 
  } else {
    Serial.println("< TIMEOUT transport");
    }
  
  // 2. Configurar GPS
  const char* cmd2 = "{\"req\":\"card.location.mode\",\"mode\":\"continuous\"}";
  String r2 = enviarCmd_obtenerResp(cmd2, timeoutRespuesta);
  Serial.print("> Enviado: ");
  Serial.println(cmd2);
  if (r2.length()) { 
    Serial.print("< Resp GPS: "); 
    Serial.println(r2); 
  } else {
    Serial.println("< TIMEOUT configurando GPS");
  }
  delay(200);
}

// Crear y enviar nota por satélite --------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void crea_enviaNota(float lat, float lon, float alt, float temp, float hum, float pres) {
  // 1. Montar el body JSON
  String body = "{\"lat\":" + String(lat, 6) + ",\"lon\":" + String(lon, 6) + ",\"alt\":" + String(alt, 2) + ",\"temp\":" + String(temp, 2) + ",\"hum\":" + String(hum, 2) + ",\"pres\":" + String(pres, 2) + "}";
  
  // 2. Agregar la nota note.add a la plantilla (archivo pru.qo) 
  String cmd = "{\"req\":\"note.add\",\"file\":\"pru.qo\",\"format\":\"compact\",\"body\":" + body + "}";
  
  String r = enviarCmd_obtenerResp(cmd.c_str(), timeoutRespuesta);
  
  Serial.print("> Enviado note.add: ");
  Serial.println(cmd);
  
  if (r.length()) { 
    Serial.print("< note.add Resp: "); 
    Serial.println(r); 
  } else {
    Serial.println("< TIMEOUT note.add");
  }

  // 3. Mandar out para enviar el body pendiente
  String r2 = enviarCmd_obtenerResp("{\"req\":\"hub.sync\",\"out\":true}", 15000);
  Serial.print("> Enviando por satelite");

  if (r2.length()) { 
    Serial.print("< out Resp: "); 
    Serial.println(r2); 
  } else {
    Serial.println("< TIMEOUT out");
  }
  String estado = enviarCmd_obtenerResp("{\"req\":\"hub.sync.status\"}", timeoutRespuesta);
  Serial.println("=== ESTADO DE SINCRONIZACIÓN ===");
  Serial.println(estado);
}

// Verificar estado de la conexión satelital -----------------------------------------------------------------------------------------------------------------------------------------------------------------
bool verificarConexionSatelital() {
  String r = enviarCmd_obtenerResp("{\"req\":\"ntn.status\"}", timeoutRespuesta);
  
  if (r.length() == 0) {
    Serial.println("Sin respuesta de ntn.status");
    return false;
  }
  
  // Buscar estados de conexión válidos directamente
  if (r.indexOf("{ntn-connected}") > 0) {
    Serial.print("Conectado a satélite: ");
    Serial.println(r);
    return true;
  }

  else if (r.indexOf("{ntn-idle}") > 0) {
    Serial.print("Listo para conexion satelital: ");
    Serial.println(r);
    return false;
  }

  else if (r.indexOf("{ntn-connect-failure}") > 0) {
    Serial.print("Fallo la conexion satelital: ");
    Serial.println(r);
    // Reintentar la conexion 
    Serial.print("> Reintentando la conexion satelital...");
    enviarCmd_obtenerResp("{\"req\":\"hub.sync\",\"out\":true}", 15000);
    return false;
  }
  else if (r.indexOf("{ntn-connecting}") > 0) {
    Serial.print("Conectando...: ");
    Serial.println(r);
    return false;
  }
  else if (r.indexOf("no NTN module is connected") > 0 || r.indexOf("{no-ntn-module}") > 0) {
  Serial.println("Starnote NO detectado!!!");
  Serial.print("Respuesta: ");
  Serial.println(r);
  return false;
  }
  return false;
}

// --------------------------------------------------------------------------------------------------------------------------------------------------------------
void setup() {
  Serial.begin(SERIAL_IDE);
  while (!Serial); // Espera a que abra el monitor serial

  Serial.println("Iniciando ESP32 <-> Notecard + StarNote + BME280");
  
  // Configurar LEDs y asegurar que empiezan apagados
  pinMode(LED_CALIBRACION, OUTPUT);
  digitalWrite(LED_CALIBRACION, LOW); 
  pinMode(LED_SATELITE, OUTPUT);
  digitalWrite(LED_SATELITE, LOW);

  // Iniciar BME280
  Wire.begin(SDA, SCL);
  bme.begin(0x76);
  Serial.println("BME280 iniciado correctamente");

  // Calibrar presión de referencia para altitud relativa
  tomarPresionReferencia();

  // Iniciar Uart Notecard
  NoteSerial.begin(NOTECARD_SERIAL, SERIAL_8N1, ESP_RX_PIN, ESP_TX_PIN);
  delay(200);

  // Inicializaciones del Notecard + StarNote
  configurarSatelite();
  Serial.println(">>> FORZANDO SINCRONIZACIÓN INICIAL...");
  String r = enviarCmd_obtenerResp("{\"req\":\"hub.sync\",\"out\":true}", 30000);
  Serial.print("Sync inicial: ");
  Serial.println(r);
  delay(2000);
}

// --------------------------------------------------------------------------------------------------------------------------------------------------------------
void loop() {
  // Si aún no estamos conectados, verificar estado
  if (!conectadoSatelite) {
    Serial.print("Verificando conexión satelital... ");
    
    if (verificarConexionSatelital()) {
      conectadoSatelite = true;

      // parpadeo del led satelital por 5 segundos
      unsigned long inicio = millis();
      while (millis() - inicio < 5000) {
        digitalWrite(LED_SATELITE, HIGH);
        delay(500);
        digitalWrite(LED_SATELITE, LOW);
        delay(500);
      }

      Serial.println();
      Serial.println("==================================================");
      Serial.println("CONEXIÓN SATELITAL ESTABLECIDA");
      Serial.println("Comenzando envío de datos...");
      Serial.println("==================================================");
      Serial.println();
      ultimoCiclo = millis(); // Resetear temporizador
    } else {
      Serial.println("Reintentando en 10 segundos...");
      delay(10000);
    }
    return; // Salir del loop hasta tener conexión
  }
  
  // Una vez conectado
  
  // Ejecutar ciclo cada 30s
  if (millis() - ultimoCiclo >= intervaloCiclo) {
    ultimoCiclo = millis();

    Serial.println("===--- Ciclo satelital ---===");
    Serial.print("Ciclo #");
    Serial.println((millis() / intervaloCiclo));

    // 1. Obtener ubicación GPS
    String respLocation = enviarCmd_obtenerResp("{\"req\":\"card.location\"}", timeoutGPS);
    
    float lat = 0.0, lon = 0.0;
    
    if (respLocation.length()) {
      lat = extraerValorJson(respLocation, "lat").toFloat();
      lon = extraerValorJson(respLocation, "lon").toFloat();
      
      Serial.print("< Resp card.location: ");
      Serial.println(respLocation);
    } else {
      Serial.println("< TIMEOUT card.location");
    }

    // 2. Leer BME280 (temperatura, humedad, presión y altitud calibrada)
    float temp = bme.readTemperature();
    float hum = bme.readHumidity();
    float pres = bme.readPressure() / 100.0F;  // hPa
    float alt = bme.readAltitude(PRESION_NIVEL_MAR);  // Altitud relativa calibrada

    // Validar lecturas
    if (isnan(temp)) {
      Serial.println("BME280 Temp lectura NAN");
      temp = 0.0;
    }
    if (isnan(hum)) {
      Serial.println("BME280 Hum lectura NAN");
      hum = 0.0;
    }
    if (isnan(pres)) {
      Serial.println("BME280 Pres lectura NAN");
      pres = 0.0;
    }
    if (isnan(alt)) {
      Serial.println("BME280 Alt lectura NAN");
      alt = 0.0;
    }

    if (alt < 0) alt = 0;

    // Mostrar valores
    Serial.print("-> lat: "); Serial.println(lat, 6);
    Serial.print("-> lon: "); Serial.println(lon, 6);
    Serial.print("-> alt (BME280): "); Serial.println(alt, 2);
    Serial.print("-> temp: "); Serial.println(temp, 2);
    Serial.print("-> hum: "); Serial.println(hum, 2);
    Serial.print("-> pres: "); Serial.println(pres, 2);

    // 3. Enviar por satélite
    crea_enviaNota(lat, lon, alt, temp, hum, pres);
    
    Serial.println("===--- Ciclo finalizado ---===\n");
  }
}
