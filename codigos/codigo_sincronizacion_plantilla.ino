// Codigo de Sincronizacion de plantilla con notehub (MODO WIFI)
// ESP32 <> Notecard

#include <Arduino.h>

#define NOTECARD_SERIAL 115200
#define SERIAL_IDE 115200

// Pines UART2
#define ESP_RX_PIN 16
#define ESP_TX_PIN 17

HardwareSerial NoteSerial(2);

// Timeouts
const unsigned long timeoutRespuesta = 3000; // 3s por comando

// Variable para controlar que la configuración se haga una sola vez
bool configurado = false;

// Parametros WiFi
const char* WIFI_SSID = "sasha_lulu";
const char* WIFI_PASSWORD = "Antonella0530";

// Producto en Notehub
const char* PRODUCT_UID = "co.edu.unicesar.aestebanballesteros:valle_aya";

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
  
  // 1. busca valores string (con comillas): para "ssid":"valor"
  String patron1 = "\"" + buscando + "\":\"";
  int indice = json.indexOf(patron1);  // Busca el patron en el JSON

  if (indice >= 0) {
    int inicio = indice + patron1.length();  // Posicion donde empieza el valor
    int fin = json.indexOf('"', inicio);  // Busca la siguiente comilla (donde termina)

    if (fin > inicio) {// Si encuentra la comilla cierra
      return json.substring(inicio, fin);  // Extrae lo que hay entre las comillas
    }
    return "";  // Si no encuentra deja en blanco
  }

   // 2. busca valores numericos (sin comillas): por ejemplo "lat":valor
  String patron2 = "\"" + buscando + "\":";
  indice = json.indexOf(patron2);  // Busca el patron en el JSON

  if (indice >= 0) {
    int inicio = indice + patron2.length();  // Posicion donde empieza el valor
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

// Configuracion Notecard ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void configNotecard() {
  Serial.println(">>> Configurando Notecard...");

  // 1. Poner transport por defecto: method = "-" (para wifi)
    {
    const char* cmd = "{\"req\":\"card.transport\",\"method\":\"-\"}";
    String r = enviarCmd_obtenerResp(cmd, timeoutRespuesta);
    Serial.print("> Enviado: ");
    Serial.println(cmd);
    if (r.length()) { 
      Serial.print("< Resp: "); 
      Serial.println(r); 
    } else {
      Serial.println("< TIMEOUT transport");
    }
  }
  delay(200);

  // 2. Configurar wifi
  {
    String cmd = "{\"req\":\"card.wifi\",\"ssid\":\"" + String(WIFI_SSID) + "\",\"password\":\"" + String(WIFI_PASSWORD) + "\"}";
    String r = enviarCmd_obtenerResp(cmd.c_str(), timeoutRespuesta);
    Serial.print("> Enviado: ");
    Serial.println(cmd);
    if (r.length()) { 
      Serial.print("< Resp: "); 
      Serial.println(r); 
    } else {
      Serial.println("< TIMEOUT card.wifi");
    }
  }
  delay(500);

  // 3. Configurar hub
  {
    String cmd = "{\"req\":\"hub.set\",\"product\":\"" + String(PRODUCT_UID) + "\",\"mode\":\"minimum\"}";
    String r = enviarCmd_obtenerResp(cmd.c_str(), timeoutRespuesta);
    Serial.print("> Enviado: ");
    Serial.println(cmd);
    if (r.length()) { 
      Serial.print("< Resp: "); 
      Serial.println(r); 
    } else {
      Serial.println("< TIMEOUT product");
    }
  }
  delay(200);

  Serial.println(">>> Configuración WiFi finalizada.");
}

//  Asegurar plantilla Borrar y crear plantilla --------------------------------------------------------------------------------------------------------------------------------------------------------------
void asegurarPlantilla() {
  Serial.println("Borrando plantilla pru.qo (si existe)...");
  String r = enviarCmd_obtenerResp("{\"req\":\"note.template\",\"file\":\"pru.qo\",\"delete\":true}", 2000);
  Serial.print("< Resp delete: "); 
  Serial.println(r);
  delay(200);

  Serial.println("Creando plantilla pru.qo nueva");
  // Tipos: 18.1 = float de 8 bytes para doble precision , 14.1 = float de 4 bytes comun
  String r2 = enviarCmd_obtenerResp("{\"req\":\"note.template\",\"file\":\"pru.qo\",\"format\":\"compact\",\"port\":55,\"body\":{\"lat\":18.1,\"lon\":18.1,\"alt\":14.1,\"temp\":14.1,\"hum\":14.1,\"pres\":14.1}}", 2000);
  Serial.print("< Resp create: "); 
  Serial.println(r2);
  delay(200);
}

// Aplicar la configuracion-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void realizarConfiguracion() {
  // 1. Asegurar template pru.qo (borrar y crear)
  asegurarPlantilla();

  // 2. Sincronizar (sync)para que Notehub aprenda la nueva plantilla
  Serial.println("Sincronizando con Notehub...");
  String r = enviarCmd_obtenerResp("{\"req\":\"hub.sync\"}", 10000);
  Serial.print("> Enviado: {\"req\":\"hub.sync\"}\n");
  if (r.length()) { 
    Serial.print("< Resp: "); 
    Serial.println(r); 
  } else {
    Serial.println("< TIMEOUT hub.sync");
  }
  delay(500);

  Serial.println();
  Serial.println("==================================================");
  Serial.println("CONFIGURACIÓN COMPLETADA");
  Serial.println("Cargar el código SATELITAL");
  Serial.println("==================================================");
}

//------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void setup(){
  Serial.begin(SERIAL_IDE);
  while (!Serial);

  Serial.println("==================================================");
  Serial.println("CONFIGURACIÓN INICIAL - SINCRONIZAR PLANTILLA");
  Serial.println("==================================================");
  Serial.println();

  // Iniciar UART Notecard
  NoteSerial.begin(NOTECARD_SERIAL, SERIAL_8N1, ESP_RX_PIN, ESP_TX_PIN);
  delay(200);

  // Configurar WiFi y hub
  configNotecard();
}
// -----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void loop() {
  if (!configurado) {
    // Verificar si ya está conectado al WiFi
    String resp = enviarCmd_obtenerResp("{\"req\":\"card.wireless\"}", timeoutRespuesta);
    String ssid = extraerValorJson(resp, "ssid");
    
    if (ssid.length() > 0 && ssid != "null") {
      Serial.print("Conectado a WiFi: ");
      Serial.println(ssid);
      Serial.println("Iniciando configuración...");
      
      realizarConfiguracion();
      configurado = true;
    } else {
      Serial.println("Esperando conexión WiFi...");
      delay(5000); // Esperar 5 segundos antes de volver a preguntar
    }
  }
  
  delay(1000);
}
