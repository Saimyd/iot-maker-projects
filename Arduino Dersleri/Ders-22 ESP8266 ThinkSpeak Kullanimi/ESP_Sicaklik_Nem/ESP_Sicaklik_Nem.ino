#include <SoftwareSerial.h>  // Yazılım seri haberleşme kütüphanesi
#include "DHT.h"             // DHT sensörü kütüphanesi

#define DHTPIN 2             // DHT11 sensörünün bağlı olduğu pin (D2 pini)
#define DHTTYPE DHT11        // Kullanılan DHT sensör tipi (DHT11)
#define RX_PIN 10            // ESP8266'nın RX pini (Arduino'nun TX'i)
#define TX_PIN 11            // ESP8266'nın TX pini (Arduino'nun RX'i)

// WiFi bağlantı bilgileri
const char* ssid = "Saim";                 // WiFi ağının adı
const char* password = "123456789";        // WiFi ağının şifresi
const char* apiKey = "BB195G9SOEQTUWIJ";   // ThingSpeak API anahtarı
const char* server = "api.thingspeak.com"; // ThingSpeak sunucusunun adresi
const int port = 80;                       // HTTP portu (varsayılan olarak 80)

// DHT sensör nesnesi oluşturuluyor
DHT dht(DHTPIN, DHTTYPE);

// ESP8266 ile yazılım seri haberleşme için nesne oluşturuluyor
SoftwareSerial esp(RX_PIN, TX_PIN);

// ESP8266'yı başlatma ve WiFi'ye bağlanma fonksiyonları için prototipler
bool initializeESP();
bool connectToWiFi();
void readSensorData();
void sendDataToThingSpeak();

void setup() {
  Serial.begin(9600);        // Arduino'nun ana seri haberleşmesini başlat
  esp.begin(115200);         // ESP8266 için yazılım seri haberleşmeyi başlat (gerekirse 9600 yapılabilir)
  
  dht.begin();               // DHT sensörünü başlat

  if (!initializeESP()) {    // ESP8266'yı başlatma kontrolü
    Serial.println("ESP8266 başlatma başarısız oldu!");
    while (true);            // Başarısız olursa sonsuz döngüye gir
  }

  if (!connectToWiFi()) {    // WiFi'ye bağlanma kontrolü
    Serial.println("WiFi'ye bağlanılamadı!");
    while (true);            // Başarısız olursa sonsuz döngüye gir
  }
}

void loop() {
  readSensorData();          // Sensör verilerini oku
  sendDataToThingSpeak();    // Verileri ThingSpeak'e gönder
  delay(60000);              // 60 saniye bekle
}

// ESP8266'yı başlatma fonksiyonu
bool initializeESP() {
  esp.println("AT");         // AT komutunu gönder (ESP8266'nın yanıtını kontrol etmek için)
  delay(1000);               // Yanıtı beklemek için 1 saniye bekle
  if (esp.find("OK")) {      // Eğer "OK" yanıtı alınırsa
    return true;             // ESP8266 başarılı bir şekilde başlatıldı
  } else {
    Serial.println("AT komutu başarısız!"); // Yanıt alınmazsa hata mesajı ver
    return false;            // ESP8266 başlatma başarısız
  }
}

// WiFi'ye bağlanma fonksiyonu
bool connectToWiFi() {
  esp.println("AT+CWMODE=1"); // WiFi modu ayarla (istasyon modu)
  delay(1000);               // Yanıtı beklemek için 1 saniye bekle
  if (!esp.find("OK")) {     // Eğer "OK" yanıtı alınmazsa
    Serial.println("WiFi modu ayarlanamadı"); // Hata mesajı ver
    return false;            // WiFi modu ayarlama başarısız
  }

  // WiFi ağ adı ve şifre ile bağlanma komutu oluştur
  String cmd = "AT+CWJAP=\"" + String(ssid) + "\",\"" + String(password) + "\"";
  esp.println(cmd);          // Bağlanma komutunu gönder
  delay(5000);               // WiFi'ye bağlanmayı beklemek için 5 saniye bekle

  if (!esp.find("OK")) {     // Eğer "OK" yanıtı alınmazsa
    Serial.println("WiFi'ye bağlanılamadı"); // Hata mesajı ver
    return false;            // WiFi'ye bağlanma başarısız
  } else {
    Serial.println("WiFi'ye bağlandı"); // Başarılı mesajı ver
    return true;             // WiFi'ye bağlanma başarılı
  }
}

// Sensör verilerini okuma fonksiyonu
void readSensorData() {
  float temperature = dht.readTemperature(); // Sıcaklık değerini oku
  float humidity = dht.readHumidity();       // Nem değerini oku
  
  if (isnan(temperature) || isnan(humidity)) { // Eğer veriler geçersizse (NaN)
    Serial.println("DHT sensöründen veri okunamadı!"); // Hata mesajı ver
    return;                // Fonksiyondan çık
  }

  // Sıcaklık ve nem değerlerini seri monitöre yazdır
  Serial.print("Sıcaklık: ");
  Serial.print(temperature);
  Serial.print(" *C ");
  Serial.print("Nem: ");
  Serial.print(humidity);
  Serial.println(" %");
}

// Verileri ThingSpeak'e gönderme fonksiyonu
void sendDataToThingSpeak() {
  float temperature = dht.readTemperature(); // Sıcaklık değerini oku
  float humidity = dht.readHumidity();       // Nem değerini oku
  
  // ThingSpeak API isteği oluştur
  String data = "GET /update?api_key=" + String(apiKey) + "&field1=" + String(temperature) + "&field2=" + String(humidity) + "\r\n\r\n";
  
  // ThingSpeak sunucusuna bağlan
  esp.println("AT+CIPSTART=\"TCP\",\"" + String(server) + "\"," + port);
  delay(1000);               // Yanıtı beklemek için 1 saniye bekle

  if (esp.find("Error")) {   // Eğer hata mesajı alınırsa
    Serial.println("ThingSpeak'e bağlanılamadı"); // Hata mesajı ver
    return;                // Fonksiyondan çık
  }

  // Veri gönderme isteği uzunluğunu gönder
  esp.println("AT+CIPSEND=" + String(data.length()));
  delay(1000);               // Yanıtı beklemek için 1 saniye bekle

  if (esp.find(">")) {       // Eğer ">" yanıtı alınırsa veri gönder
    esp.print(data);         // Veriyi gönder
    Serial.println("Gönderilen veri: " + data); // Gönderilen veriyi seri monitöre yazdır
    if (esp.find("OK")) {   // Eğer "OK" yanıtı alınırsa
      Serial.println("Veri başarıyla gönderildi"); // Başarılı mesajı ver
    }
  }

  esp.println("AT+CIPCLOSE"); // Bağlantıyı kapat
}
