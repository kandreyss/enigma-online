#include <Arduino.h>
#include <ESP8266WiFi.h>
#define ENABLE_DATABASE
#include <FirebaseClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

#include "config.h"
#include "enigma.h"
#include "command.h"

/* ============================================================
   Глобальные объекты (Новая логика v2.x)
   ============================================================ */
WiFiClientSecure ssl_client;
using AsyncClient = AsyncClientClass;
AsyncClient aClient(ssl_client);
FirebaseApp app;
NoAuth no_auth;
RealtimeDatabase Database;

Enigma enigma;

char result_buf[MAX_TEXT_LEN + 64];
char state_buf[512];
int last_cmd_id = -1;

/* ============================================================
   Вспомогательные функции
   ============================================================ */

static void firebase_flush(unsigned long ms = 500) {
    unsigned long t0 = millis();
    while (millis() - t0 < ms) {
        app.loop();
        delay(1);
    }
}

static void firebase_write_result(int cmd_id, const char *result) {
    Database.set<String>(aClient, DB_PATH_RESULT, result);
    firebase_flush();
    Database.set<int>(aClient, DB_PATH_RESULT_ID, cmd_id);
    firebase_flush();
}

void firebase_set_status(const char *status) {
    Database.set<String>(aClient, DB_PATH_STATUS, status);
    firebase_flush();
}

void firebase_push_state() {
    enigma_state_json(&enigma, state_buf, sizeof(state_buf));
    Serial.printf("[STATE] Writing to Firebase: %s\n", state_buf);

    // Используем object_t для передачи сырого JSON-объекта
    Database.set<object_t>(aClient, DB_PATH_STATE, object_t(state_buf));

    firebase_flush();
    if (aClient.lastError().code() != 0) {
        Serial.printf("[STATE] Write error: %s\n", aClient.lastError().message().c_str());
    } else {
        Serial.println("[STATE] Written successfully");
    }
}

void wifi_connect() {
    Serial.printf("\nConnecting to %s", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print('.');
    }
    Serial.printf("\nWiFi OK IP: %s\n", WiFi.localIP().toString().c_str());
}

/* ============================================================
   setup
   ============================================================ */
void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, HIGH);

    enigma_init(&enigma);
    wifi_connect();

    // Настройка SSL: ESP8266 тяжело проверять сертификаты,
    // поэтому используем "Insecure" для работы с Google
    ssl_client.setInsecure();

    initializeApp(aClient, app, getAuth(no_auth));
    app.getApp<RealtimeDatabase>(Database);
    Database.url(FIREBASE_HOST);

    firebase_set_status("ready");
    firebase_push_state();

    Serial.println("Firebase Async initialized.");
}

/* ============================================================
   loop
   ============================================================ */
void loop() {
    app.loop();
    if (!app.ready()) return;

    static unsigned long last_poll = 0;
    static unsigned long last_state_push = 0;
    
    if (millis() - last_poll < POLL_INTERVAL_MS) {
        /* Отправляем состояние регулярно каждые 3 сек, даже без команд */
        if (millis() - last_state_push >= 3000) {
            last_state_push = millis();
            firebase_push_state();
        }
        return;
    }
    last_poll = millis();

    // Читаем command_id (используем шаблонные типы <int>)
    int cmd_id = Database.get<int>(aClient, DB_PATH_COMMAND_ID);

    // Проверка на ошибки чтения
    if (aClient.lastError().code() != 0) {
        Serial.printf("Read error: %s\n", aClient.lastError().message().c_str());
        return;
    }

    /* Логика обработки новой команды */
    if (cmd_id > last_cmd_id) {
        last_cmd_id = cmd_id;

        // Читаем саму строку команды
        String cmd_str = Database.get<String>(aClient, DB_PATH_COMMAND);
        Serial.printf("[CMD #%d] %s\n", cmd_id, cmd_str.c_str());

        // Выполняем Enigma-процессинг
        int rc = cmd_execute(&enigma, cmd_str.c_str(), result_buf, sizeof(result_buf));

        // Пишем ответ и состояние последовательно, чтобы не терялись async-запросы.
        firebase_write_result(cmd_id, result_buf);
        firebase_push_state();
        last_state_push = millis();

        // Ошибка — мигаем диодом
        if (rc != 0) {
            for (int i = 0; i < 3; i++) {
                digitalWrite(LED_BUILTIN, LOW); delay(100);
                digitalWrite(LED_BUILTIN, HIGH); delay(100);
            }
        }
        Serial.printf("[RES] Status code: %d\n", rc);
    }
}
