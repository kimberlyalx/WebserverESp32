#include <WiFi.h>
#include <WebServer.h>
#include <Firebase_ESP_Client.h>
#include <ArduinoJson.h>

// ====== WiFi Credentials ======
const char *ssid = "ViniMelhor";
const char *password = "naty1201";

// ====== Firebase Config ======
#define FIREBASE_API_KEY "SUA_API_KEY"
#define FIREBASE_URL "https://SEU_PROJETO.firebaseio.com/"

#define USER_EMAIL "SEU_EMAIL"
#define USER_PASSWORD "SUA_SENHA"

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// Web server na porta 80
WebServer server(80);

// ====== Entradas (sensores) ======
#define ENTRADA_VP 36
#define ENTRADA_VN 39
#define ENTRADA_D34 34
#define ENTRADA_D32 32
#define ENTRADA_D33 33
#define ENTRADA_D25 25
#define ENTRADA_D26 26
#define ENTRADA_D27 27

// ====== Saídas ======
#define SAIDA_D23 23
#define SAIDA_D22 22
#define SAIDA_D21 21
#define SAIDA_D19 19
#define SAIDA_D18 18
#define SAIDA_TX2 17
#define SAIDA_RX2 16
#define SAIDA_D4 4

// Enum de estados
enum Estado {
  ESTADO_1,
  ESTADO_2,
  ESTADO_3_P1,
  ESTADO_3_P2,
  ESTADO_3_P3,
  ESTADO_4,
  ESTADO_5,
  ESTADO_6,
};

Estado estadoAtual = ESTADO_1;

// Inicializa GPIOs
void inicializarGPIO() {
  pinMode(ENTRADA_VP, INPUT);
  pinMode(ENTRADA_VN, INPUT);
  pinMode(ENTRADA_D34, INPUT);
  pinMode(ENTRADA_D32, INPUT);
  pinMode(ENTRADA_D33, INPUT);
  pinMode(ENTRADA_D25, INPUT);
  pinMode(ENTRADA_D26, INPUT);
  pinMode(ENTRADA_D27, INPUT);

  pinMode(SAIDA_D23, OUTPUT);
  pinMode(SAIDA_D22, OUTPUT);
  pinMode(SAIDA_D21, OUTPUT);
  pinMode(SAIDA_D19, OUTPUT);
  pinMode(SAIDA_D18, OUTPUT);
  pinMode(SAIDA_TX2, OUTPUT);
  pinMode(SAIDA_RX2, OUTPUT);
  pinMode(SAIDA_D4, OUTPUT);

  digitalWrite(SAIDA_D23, LOW);
  digitalWrite(SAIDA_D22, LOW);
  digitalWrite(SAIDA_D21, LOW);
  digitalWrite(SAIDA_D19, LOW);
  digitalWrite(SAIDA_D18, LOW);
  digitalWrite(SAIDA_TX2, LOW);
  digitalWrite(SAIDA_RX2, LOW);
  digitalWrite(SAIDA_D4, LOW);
}

// Estado para string
const char *estadoToString(Estado e) {
  switch (e) {
    case ESTADO_1: return "ESTADO_1";
    case ESTADO_2: return "ESTADO_2";
    case ESTADO_3_P1: return "ESTADO_3 - Parte 1";
    case ESTADO_3_P2: return "ESTADO_3 - Parte 2";
    case ESTADO_3_P3: return "ESTADO_3 - Parte 3";
    case ESTADO_4: return "ESTADO_4";
    case ESTADO_5: return "ESTADO_5";
    case ESTADO_6: return "ESTADO_6";
    default: return "DESCONHECIDO";
  }
}

// Criar botão de controle HTML
String criarControleSaida(const char *nome, int gpio) {
  String estado = digitalRead(gpio) ? "Ligado" : "Desligado";
  return "<li>" + String(nome) + " (GPIO" + String(gpio) + "): " + estado +
         " <a href=\"/toggleOutput?gpio=" + String(gpio) + "\">ACIONAR</a></li>";
}

