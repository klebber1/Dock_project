/*
  ===========================================================================
  Projeto Doca - Maquete do sistema de sinalização e controle da doca
  Autor: Kleber
  Placa: Arduino Uno (ATmega328p)
  ===========================================================================

  O QUE ESTE PROGRAMA FAZ
  -----------------------
  Escrevi este programa para a maquete da doca de caminhões. Ele controla:
    - um semáforo de duas luzes (verde = doca liberada, vermelho = doca
      fechada, portão em movimento ou sistema bloqueado);
    - o portão, que na maquete é representado por um servo motor
      (0 graus = portão ABERTO, 180 graus = portão FECHADO);
    - uma buzina de aviso (alto-falante passivo), que apita antes e durante
      todo o movimento do portão.

  Comandos e sensores que eu uso:
    - Botão A (comando interno do operador): abre ou fecha o portão. Também
      é o botão de REARME depois de uma parada de emergência ou de uma falha.
    - Botão B (comando externo do motorista): botão do tipo cogumelo, de
      PULSO, que só pede o FECHAMENTO da doca. Ele NÃO é um botão de
      emergência. Corrigi isso porque a NR-12, no item 12.6.1.1, diz que
      "os dispositivos de parada de emergência não devem ser utilizados como
      dispositivos de partida ou de acionamento". Por isso, o botão do
      motorista não pode ter a aparência de uma parada de emergência
      (cogumelo vermelho sobre fundo amarelo).
    - Parada de emergência: botão de emergência de verdade, com contato
      normalmente fechado (NF) e trava mecânica. Ele prevalece sobre todos
      os outros comandos (NR-12, item 12.6.3, alínea "d") e, depois de
      acionado, o sistema só volta a funcionar com rearme manual no botão A
      (NR-12, item 12.6.8).
    - Sensor corta-luz (barreira de luz) junto ao portão: se o feixe for
      interrompido, o portão PARA, tanto no fechamento quanto na abertura.
      Quando o feixe volta, o portão NÃO volta a se mover sozinho: é
      preciso dar um novo comando no botão A ou no botão B.
    - Fim de curso de portão ABERTO (em cima) e fim de curso de portão
      FECHADO (embaixo): podem ser chaves mecânicas ou magnéticas (reed
      switch). É por eles que eu sei onde o portão está. O programa não
      presume mais a posição do portão.

  REGRAS DE SEGURANÇA QUE EU IMPLEMENTEI
  --------------------------------------
    1. A luz verde só acende com o portão PARADO e o fim de curso de ABERTO
       confirmado. Durante qualquer movimento a luz é vermelha, inclusive
       enquanto o portão está abrindo.
    2. Todo movimento é precedido de 3 segundos de aviso sonoro, e a buzina
       continua apitando até o portão parar.
    3. Enquanto o portão avisa ou se move, os botões A e B não iniciam um
       novo movimento. A parada de emergência e o corta-luz, ao contrário,
       continuam valendo o tempo todo.
    4. Ao ligar, eu leio os fins de curso. Se o portão não estiver em
       nenhuma das pontas, ele fica parado, com o vermelho aceso, esperando
       um comando no botão A (que manda abrir).
    5. Os dois fins de curso acionados ao mesmo tempo é uma situação
       impossível: trato isso como FALHA e bloqueio o sistema.
    6. Se o portão não confirmar a chegada no fim de curso dentro do tempo
       máximo de curso, também trato como FALHA e bloqueio o sistema.
    7. Uso o watchdog do ATmega328p: se o programa travar, o
       microcontrolador reinicia e volta ao estado seguro (motor parado e
       vermelho aceso).
    8. "Parar o motor", na maquete, significa desligar os pulsos do servo
       (detach), que é o equivalente a cortar a alimentação do motor do
       portão real.

  LIMITE IMPORTANTE DESTA MAQUETE
  -------------------------------
    Este programa é uma demonstração da LÓGICA. Na instalação real, a
    parada de emergência e o corta-luz não podem depender só de software:
    eles precisam cortar a alimentação do motor por hardware, através de
    uma interface de segurança (relé de segurança) com a categoria definida
    na apreciação de riscos (NR-12, item 12.5.2, alínea "a"). A instalação
    final precisa ser avaliada por profissional legalmente habilitado.

  LIGAÇÕES ELÉTRICAS (todas as entradas usam o pull-up interno)
  -------------------------------------------------------------
    Pino 2  - Parada de emergência: contato NF entre o pino e o GND.
              Contato fechado (normal) = LOW. Botão acionado OU fio rompido
              = HIGH = emergência. Escolhi o contato NF justamente para que
              um fio rompido seja tratado como emergência (falha segura).
    Pino 3  - Sinal do servo (portão). Servo alimentado por fonte EXTERNA
              de 5 V, com o GND da fonte ligado ao GND do Arduino.
    Pino 4  - Botão A (operador): contato NA entre o pino e o GND.
    Pino 5  - Sensor corta-luz: a saída do sensor deve LIGAR o pino ao GND
              quando o feixe está LIVRE (contato NF de relé, ou saída a
              transistor que conduz com o feixe livre). Feixe livre = LOW.
              Feixe interrompido, sensor sem alimentação ou fio rompido =
              HIGH = portão para (falha segura).
    Pino 6  - Fim de curso ABERTO (em cima): contato NA entre o pino e o
              GND, que fecha quando o portão chega em cima. Acionado = LOW.
    Pino 7  - Luz VERDE do semáforo: anodo no pino, catodo no resistor de
              ~220 ohms, resistor no GND.
    Pino 8  - Luz VERMELHA do semáforo: mesmo esquema da verde.
    Pino 9  - Fim de curso FECHADO (embaixo): contato NA entre o pino e o
              GND, que fecha quando o portão chega embaixo. Acionado = LOW.
              Nos fins de curso escolhi o contato NA (e não NF) porque, com
              NA, um fio rompido faz o fim de curso parecer NÃO acionado.
              Assim um defeito nunca faz o sistema acreditar que o portão
              está aberto: no pior caso o tempo de curso se esgota e o
              sistema bloqueia por falha.
    Pino 10 - Alto-falante passivo (100 ohms / 0,25 W) com resistor de
              100 ohms em série (OBRIGATÓRIO). Sem o resistor a corrente
              seria de cerca de 5 V / 100 ohms = 50 mA, acima do máximo
              absoluto de 40 mA do pino. Com o resistor fica em cerca de
              5 V / 200 ohms = 25 mA.
    Pino 12 - Botão B (motorista, cogumelo de pulso): contato NA entre o
              pino e o GND.
*/

