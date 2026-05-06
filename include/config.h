#ifndef ENIGMA_CONFIG_H
#define ENIGMA_CONFIG_H

/* --- Wi-Fi --- */
#define WIFI_SSID     "TP-Link_03B1"
#define WIFI_PASSWORD "Fylhtq2006"

/* --- Firebase --- */
/* Адрес базы данных: https://<project-id>-default-rtdb.firebaseio.com */
#define FIREBASE_HOST "https://enigma-online-default-rtdb.europe-west1.firebasedatabase.app"


/* Web API Key из Project Settings → General */
#define FIREBASE_API_KEY "AIzaSyCDeTRrf4tVNVU6FLEoCfhOhl7Lg1CDeg0"

/* --- Пути в Realtime Database --- */
#define DB_PATH_COMMAND    "/enigma/command"
#define DB_PATH_COMMAND_ID "/enigma/command_id"
#define DB_PATH_RESULT     "/enigma/result"
#define DB_PATH_RESULT_ID  "/enigma/result_id"
#define DB_PATH_STATUS     "/enigma/status"
#define DB_PATH_STATE      "/enigma/state"

/* --- Ограничения --- */
#define MAX_TEXT_LEN  256
#define MAX_CMD_LEN   512
#define POLL_INTERVAL_MS 500   /* как часто опрашивать Firebase */


#endif //ENIGMA_CONFIG_H