// Página principal
String paginaStatus() {
  String html = "<!DOCTYPE html><html><head><title>ESP32 - Controle Inteligente</title>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<style>body{font-family:sans-serif;}table,th,td{border:1px solid #ccc;padding:8px;}</style>";
  html += "</head><body><h1>ESP32 - Controle Inteligente</h1>";

  html += "<p><b>IP:</b> " + WiFi.localIP().toString() + "</p>";
  html += "<p><b>Estado:</b> " + String(estadoToString(estadoAtual)) + "</p>";

  html += "<h2>Entradas</h2><table><tr><th>GPIO</th><th>Valor</th></tr>";
  html += "<tr><td>36 (VP)</td><td>" + String(digitalRead(ENTRADA_VP)) + "</td></tr>";
  html += "<tr><td>39 (VN)</td><td>" + String(digitalRead(ENTRADA_VN)) + "</td></tr>";
  html += "<tr><td>34</td><td>" + String(digitalRead(ENTRADA_D34)) + "</td></tr>";
  html += "<tr><td>32</td><td>" + String(digitalRead(ENTRADA_D32)) + "</td></tr>";
  html += "<tr><td>33</td><td>" + String(digitalRead(ENTRADA_D33)) + "</td></tr>";
  html += "<tr><td>25</td><td>" + String(digitalRead(ENTRADA_D25)) + "</td></tr>";
  html += "<tr><td>26</td><td>" + String(digitalRead(ENTRADA_D26)) + "</td></tr>";
  html += "<tr><td>27</td><td>" + String(digitalRead(ENTRADA_D27)) + "</td></tr>";
  html += "</table>";

  html += "<h2>Saídas</h2><ul>";
  html += criarControleSaida("ESQUERDA", SAIDA_D23);
  html += criarControleSaida("DIREITA", SAIDA_D22);
  html += criarControleSaida("MAGAZINE", SAIDA_D21);
  html += criarControleSaida("SUCÇÃO", SAIDA_D19);
  html += criarControleSaida("DES-SUCÇÃO", SAIDA_D18);
  html += criarControleSaida("TX2", SAIDA_TX2);
  html += criarControleSaida("RX2", SAIDA_RX2);
  html += criarControleSaida("D4", SAIDA_D4);
  html += "</ul></body></html>";

  return html;
}

// Avança o estado via web
void handleAvancarEstado() {
  if (server.hasArg("estado")) {
    int novoEstado = server.arg("estado").toInt();
    if (novoEstado >= ESTADO_1 && novoEstado <= ESTADO_6) {
      estadoAtual = (Estado)novoEstado;
      Serial.printf("Novo estado: %s\n", estadoToString(estadoAtual));
    }
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

// Alternar saída via web
void handleToggleOutput() {
  if (server.hasArg("gpio")) {
    int gpio = server.arg("gpio").toInt();
    int estadoAtual = digitalRead(gpio);
    digitalWrite(gpio, !estadoAtual);
    Serial.printf("GPIO %d => %d\n", gpio, !estadoAtual);
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

// Página inicial
void handleRoot() {
  server.send(200, "text/html", paginaStatus());
}

// Envia dados para o Firebase
void atualizarFirebase() {
  StaticJsonDocument<512> doc;

  doc["estadoAtual"] = estadoToString(estadoAtual);

  JsonObject entradas = doc.createNestedObject("entradas");
  entradas["VP"] = digitalRead(ENTRADA_VP);
  entradas["VN"] = digitalRead(ENTRADA_VN);
  entradas["D34"] = digitalRead(ENTRADA_D34);
  entradas["D32"] = digitalRead(ENTRADA_D32);
  entradas["D33"] = digitalRead(ENTRADA_D33);
  entradas["D25"] = digitalRead(ENTRADA