// ---------- Bibliotecas ----------
#include <Servo.h>    // Biblioteca que gera os pulsos de controle do servo.
#include <avr/wdt.h>  // Biblioteca do watchdog do ATmega328p.

// ===========================================================================
// DEFINIÇÃO DOS PINOS
// ===========================================================================
// Usei "const uint8_t" porque os números dos pinos nunca mudam e cabem em
// um byte (0 a 255), o que economiza memória RAM do Arduino.
const uint8_t pinoEmergencia = 2;     // Parada de emergência (contato NF)
const uint8_t pinoServo = 3;          // Sinal do servo (portão)
const uint8_t pinoBotaoA = 4;         // Botão A: operador (abre/fecha/rearme)
const uint8_t pinoCortaLuz = 5;       // Sensor corta-luz junto ao portão
const uint8_t pinoFimAberto = 6;      // Fim de curso de portão ABERTO (em cima)
const uint8_t pinoVerde = 7;          // Luz verde do semáforo
const uint8_t pinoVermelho = 8;       // Luz vermelha do semáforo
const uint8_t pinoFimFechado = 9;     // Fim de curso de portão FECHADO (embaixo)
const uint8_t pinoBuzina = 10;        // Alto-falante passivo de aviso
const uint8_t pinoBotaoB = 12;        // Botão B: motorista (só pede fechamento)

// ===========================================================================
// AJUSTES DE TEMPO E DE MOVIMENTO
// ===========================================================================
// Ângulos do servo que representam as duas pontas do portão na maquete.
const int anguloAberto = 0;
const int anguloFechado = 180;

// Tempo, em milissegundos, que o servo espera entre um grau e o próximo.
// Mantive a velocidade definida por software, como no protótipo anterior.
//   Valores menores (ex.: 1 a 5)    -> movimento mais RÁPIDO
//   Valores maiores (ex.: 30 a 100) -> movimento mais LENTO
const unsigned long tempo = 15;

