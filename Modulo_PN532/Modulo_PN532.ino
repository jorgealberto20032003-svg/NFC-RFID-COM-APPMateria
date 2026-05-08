#include <SPI.h>
#include <Adafruit_PN532.h>
#include <Adafruit_NeoPixel.h>
#include <WiFi.h>
#include <HTTPClient.h>

// --- CONFIGURACIÓN WI-FI Y API ---
 //const char* ssid = "iPhone de Jason";
 //const char* password = "InterJason13";

 const char* ssid = "Armor22";
const char* password = "ak12345ak";

// const char* ssid = "Mega_5G_1243"; // Casa 5G
// const char* ssid = "Mega_2.4G_1243"; // Casa 2.4G
// const char* password = "2UPLrPg5";

// Conexion con el servidor Laravel local de la PC

const char* serverName = "http://192.168.230.80:8000/api/validar-nfc"; 
//const char* serverName = "http://10.84.181.80:8000/api/validar-nfc"; 
//const char* serverName = "http://192.168.188.80:8000/api/validar-nfc"; 
// usando su IP y la ruta con el trigger que validara
 //const char* serverName = "http://172.20.10.4:8000/api/validar-nfc"; // Datos
// const char* serverName = "http://192.168.1.13:8000/api/validar-nfc"; // Casa

// Pines SPI para PN532
#define SCK  12 
#define MISO 13
#define MOSI 11
#define SS   5

// Creacion del objeto PN532 usando SPI
Adafruit_PN532 nfc(SCK, MISO, MOSI, SS);

//Cantidad de sensores led
#define NUMPIXELS 1
#define PIN_RGB 48

// Funcion especifica para uso del Led
Adafruit_NeoPixel pixels(NUMPIXELS, PIN_RGB, NEO_GRB + NEO_KHZ800);

// Color del Led
void setColor(uint8_t r, uint8_t g, uint8_t b) {
  pixels.setPixelColor(0, pixels.Color(r, g, b));
  pixels.show();
}

void setup() {
  Serial.begin(115200);
  pixels.begin();
  pixels.setBrightness(20);

  // Azul de espera inicial
  setColor(0, 0, 255); 

  // Conexion Wi-Fi
  WiFi.begin(ssid, password);
  Serial.print("Conectando a WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado!");

  // Verificacion del módulo PN532
  nfc.begin();
  uint32_t versiondata = nfc.getFirmwareVersion();
  if (!versiondata) {
    Serial.println("PN532 no detectado");
    setColor(255, 0, 0); // Rojo si hay error de conexión
    while (1);
  }
  
  // Activación del modo lectura
  nfc.SAMConfig();
  Serial.println("Sistema Listo. Esperando tarjeta...");
}

void loop() {
  uint8_t uid[7]; // Variable para el ID de la tarjeta
  uint8_t uidLength; // Variable de la longitud

  // LED en Azul mientras espera
  setColor(0, 0, 255);

  if (nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength)) {
    // Convertir el ID de array a un String HEX |
    String uidString = "";
    for (uint8_t i = 0; i < uidLength; i++) {
      if (uid[i] < 0x10) uidString += "0";
      uidString += String(uid[i], HEX);
    }
    uidString.toUpperCase();
    Serial.println("UID detectado: " + uidString);

    // Enviar a Laravel para validar
    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      http.begin(serverName);
      http.addHeader("Content-Type", "application/json");

      // Creacion del archivo JSON: {"nfc_id": "7DF21707"}
      String httpRequestData = "{\"nfc_id\":\"" + uidString + "\"}";
      
      // Envio de la petición 
      int httpResponseCode = http.POST(httpRequestData);
      
      if (httpResponseCode == 200) { // PACIENTE ENCONTRADO - OK
        String payload = http.getString();
        Serial.println("Respuesta Laravel: " + payload);
        setColor(0, 255, 0); // VERDE: Acceso concedido
      } 
      else { // 404 o cualquier otro error
        Serial.println("Acceso Denegado. Código: " + String(httpResponseCode));
        setColor(255, 0, 0); // ROJO: No registrado o error
      }
      http.end();
    }
    delay(2000); // El color se mantiene 2 segundos
  }
}