#include <ESP8266WiFi.h>
#include <DHT.h>
#include <WiFiClient.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>

#define DHTPIN D7  // DHT sensörünün veri pini
#define DHTTYPE DHT11 // DHT sensör tipi

String temp; // Sıcaklık değerini tutacak değişken
String hum; // Nem değerini tutacak değişken

DHT dht(DHTPIN, DHTTYPE); // DHT sensör nesnesi oluşturulur ve pinler belirtilir

const char* ssid = "SAİM"; // WiFi ağ adı
const char* password = "12345678"; // WiFi ağ şifresi

ESP8266WebServer server(80); // Web sunucusu nesnesi, 80 numaralı porttan başlatılır

void handleRoot()
{
  server.send(200, "text/plain", "hello from esp8266!"); // Ana dizin ("/") isteği geldiğinde basit bir yanıt gönderilir
}

void handleNotFound() {

  String message = "File Not Found\n\n";
  message += "URI: ";
  message += server.uri(); // İstekte bulunan URI
  message += "\nMethod: ";
  message += (server.method() == HTTP_GET) ? "GET" : "POST"; // HTTP metodunu belirleme (GET veya POST)
  message += "\nArguments: ";
  message += server.args(); // İstekte bulunan argümanlar
  message += "\n";

  for (uint8_t i = 0; i < server.args(); i++) 
  {
    message += " " + server.argName(i) + ": " + server.arg(i) + "\n"; // Argümanları ekleme
  }

  server.send(404, "text/plain", message); // 404 hatası ve mesajı gönderme
}

void setup()
{
  Serial.begin(115200); // Seri haberleşmeyi başlatma
  WiFi.begin(ssid, password); // WiFi ağına bağlanma

  while (WiFi.status() != WL_CONNECTED) // Bağlantı sağlanana kadar bekleyen döngü
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.print("Connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP()); // Bağlanılan IP adresini seri monitöre yazdırma

  dht.begin(); // DHT sensörünü başlatma
  server.on("/", handleRoot); // Ana dizin ("/") için handleRoot işlevini belirleme
  server.on("/dht-temp", []() // "/dht-temp" için anonim işlev tanımlama
  {
    int t = dht.readTemperature(); // Sıcaklık okuma
    temp = String(t); // Okunan sıcaklık değerini stringe dönüştürme
    server.send(200, "text/plain", temp); // Sıcaklık değerini yanıt olarak gönderme
  });

  server.on("/dht-hum", []() // "/dht-hum" için anonim işlev tanımlama
  {
    int h = dht.readHumidity(); // Nem okuma
    hum = String(h); // Okunan nem değerini stringe dönüştürme
    server.send(200, "text/plain", hum); // Nem değerini yanıt olarak gönderme
  });

  server.onNotFound(handleNotFound); // Bulunamayan sayfa durumunda handleNotFound işlevini belirleme
  server.begin(); // Web sunucusunu başlatma
  Serial.println("HTTP server started"); // Sunucunun başladığına dair mesajı seri monitöre yazdırma
}

void loop()
{
  server.handleClient(); // Sunucu isteklerini işleme döngüsü
}