// Margem de tempo que somo ao tempo normal de curso antes de considerar
// que o portão não chegou ao fim de curso. Com tempo = 15 ms, o curso
// completo de 180 graus leva 180 x 15 = 2700 ms; somando a margem de
// 2000 ms, o limite fica em 4700 ms.
const unsigned long margemCurso = 2000;

// Tempo máximo de curso, calculado a partir dos valores acima.
const unsigned long tempoMaximoCurso = 180UL * tempo + margemCurso;

// Duração do aviso sonoro antes de qualquer movimento (3 segundos).
const unsigned long tempoAviso = 3000;

// Intervalo liga/desliga do bipe da buzina, em milissegundos.
const unsigned long intervaloBeep = 300;

// Frequência do tom da buzina, em Hz. O alto-falante é passivo, então
// preciso gerar uma onda com tone(); um simples HIGH/LOW só daria um estalo.
const unsigned int frequenciaBuzina = 2000;

// Intervalo do pisca da luz vermelha quando o sistema está BLOQUEADO
// (emergência ou falha). Escolhi o pisca para diferenciar visualmente o
// bloqueio do vermelho fixo de "portão fechado" ou "em movimento".
const unsigned long intervaloPiscaBloqueio = 250;

// Tempo que a leitura de um botão precisa ficar estável para eu
// considerar que ela é verdadeira (debounce).
const unsigned long tempoDebounce = 50;

// ===========================================================================
// ESTADOS DO SISTEMA
// ===========================================================================
// PARADO    -> portão parado (aberto, fechado ou no meio do curso);
//              os botões A e B estão liberados.
// AVISANDO  -> buzina apitando durante os 3 s que antecedem o movimento.
// MOVENDO   -> portão em movimento, buzina apitando.
// BLOQUEADO -> parada de emergência ou falha; motor parado, vermelho
//              piscando; só sai daqui com rearme no botão A.
enum Fase { PARADO, AVISANDO, MOVENDO, BLOQUEADO };
Fase fase = PARADO;

// Sentido do movimento pedido.
enum Sentido { ABRIR, FECHAR };
Sentido sentido = ABRIR;

// Motivo do bloqueio. Guardo o motivo para deixar o código mais claro e
// para facilitar uma futura indicação no painel.
enum MotivoBloqueio {
  SEM_BLOQUEIO,
  BLOQUEIO_EMERGENCIA,        // parada de emergência acionada
  BLOQUEIO_FINS_DE_CURSO,     // os dois fins de curso acionados juntos
  BLOQUEIO_TEMPO_DE_CURSO     // portão não confirmou a chegada a tempo
};
MotivoBloqueio motivoBloqueio = SEM_BLOQUEIO;

// ===========================================================================
// VARIÁVEIS DE MOVIMENTO
// ===========================================================================
Servo servoPortao;

int anguloAtual = anguloAberto;    // último ângulo que mandei para o servo
int anguloDestino = anguloAberto;  // ângulo para onde o portão está indo

// O servo de modelismo não informa a posição em que está. Por isso eu só
// considero o ângulo conhecido depois de ler um fim de curso, ou depois
// de ter movido o servo grau a grau a partir de um ângulo conhecido.
bool anguloConhecido = false;

unsigned long inicioAviso = 0;     // instante em que o aviso começou
unsigned long inicioCurso = 0;     // instante em que o movimento começou
unsigned long ultimoPasso = 0;     // instante do último grau movido

// Controle do bipe intermitente.
unsigned long ultimoBeep = 0;
bool buzinaSoando = false;

// ===========================================================================
// DEBOUNCE DOS BOTÕES A E B
// ===========================================================================
// O debounce anterior só olhava a borda de descida e um tempo mínimo entre
// apertos. Isso não filtrava o repique do contato na hora de SOLTAR o botão.
// Agora eu só aceito uma mudança de estado depois que a leitura ficou
// estável durante "tempoDebounce" milissegundos.
struct BotaoComDebounce {
  uint8_t pino;                        // pino em que o botão está ligado
  int leituraAnterior;                 // última leitura bruta do pino
  int estadoEstavel;                   // último estado confirmado
  unsigned long instanteUltimaMudanca; // quando a leitura bruta mudou
};

// Escrevi o protótipo da função logo depois da estrutura, de propósito:
// assim a IDE do Arduino não gera um protótipo automático antes da
// definição da estrutura, o que causaria erro de compilação.
bool detectarAperto(BotaoComDebounce &botao);

