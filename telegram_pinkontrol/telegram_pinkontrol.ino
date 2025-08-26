#include <Arduino.h>
#ifdef ESP32
  #include <WiFi.h>
#else
  #include <ESP8266WiFi.h>
#endif
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

// Kablosuz Ağ Bilgilerinizi Girin
const char* ssid = "SAİM";
const char* password = "12345678";

// Telegram BOT için gereken token'ı girin
#define BOTtoken "your-bot-token"  // BotFather'dan aldığınız TOKEN

// IDBOT üzerinden /getid mesajı ile aldığımız ID bilgimizi gireceğiz
// Botun bizimle haberleşebilmesi için /start komutunu çalıştırmamız gerekli
#define CHAT_ID "your-chat-id"

//telegram bota bağlantı için gerekli tanımlamaları yapmalıyız
WiFiClientSecure client;
UniversalTelegramBot bot(BOTtoken, client);

// Her 1 saniyede bir olacak şekilde yeni bir mesaj gelip gelmediğini kontrol edeceğiz.
int botIstekGecikmesi = 1000;
unsigned long botSonCalismaZamani;

const int ledPin1 = D2; // Birinci LED için pin
const int ledPin2 = D3; // İkinci LED için pin
bool ledDurum1 = LOW; // İlk açılışta kapalı olmasını sağlamak için.
bool ledDurum2 = LOW; // İlk açılışta kapalı olmasını sağlamak için.

// yeni bir mesaj geldiğinde ne yapılacağını belirleyen fonksiyon
void yeniMesajlariYonet(int kacYeniMesaj) {
  Serial.println("Gelen Yeni Mesaj");
  Serial.println(String(kacYeniMesaj));

  for (int i=0; i<kacYeniMesaj; i++) {
    // talebi yapan kullanıcının chatid'si
    String chat_id = String(bot.messages[i].chat_id);
    //eğer farklı bir kullanıcıdan komut gelirse izin vermeyeceğiz
    if (chat_id != CHAT_ID){
      bot.sendMessage(chat_id, "Yetkisiz Kullanıcı", "");
      continue;
    }
    
    // Alınan komut mesajını yazdıralım
    String text = bot.messages[i].text;
    Serial.println(text);

    String from_name = bot.messages[i].from_name;

    if (text == "/baslat") {
      String merhaba = "Merhaba, " + from_name + ".\n";
      merhaba += "Ledleri kontrol etmek için alttaki komutları kullanın.\n\n";
      merhaba += "/led1_ac ile 1. LED açılır \n";
      merhaba += "/led1_kapat ile 1. LED kapatılır \n";
      merhaba += "/led2_ac ile 2. LED açılır \n";
      merhaba += "/led2_kapat ile 2. LED kapatılır \n";
      merhaba += "/durum ile LED'lerin şu anki durumunu göster \n";
      bot.sendMessage(chat_id, merhaba, "");
    }

    if (text == "/led1_ac") {
      bot.sendMessage(chat_id, "1. LED durumu AÇIK olarak ayarlandı", "");
      ledDurum1 = HIGH;
      digitalWrite(ledPin1, ledDurum1);
    }
    
    if (text == "/led1_kapat") {
      bot.sendMessage(chat_id, "1. LED durumu KAPALI olarak ayarlandı", "");
      ledDurum1 = LOW;
      digitalWrite(ledPin1, ledDurum1);
    }

    if (text == "/led2_ac") {
      bot.sendMessage(chat_id, "2. LED durumu AÇIK olarak ayarlandı", "");
      ledDurum2 = HIGH;
      digitalWrite(ledPin2, ledDurum2);
    }
    
    if (text == "/led2_kapat") {
      bot.sendMessage(chat_id, "2. LED durumu KAPALI olarak ayarlandı", "");
      ledDurum2 = LOW;
      digitalWrite(ledPin2, ledDurum2);
    }
    
    if (text == "/durum") {
      String durum_mesaji = "1. LED durumu: ";
      durum_mesaji += ledDurum1 ? "AÇIK" : "KAPALI";
      durum_mesaji += "\n2. LED durumu: ";
      durum_mesaji += ledDurum2 ? "AÇIK" : "KAPALI";
      bot.sendMessage(chat_id, durum_mesaji, "");
    }
  }
}

void setup() {
  Serial.begin(115200);
//8266 kullanıyorken bu satıra ihtiyaç var
  #ifdef ESP8266 
    client.setInsecure();
  #endif

  pinMode(ledPin1, OUTPUT);//1. LED pinini çıkış olarak tanımladık
  pinMode(ledPin2, OUTPUT);//2. LED pinini çıkış olarak tanımladık
  digitalWrite(ledPin1, ledDurum1);
  digitalWrite(ledPin2, ledDurum2);
  
  // wifi bağlantısı bloğu
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Kablosuz Ağa Bağlanıyor...");
  }
  // aldığımız ip adresini yazdıralım
  Serial.println(WiFi.localIP());
}

void loop() {
  //millis fonksiyonunu kullanarak 1 sn'de bir kontrol ediyoruz
  if (millis() > botSonCalismaZamani + botIstekGecikmesi)  {
    int kacYeniMesaj = bot.getUpdates(bot.last_message_received + 1);

    while(kacYeniMesaj) { //yeni mesaj gelmişse yazdıralım
      Serial.println("mesaj alındı");
      yeniMesajlariYonet(kacYeniMesaj);
      kacYeniMesaj = bot.getUpdates(bot.last_message_received + 1);
    }
    botSonCalismaZamani = millis();
  }
}
