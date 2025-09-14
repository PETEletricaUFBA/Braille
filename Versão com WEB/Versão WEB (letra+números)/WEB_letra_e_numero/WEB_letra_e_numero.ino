#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm1 = Adafruit_PWMServoDriver(&Wire, 0x40);
Adafruit_PWMServoDriver pwm2 = Adafruit_PWMServoDriver(&Wire, 0x41);

#define tempo_letra 3000 // Tempo que cada letra ficará configurada (ms)
#define numeroCelulas 1 // Número de células conectadas
#define SERVOMIN  280    // Pulso mínimo (~1ms)
#define SERVOMAX  330    // Pulso máximo (~2ms)

// Definições WebServer
const char* ssid = "PET ELÉTRICA UFBA";
const char* password = "12345678";

AsyncWebServer server(80);

// Variável global para armazenar a última mensagem recebida
String mensagemRecebida = "";
bool novaMensagem = false;

// Funções
void analisarCaractere(String inputMessage);
void testaSistema();
String completarString(String s);
String ajustaStringNumero(String entrada);

void setup() {
  Serial.begin(9600);
  Serial.println("Iniciando Display Braille...");

  pwm1.begin();
  pwm1.setPWMFreq(50);
  pwm2.begin();
  pwm2.setPWMFreq(50);

  testaSistema();

  // Configuração do Wi-Fi
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("Ponto de Acesso IP: ");
  Serial.println(IP);

  // Página inicial
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    String html = R"rawliteral(
      <!DOCTYPE html>
      <html lang="pt-BR">
      <head>
          <meta charset="UTF-8">
          <meta name="viewport" content="width=device-width, initial-scale=1.0">
          <title>Display Braille</title>
      </head>
      <body>
          <h2>Display Braille PET ELÉTRICA UFBA</h2>
          <form action="/get" method="get">
              <label for="input1">Digite uma palavra ou número:</label>
              <input type="text" id="input1" name="input1" required>
              <button type="submit">Enviar</button>
          </form>
      </body>
      </html>
    )rawliteral";
    request->send(200, "text/html", html);
  });

  // Página de envio de dados
  server.on("/get", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (request->hasParam("input1")) {
      mensagemRecebida = request->getParam("input1")->value();
      novaMensagem = true; // avisa ao loop que chegou mensagem

      Serial.println("Mensagem recebida do servidor:");
      Serial.println(mensagemRecebida);

      String html = "A mensagem enviada para o Display Braille foi: " + mensagemRecebida +
                    "<br><a href=\"/\">Voltar para a Página Inicial</a>";
      request->send(200, "text/html", html);
    }
  });

  server.begin();
  Serial.println("Servidor iniciado");
}

void loop() {
  // Processa a mensagem somente aqui
  if (novaMensagem) {
    novaMensagem = false;

    String msg = ajustaStringNumero(mensagemRecebida);
    msg = completarString(msg);
    analisarCaractere(msg);

    mensagemRecebida = ""; // limpa depois de processar
  }
}

// Função que ajusta números
String ajustaStringNumero(String entrada) {
  String saida = "";
  for (int i = 0; i < entrada.length(); i++) {
    char c = entrada[i];
    
    if (isDigit(c)) {
      if (i == 0 || !isDigit(entrada[i - 1])) {
        saida += "*"; // marcador de número
      }
      saida += c;

      if (i < entrada.length() - 1) {
        char proximo = entrada[i + 1];
        if (!isDigit(proximo) && proximo != ' ') {
          saida += ';';
        }
      }
    } else {
      saida += c;
    }
  }
  return saida;
}

// Completa string para múltiplos de numeroCelulas
String completarString(String s) {
  int resto = s.length() % numeroCelulas;
  if (resto != 0) {
    int faltando = numeroCelulas - resto;
    for (int i = 0; i < faltando; i++) {
      s += ' ';
    }
  }
  return s;
}