// Os dois botões começam soltos (HIGH, por causa do pull-up interno).
BotaoComDebounce botaoA = { pinoBotaoA, HIGH, HIGH, 0 };
BotaoComDebounce botaoB = { pinoBotaoB, HIGH, HIGH, 0 };

// Retorna true UMA única vez a cada aperto confirmado do botão.
// Precisa ser chamada em toda volta do loop(), mesmo quando o aperto vai
// ser ignorado, para o estado do botão continuar atualizado.
bool detectarAperto(BotaoComDebounce &botao) {
  int leitura = digitalRead(botao.pino);

  // Se a leitura bruta mudou, reinicio a contagem de estabilidade.
  if (leitura != botao.leituraAnterior) {
    botao.instanteUltimaMudanca = millis();
    botao.leituraAnterior = leitura;
  }

  // Se a leitura ficou estável pelo tempo de debounce e é diferente do
  // estado confirmado, aceito a mudança.
  if ((millis() - botao.instanteUltimaMudanca) >= tempoDebounce &&
      leitura != botao.estadoEstavel) {
    botao.estadoEstavel = leitura;

    // Só conto como "aperto" a passagem para LOW (botão apertado).
    // A passagem para HIGH (botão solto) só atualiza o estado.
    if (botao.estadoEstavel == LOW) {
      return true;
    }
  }
  return false;
}

// ===========================================================================
// LEITURA DOS SENSORES DE SEGURANÇA E DE POSIÇÃO
// ===========================================================================
// Nestas entradas eu NÃO uso debounce para entrar em segurança: qualquer
// leitura de perigo é atendida na hora. Um ruído pode causar uma parada
// desnecessária, mas nunca deixa de parar o portão.

// Contato NF: LOW = normal; HIGH = botão acionado ou fio rompido.
bool emergenciaAcionada() {
  return digitalRead(pinoEmergencia) == HIGH;
}

// LOW = feixe livre; HIGH = feixe interrompido, sensor desligado ou fio
// rompido.
bool feixeInterrompido() {
  return digitalRead(pinoCortaLuz) == HIGH;
}

// Contatos NA: LOW = fim de curso acionado.
bool portaoAberto() {
  return digitalRead(pinoFimAberto) == LOW;
}

bool portaoFechado() {
  return digitalRead(pinoFimFechado) == LOW;
}

// ===========================================================================
// CONTROLE DO MOTOR (SERVO)
// ===========================================================================
// Para o motor do portão. Na maquete, desligo os pulsos do servo, o que
// equivale a cortar a alimentação do motor real.
void pararMotor() {
  servoPortao.detach();
}

// Coloca o sistema em BLOQUEADO, parando o motor e silenciando a buzina.
void bloquear(MotivoBloqueio motivo) {
  pararMotor();
  noTone(pinoBuzina);
  buzinaSoando = false;
  motivoBloqueio = motivo;
  fase = BLOQUEADO;
}

// Pede um movimento. Ele só começa depois dos 3 s de aviso.
// Se o feixe do corta-luz estiver interrompido, recuso o pedido: não
// começo nem o aviso, porque pode haver alguém debaixo do portão.
void solicitarMovimento(Sentido novoSentido) {
  if (feixeInterrompido()) {
    return;
  }
  sentido = novoSentido;
  inicioAviso = millis();
  fase = AVISANDO;
}

// Começa o movimento de verdade, depois do aviso.
void iniciarCurso() {
  if (sentido == ABRIR) {
    anguloDestino = anguloAberto;
  } else {
    anguloDestino = anguloFechado;
  }

  if (anguloConhecido) {
    // Escrevo o ângulo atual ANTES do attach(). Assim o primeiro pulso que
    // o servo recebe é o da posição onde ele já está, e ele não dá um
    // salto. Conferi no código da biblioteca Servo que o write() antes do
    // attach() só guarda o valor e que o attach() passa a usar esse valor.
    servoPortao.write(anguloAtual);
  } else {
    // Limitação da maquete: sem saber o ângulo real, não tenho como andar
    // grau a grau. Mando o servo direto para o destino, e ele se move na
    // velocidade própria dele. A chegada continua sendo confirmada pelo
    // fim de curso e pelo tempo máximo de curso. No portão real, com motor
    // e contatores, essa limitação não existe: o motor simplesmente gira
    // até o fim de curso.
    anguloAtual = anguloDestino;
    servoPortao.write(anguloAtual);
  }

  servoPortao.attach(pinoServo);
  inicioCurso = millis();
  ultimoPasso = millis();
  fase = MOVENDO;
}

// Verifica se o portão chegou à ponta pedida, olhando o fim de curso
// (e não o ângulo do servo).
bool chegouAoDestino() {
  if (sentido == ABRIR) {
    return portaoAberto();
  }
  return portaoFechado();
}

// Move o servo um grau por vez, sem travar o programa (sem delay()).
void moverUmPasso() {
  if (anguloAtual == anguloDestino) {
    return;  // já mandei o último grau; agora só espero o fim de curso
  }
  if (millis() - ultimoPasso >= tempo) {
    if (anguloAtual < anguloDestino) {
      anguloAtual++;
    } else {
      anguloAtual--;
    }
    servoPortao.write(anguloAtual);
    ultimoPasso = millis();
  }
}

// ===========================================================================
// SINALIZAÇÃO (SEMÁFORO E BUZINA)
// ===========================================================================
void atualizarSemaforo() {
  if (fase == BLOQUEADO) {
    // Bloqueio: verde apagado e vermelho piscando.
    digitalWrite(pinoVerde, LOW);
    bool aceso = ((millis() / intervaloPiscaBloqueio) % 2) == 0;
    digitalWrite(pinoVermelho, aceso ? HIGH : LOW);
    return;
  }

  // Verde SOMENTE com o portão parado e o fim de curso de aberto
  // confirmado. Em qualquer outro caso (fechado, no meio do curso,
  // avisando ou se movendo), vermelho fixo.
  if (fase == PARADO && portaoAberto()) {
    digitalWrite(pinoVermelho, LOW);
    digitalWrite(pinoVerde, HIGH);
  } else {
    digitalWrite(pinoVerde, LOW);
    digitalWrite(pinoVermelho, HIGH);
  }
}

void atualizarBuzina() {
  if (fase == AVISANDO || fase == MOVENDO) {
    // Bipe intermitente: troca entre som e silêncio a cada intervaloBeep.
    if (millis() - ultimoBeep >= intervaloBeep) {
      buzinaSoando = !buzinaSoando;
      if (buzinaSoando) {
        tone(pinoBuzina, frequenciaBuzina);
      } else {
        noTone(pinoBuzina);
      }
      ultimoBeep = millis();
    }
  } else if (buzinaSoando) {
    // Fora do aviso e do movimento, a buzina fica em silêncio.
    noTone(pinoBuzina);
    buzinaSoando = false;
  }
}

// ===========================================================================
// SETUP
// ===========================================================================
void setup() {
  // Desligo o watchdog logo no início, porque ele pode continuar ativo
  // depois de um reinício causado por ele mesmo. Limpo também o registro
  // que indica o motivo do reinício (MCUSR), como orienta a documentação
  // da avr-libc para o watchdog.
  MCUSR = 0;
  wdt_disable();

  // Saídas.
  pinMode(pinoVerde, OUTPUT);
  pinMode(pinoVermelho, OUTPUT);
  pinMode(pinoBuzina, OUTPUT);

  // Estado seguro imediato: vermelho aceso, verde apagado, buzina muda.
  // Não chamo attach() aqui: o motor só é energizado quando há movimento.
  digitalWrite(pinoVerde, LOW);
  digitalWrite(pinoVermelho, HIGH);
  noTone(pinoBuzina);

  // Entradas, todas com o resistor de pull-up interno.
  pinMode(pinoEmergencia, INPUT_PULLUP);
  pinMode(pinoBotaoA, INPUT_PULLUP);
  pinMode(pinoBotaoB, INPUT_PULLUP);
  pinMode(pinoCortaLuz, INPUT_PULLUP);
  pinMode(pinoFimAberto, INPUT_PULLUP);
  pinMode(pinoFimFechado, INPUT_PULLUP);

  // Espero um pouco para as entradas estabilizarem depois do pull-up.
  delay(10);

  // Descubro a posição do portão pelos fins de curso.
  if (portaoAberto() && portaoFechado()) {
    bloquear(BLOQUEIO_FINS_DE_CURSO);
  } else if (portaoAberto()) {
    anguloAtual = anguloAberto;
    anguloConhecido = true;
    fase = PARADO;
  } else if (portaoFechado()) {
    anguloAtual = anguloFechado;
    anguloConhecido = true;
    fase = PARADO;
  } else {
    // Portão no meio do curso: não sei o ângulo. Fico PARADO, com o
    // vermelho aceso, esperando um comando no botão A (que manda abrir).
    anguloConhecido = false;
    fase = PARADO;
  }

  // A parada de emergência tem prioridade até sobre a leitura acima.
  if (emergenciaAcionada()) {
    bloquear(BLOQUEIO_EMERGENCIA);
  }

  // Ligo o watchdog com tempo de 2 segundos. O loop() leva bem menos que
  // isso por volta; se ele travar, o microcontrolador reinicia sozinho e
  // volta ao estado seguro acima.
  wdt_enable(WDTO_2S);
}