// Testa todos os servos
void testaSistema (){
  for (int i = 0; i < 15; i++) {
    if (i>=0 && i<3 || i>=6 && i<9) {
      pwm1.setPWM(i, 0, SERVOMIN); pwm2.setPWM(i, 0, SERVOMIN);
    } else {
      pwm1.setPWM(i, 0, SERVOMAX); pwm2.setPWM(i, 0, SERVOMAX);
    }
    delay(2);
  }
  delay(1500);

  for (int i = 0; i < 15; i++) {
    if (i>=0 && i<3 || i>=6 && i<9) {
      pwm1.setPWM(i, 0, SERVOMAX); pwm2.setPWM(i, 0, SERVOMAX);
    } else {
      pwm1.setPWM(i, 0, SERVOMIN); pwm2.setPWM(i, 0, SERVOMIN);
    }
    delay(2);
  }
  delay(1500);

  for (int i = 0; i < 15; i++) {
    if (i>=0 && i<3 || i>=6 && i<9) {
      pwm1.setPWM(i, 0, SERVOMIN); pwm2.setPWM(i, 0, SERVOMIN);
    } else {
      pwm1.setPWM(i, 0, SERVOMAX); pwm2.setPWM(i, 0, SERVOMAX);
    }
    delay(2);
  }
}

// Processa caractere e aciona servos
void analisarCaractere(String inputMessage) {
  for (int k = 0; k < inputMessage.length(); k += numeroCelulas) {
    int posicaogeral = k;
    int ajust1 = 0, ajust2 = 0;

    for (int i = 0; i < numeroCelulas; i++) {
      char inputChar = inputMessage.charAt(posicaogeral + i);

      if (i <= 1) {
        if (strchr("abcdefghklmnopqruvxyz12345678", inputChar)) {
          pwm1.setPWM(ajust1, 0, SERVOMAX);
        }
        if (strchr("bfghijlpqrstvw026789;", inputChar)) {
          pwm1.setPWM(ajust1+1, 0, SERVOMAX);
        }
        if (strchr("klmnopqrstuvxyz*;", inputChar)) {
          pwm1.setPWM(ajust1+2, 0, SERVOMAX);
        }
        if (strchr("cdfgijmnpqstwxy034679*", inputChar)) {
          pwm1.setPWM(ajust1+3, 0, SERVOMIN);
        }
        if (strchr("deghjnoqrtwyz04578*", inputChar)) {
          pwm1.setPWM(ajust1+4, 0, SERVOMIN);
        }
        if (strchr("uvwxyz*", inputChar)) {
          pwm1.setPWM(ajust1+5, 0, SERVOMIN);
        }
        ajust1 = 6;
      } else {
        if (strchr("abcdefghklmnopqruvxyz12345678", inputChar)) {
            pwm2.setPWM(ajust2, 0, SERVOMAX);
          }
          if (strchr("bfghijlpqrstvw026789;", inputChar)) {
            pwm2.setPWM(ajust2+1, 0, SERVOMAX);
          }
          if (strchr("klmnopqrstuvxyz*;", inputChar)) {
            pwm2.setPWM(ajust2+2, 0, SERVOMAX);
          }
          if (strchr("cdfgijmnpqstwxy034679*", inputChar)) {
            pwm2.setPWM(ajust2+3, 0, SERVOMIN);
          }
          if (strchr("deghjnoqrtwyz04578*", inputChar)) {
            pwm2.setPWM(ajust2+4, 0, SERVOMIN);
          }
          if (strchr("uvwxyz*", inputChar)) {
            pwm2.setPWM(ajust2+5, 0, SERVOMIN);
          }
        ajust2 = 6;
      }
    }

    delay(tempo_letra);

    for (int i = 0; i < 15; i++) {
      if (i>=0 && i<3 || i>=6 && i<9) {
        pwm1.setPWM(i, 0, SERVOMIN); pwm2.setPWM(i, 0, SERVOMIN);
      } else {
        pwm1.setPWM(i, 0, SERVOMAX); pwm2.setPWM(i, 0, SERVOMAX);
      }
      delay(2);
    }
  }

  // Retorna todos os servos à posição inicial
  for (int i = 0; i < 15; i++) {
    if (i>=0 && i<3 || i>=6 && i<9) {
      pwm1.setPWM(i, 0, SERVOMIN); pwm2.setPWM(i, 0, SERVOMIN);
    } else {
      pwm1.setPWM(i, 0, SERVOMAX); pwm2.setPWM(i, 0, SERVOMAX);
    }
    delay(2);
  }
  delay(1500);
}