// ===========================================================================
// LOOP
// ===========================================================================
void loop() {
  // Aviso ao watchdog que o programa continua rodando normalmente.
  wdt_reset();

  // Leio os botões em toda volta, para o debounce funcionar sempre.
  bool apertouA = detectarAperto(botaoA);
  bool apertouB = detectarAperto(botaoB);

  // ---------- 1ª prioridade: parada de emergência ----------
  if (emergenciaAcionada() &&
      !(fase == BLOQUEADO && motivoBloqueio == BLOQUEIO_EMERGENCIA)) {
    bloquear(BLOQUEIO_EMERGENCIA);
  }

  // ---------- 2ª prioridade: os dois fins de curso juntos ----------
  if (fase != BLOQUEADO && portaoAberto() && portaoFechado()) {
    bloquear(BLOQUEIO_FINS_DE_CURSO);
  }

  // ---------- Máquina de estados ----------
  switch (fase) {

    case PARADO:
      if (apertouA) {
        // Botão A: se o portão está aberto, fecha; em qualquer outra
        // posição (fechado ou no meio do curso), abre.
        if (portaoAberto()) {
          solicitarMovimento(FECHAR);
        } else {
          solicitarMovimento(ABRIR);
        }
      } else if (apertouB) {
        // Botão B (motorista): só pede o fechamento. Se o portão já está
        // fechado, não faz nada.
        if (!portaoFechado()) {
          solicitarMovimento(FECHAR);
        }
      }
      break;

    case AVISANDO:
      if (feixeInterrompido()) {
        // Alguém entrou no feixe durante o aviso: cancelo o movimento
        // antes mesmo de ele começar.
        fase = PARADO;
      } else if (millis() - inicioAviso >= tempoAviso) {
        iniciarCurso();
      }
      break;

    case MOVENDO:
      if (feixeInterrompido()) {
        // Corta-luz: paro o portão onde ele estiver e NÃO retomo sozinho.
        // O ângulo continua conhecido, porque eu vinha movendo grau a grau.
        pararMotor();
        fase = PARADO;
      } else if (chegouAoDestino()) {
        // O fim de curso confirmou a chegada: paro o motor.
        pararMotor();
        anguloConhecido = true;
        fase = PARADO;
      } else if (millis() - inicioCurso >= tempoMaximoCurso) {
        // O tempo de curso se esgotou sem confirmação do fim de curso.
        bloquear(BLOQUEIO_TEMPO_DE_CURSO);
      } else {
        moverUmPasso();
      }
      break;

    case BLOQUEADO:
      // Rearme manual: só aceito o botão A se a causa do bloqueio já foi
      // eliminada (emergência destravada e fins de curso coerentes).
      // O rearme NÃO move o portão: ele apenas volta para PARADO, e um
      // movimento só acontece com um novo comando.
      if (apertouA && !emergenciaAcionada() &&
          !(portaoAberto() && portaoFechado())) {
        motivoBloqueio = SEM_BLOQUEIO;
        // Depois de uma emergência ou de uma falha eu só confio no ângulo
        // se um fim de curso estiver acionado.
        if (portaoAberto()) {
          anguloAtual = anguloAberto;
          anguloConhecido = true;
        } else if (portaoFechado()) {
          anguloAtual = anguloFechado;
          anguloConhecido = true;
        }
        // No meio do curso mantenho o último ângulo enviado ao servo,
        // porque o portão parou ali. Se alguém o mover com a mão, o servo
        // volta para esse ângulo no próximo movimento.
        fase = PARADO;
      }
      break;
  }

  // ---------- Saídas ----------
  atualizarSemaforo();
  atualizarBuzina();
}
