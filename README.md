# Sistema de Segurança e Controle de Doca de Caminhões

*English version below.*

Eu, Kleber, desenvolvo este projeto para uma doca de carga de caminhões. O sistema tem um semáforo (vermelho e verde), um portão de lona industrial enrolável, uma sirene de aviso, um botão de comando externo para o motorista, uma parada de emergência, um sensor corta-luz junto ao portão e fins de curso que informam a posição do portão.

A instalação real será feita com **CLP**, com botão de emergência e relé de segurança de emergência no circuito de comando. O código em C++ com Arduino Uno deste repositório é **somente para a maquete de demonstração**: com ele eu mostro e valido a lógica de operação que depois vou implementar no CLP.

## Do protótipo à produção

Comecei o projeto em escala reduzida de propósito. Na maquete, dois LEDs representam o semáforo, um servo motor representa o portão e um alto-falante pequeno representa a sirene. Com esse hardware barato eu testo toda a lógica (aviso antes do movimento, intertravamentos, paradas de segurança) antes de mexer com motor, contatores e tensões reais.

A justificativa técnica e de segurança da instalação real, com a fundamentação na NR-12 e a comparação que me levou a escolher o CLP, está em [`docs/Proposta_Tecnica_Doca_NR12.pdf`](docs/Proposta_Tecnica_Doca_NR12.pdf). Esse documento ainda precisa ser revisado. Os pontos estão em [Próximos passos](#próximos-passos).

## Revisão de segurança desta versão

Revisei a maquete e corrigi os seguintes pontos:

| Problema que encontrei | O que fiz |
|---|---|
| O botão do motorista era descrito como "botão de emergência", mas servia para **iniciar** o fechamento. A NR-12, no item 12.6.1.1, diz que dispositivos de parada de emergência não devem ser usados como dispositivos de partida ou de acionamento. | O botão do motorista passou a ser um **botão cogumelo de pulso**, só de comando. Ele não pode ter a aparência de parada de emergência (cogumelo vermelho sobre fundo amarelo). |
| Não havia parada de emergência. | Incluí uma parada de emergência com contato NF e trava. Ela prevalece sobre todos os comandos (NR-12, 12.6.3 "d") e exige rearme manual (NR-12, 12.6.8). O rearme não move o portão. |
| Nada parava o portão no meio do curso. | Incluí um **sensor corta-luz** junto ao portão. Com o feixe interrompido, o portão para, tanto no fechamento quanto na abertura, e não volta a se mover sozinho. |
| A posição do portão era presumida pelo programa, sem medir. | Incluí **dois fins de curso**, um para portão aberto (em cima) e outro para portão fechado (embaixo). Podem ser mecânicos ou magnéticos (reed switch). |
| O verde acendia no início da abertura, com o portão ainda em movimento. | O verde só acende com o portão parado e o fim de curso de aberto confirmado. |
| O debounce não filtrava o repique do botão ao ser solto. | Troquei por um debounce que só aceita a leitura depois de 50 ms estável. |
| O alto-falante podia ser ligado sem resistor (cerca de 50 mA, acima dos 40 mA máximos do pino). | O resistor de 100 Ω em série passou a ser obrigatório (cerca de 25 mA). |
| Um travamento do programa deixaria as saídas no último estado. | Liguei o watchdog do ATmega328p (2 s). Se o programa travar, a placa reinicia em estado seguro. |

## Como o sistema funciona

### Estados

| Estado | O que acontece |
|---|---|
| `PARADO` | Portão parado (aberto, fechado ou no meio do curso). Botões A e B liberados. |
| `AVISANDO` | Buzina intermitente durante 3 s. O portão ainda não se move. |
| `MOVENDO` | Portão em movimento, com a buzina intermitente, até o fim de curso confirmar a chegada. |
| `BLOQUEADO` | Emergência ou falha. Motor parado, vermelho piscando. Só sai com rearme no botão A. |

### Comandos

- **Botão A (operador, interno):** com o portão aberto, fecha. Em qualquer outra posição, abre. Também é o botão de rearme.
- **Botão B (motorista, externo, cogumelo de pulso):** só pede o fechamento. Com o portão já fechado, não faz nada.
- Durante o aviso e o movimento, os botões A e B não iniciam outro movimento. A parada de emergência e o corta-luz valem o tempo todo.

### Sinalização

| Situação | Verde | Vermelho | Buzina |
|---|:---:|:---:|:---:|
| Parado com o fim de curso de aberto confirmado | aceso | apagado | muda |
| Parado fechado ou no meio do curso | apagado | aceso | muda |
| Aviso de 3 s e movimento (abrindo ou fechando) | apagado | aceso | intermitente |
| Bloqueado (emergência ou falha) | apagado | piscando | muda |

### Paradas e falhas

- **Parada de emergência:** para o motor na hora e bloqueia. Para rearmar, destravo o botão de emergência e aperto o botão A. O portão continua parado até um novo comando.
- **Corta-luz:** se o feixe for interrompido durante o aviso, cancelo o movimento. Se for interrompido durante o movimento, paro o portão onde ele estiver. Com o feixe interrompido, nenhum movimento começa. Quando o feixe volta, o portão só se move com um novo comando.
- **Dois fins de curso acionados juntos:** é uma situação impossível, então trato como falha e bloqueio.
- **Tempo máximo de curso:** se o fim de curso não confirmar a chegada em até 180 × `tempo` + 2000 ms (4,7 s com `tempo = 15`), trato como falha e bloqueio.
- **Ao ligar:** leio os fins de curso. Se o portão não estiver em nenhuma ponta, ele fica parado com o vermelho aceso até eu apertar o botão A, que manda abrir.

## Maquete: componentes

| Componente | Observação |
|---|---|
| Arduino Uno | ATmega328p |
| 2 LEDs (verde e vermelho) | Com resistor de ~220 Ω cada |
| Servo motor | Representa o portão. Alimentado por fonte **externa** de 5 V |
| Alto-falante passivo 100 Ω / 0,25 W | Com resistor de 100 Ω em série (obrigatório) |
| Botão A | Push button NA |
| Botão B | Botão cogumelo de pulso NA (não é emergência) |
| Parada de emergência | Botão de emergência com contato **NF** e trava |
| Sensor corta-luz | Saída que liga o pino ao GND com o feixe **livre** |
| 2 fins de curso | Mecânicos ou reed switch, contato **NA** |

## Pinagem e ligações

Todas as entradas usam o pull-up interno do Arduino, então nenhuma precisa de resistor externo.

| Pino | Componente | Ligação | Leitura |
|:---:|---|---|---|
| 2 | Parada de emergência | Contato NF entre o pino e o GND | LOW = normal. HIGH = acionada **ou fio rompido** |
| 3 | Servo (sinal) | Sinal no pino. Alimentação pela fonte externa de 5 V, com GND comum ao Arduino | — |
| 4 | Botão A | Contato NA entre o pino e o GND | LOW = apertado |
| 5 | Corta-luz | Saída do sensor entre o pino e o GND, conduzindo com o feixe livre | LOW = livre. HIGH = interrompido, sensor desligado **ou fio rompido** |
| 6 | Fim de curso ABERTO (em cima) | Contato NA entre o pino e o GND | LOW = portão aberto |
| 7 | LED verde | Anodo no pino, catodo no resistor, resistor no GND | — |
| 8 | LED vermelho | Igual ao verde | — |
| 9 | Fim de curso FECHADO (embaixo) | Contato NA entre o pino e o GND | LOW = portão fechado |
| 10 | Alto-falante | Pino, resistor de 100 Ω, alto-falante, GND | — |
| 12 | Botão B | Contato NA entre o pino e o GND | LOW = apertado |

Escolhi essas ligações para que defeitos levem ao lado seguro:

- **Emergência e corta-luz** usam contato que fica fechado na condição normal. Um fio rompido aparece como emergência ou como feixe interrompido, e o portão para.
- **Fins de curso** usam contato NA. Um fio rompido faz o fim de curso parecer não acionado. Assim um defeito nunca faz o sistema acreditar que o portão está aberto e acender o verde. No pior caso, o tempo de curso se esgota e o sistema bloqueia.

## Ajustes no código

| Constante | Padrão | Função |
|---|---|---|
| `tempo` | 15 ms | Tempo entre cada grau do servo (menor = mais rápido) |
| `tempoAviso` | 3000 ms | Duração do aviso antes do movimento |
| `margemCurso` | 2000 ms | Folga somada ao tempo normal de curso antes de considerar falha |
| `intervaloBeep` | 300 ms | Ritmo do bipe |
| `frequenciaBuzina` | 2000 Hz | Tom da buzina |
| `intervaloPiscaBloqueio` | 250 ms | Pisca do vermelho no bloqueio |
| `tempoDebounce` | 50 ms | Tempo de estabilidade dos botões |

## Como usar

1. Monto o circuito conforme a tabela de pinagem.
2. Abro o `Projeto_Doca.ino` na IDE do Arduino. O `code.txt` é uma cópia do mesmo código em texto.
3. Seleciono a placa **Arduino Uno** e a porta serial e faço o upload.
4. Testo, nesta ordem, com o portão da maquete aberto: fechar com o botão A, abrir com o botão A, fechar com o botão B, interromper o corta-luz no meio do curso, acionar a emergência no meio do curso e rearmar.

Já montei a maquete com o botão cogumelo de pulso, a parada de emergência, a cortina de luz e os dois fins de curso, testei todas essas funções de segurança e o teste foi aprovado. O código compila para o Arduino Uno (cerca de 5,8 kB de programa e 294 bytes de RAM). Se a pinagem da sua montagem for diferente, basta ajustar as constantes de pinos no início do código.

## Limitações da maquete

- **Na maquete, a emergência e o corta-luz são tratados pelo programa do Arduino, apenas para demonstração.** No sistema real com CLP, a emergência terá circuito de segurança próprio, com relé de segurança de emergência que corta a alimentação do motor independentemente do programa, com a categoria definida na apreciação de riscos (NR-12, 12.5.2 "a").
- O servo de modelismo não informa a posição em que está. Se a placa ligar com o portão no meio do curso, o primeiro movimento leva o servo direto para a ponta na velocidade própria dele. No portão real, com motor e fins de curso, essa limitação não existe.
- Depois de uma parada no meio do curso, o servo volta ao último ângulo que recebeu. Se alguém mover o portão da maquete com a mão, ele volta para esse ângulo no próximo movimento.

## Próximos passos

- [x] Montar na maquete o botão cogumelo de pulso, a parada de emergência, a cortina de luz e os dois fins de curso, e testar as funções de segurança (teste aprovado).
- [ ] Revisar a `Proposta_Tecnica_Doca_NR12`: trocar o "botão de emergência" do motorista por botão de comando de pulso, incluir a parada de emergência, o corta-luz e os fins de curso, e atualizar a numeração dos itens da NR-12 (o texto atual usa 12.56–12.58 e 12.122–12.124; na redação da Portaria SEPRT nº 916/2019, os assuntos estão nas seções 12.6 e 12.12).
- [ ] Passar a lógica validada na maquete para o CLP e definir o motor do portão e o circuito de força (contatores intertravados para subir e descer, proteção do motor, relé de segurança de emergência).
- [ ] Submeter a instalação final à avaliação de profissional legalmente habilitado em segurança do trabalho.

---

# Truck Dock Safety & Control System

I, Kleber, am developing this project for a truck loading dock. The system has a traffic light (red and green), an industrial roll-up canvas gate, a warning siren, an external command button for the driver, an emergency stop, a light-curtain sensor at the gate and limit switches that report the gate's position.

The real installation will use a **PLC**, with an emergency stop button and an emergency safety relay in the control circuit. The C++ Arduino Uno code in this repository is **only for the demonstration scale model**: I use it to show and validate the operating logic that I will later implement on the PLC.

## From prototype to production

I deliberately started at small scale. In the model, two LEDs stand in for the traffic light, a servo for the gate and a small speaker for the siren. With cheap hardware I test the whole logic (warning before movement, interlocks, safety stops) before working with a real motor, contactors and mains voltage.

The technical and safety justification for the real installation, including the NR-12 (Brazilian machinery safety regulation) basis and the comparison that led me to choose the PLC, is in [`docs/Proposta_Tecnica_Doca_NR12.pdf`](docs/Proposta_Tecnica_Doca_NR12.pdf). That document still needs the revision listed under [Next steps](#next-steps).

## Safety review in this version

| Problem I found | What I did |
|---|---|
| The driver's button was described as an "emergency button" but was used to **start** the closing. NR-12 item 12.6.1.1 says emergency stop devices must not be used as start or actuation devices. | The driver's button is now a **momentary mushroom-head command button**. It must not look like an emergency stop (red mushroom on a yellow background). |
| There was no emergency stop. | I added an emergency stop with an NC contact and latching head. It overrides every command (NR-12, 12.6.3 "d") and requires a manual reset (NR-12, 12.6.8). The reset does not move the gate. |
| Nothing stopped the gate mid-travel. | I added a **light-curtain sensor** at the gate. When the beam is broken, the gate stops, both while closing and while opening, and does not restart by itself. |
| The program assumed the gate position without measuring it. | I added **two limit switches**, gate open (top) and gate closed (bottom). They can be mechanical or magnetic (reed switch). |
| Green turned on at the start of opening, with the gate still moving. | Green only turns on with the gate stopped and the open limit switch confirmed. |
| The debounce did not filter the bounce when a button was released. | I replaced it with a debounce that only accepts a reading after it has been stable for 50 ms. |
| The speaker could be wired without a resistor (about 50 mA, above the pin's 40 mA absolute maximum). | The 100 Ω series resistor is now mandatory (about 25 mA). |
| A program hang would leave the outputs in their last state. | I enabled the ATmega328p watchdog (2 s). If the program hangs, the board resets into a safe state. |

## How it works

| State | What happens |
|---|---|
| `PARADO` (idle) | Gate stopped (open, closed or mid-travel). Buttons A and B are active. |
| `AVISANDO` (warning) | Intermittent beep for 3 s. The gate does not move yet. |
| `MOVENDO` (moving) | Gate moving with intermittent beep until the limit switch confirms arrival. |
| `BLOQUEADO` (locked out) | Emergency stop or fault. Motor stopped, red light blinking. Leaves only through a reset on button A. |

- **Button A (operator, inside):** closes the gate when it is open; opens it from any other position. It is also the reset button.
- **Button B (driver, outside, momentary mushroom):** only requests closing. Does nothing if the gate is already closed.
- **Green** only with the gate stopped and the open limit switch confirmed. **Red** steady in every other normal situation, including while opening. **Red blinking** when locked out.
- **Light curtain:** a broken beam cancels the warning phase, stops the gate mid-travel and blocks any new movement. When the beam clears, the gate only moves on a new command.
- **Faults:** both limit switches active at once, or no arrival confirmation within 180 × `tempo` + 2000 ms (4.7 s with `tempo = 15`), lock the system out.
- **At power-up:** I read the limit switches. If the gate is at neither end, it stays stopped with red on until button A is pressed, which opens it.

## Pinout

All inputs use the Arduino's internal pull-up.

| Pin | Component | Wiring | Reading |
|:---:|---|---|---|
| 2 | Emergency stop | NC contact between pin and GND | LOW = normal. HIGH = pressed **or broken wire** |
| 3 | Servo signal | External 5 V supply, GND shared with the Arduino | — |
| 4 | Button A | NO contact between pin and GND | LOW = pressed |
| 5 | Light curtain | Sensor output between pin and GND, conducting while the beam is clear | LOW = clear. HIGH = broken beam, sensor unpowered **or broken wire** |
| 6 | Limit switch OPEN (top) | NO contact between pin and GND | LOW = gate open |
| 7 | Green LED | Anode to pin, cathode through ~220 Ω to GND | — |
| 8 | Red LED | Same as green | — |
| 9 | Limit switch CLOSED (bottom) | NO contact between pin and GND | LOW = gate closed |
| 10 | Passive speaker 100 Ω / 0.25 W | Pin, 100 Ω resistor, speaker, GND | — |
| 12 | Button B | NO contact between pin and GND | LOW = pressed |

I chose this wiring so that faults fail to the safe side. A broken wire on the emergency stop or light curtain stops the gate. A broken wire on a limit switch makes it read as not reached, so the system never believes the gate is open by mistake. In the worst case the travel timeout locks it out.

## Model limitations

- **In the model, the emergency stop and the light curtain are handled by the Arduino program, for demonstration only.** In the real PLC system, the emergency stop will have its own safety circuit, with an emergency safety relay that cuts the motor power independently of the program, in the category defined by the risk assessment (NR-12, 12.5.2 "a").
- A hobby servo does not report its position. If the board powers up with the gate mid-travel, the first movement sends the servo straight to the end at its own speed. A real motor with limit switches does not have this limitation.
- I have already built the model with the momentary mushroom button, the emergency stop, the light curtain and both limit switches, tested all these safety functions, and the test passed. The code compiles for the Arduino Uno (about 5.8 kB of flash and 294 bytes of RAM). If your wiring uses different pins, adjust the pin constants at the top of the code.

## Next steps

- [x] Build the model with the momentary mushroom button, the emergency stop, the light curtain and both limit switches, and test the safety functions (test passed).
- [ ] Revise `Proposta_Tecnica_Doca_NR12`: replace the driver's "emergency button" with a momentary command button, add the emergency stop, light curtain and limit switches, and update the NR-12 item numbers (the current text cites 12.56–12.58 and 12.122–12.124; under Portaria SEPRT nº 916/2019 these topics are in sections 12.6 and 12.12).
- [ ] Port the logic validated on the model to the PLC and define the gate motor and the power circuit (interlocked up/down contactors, motor protection, emergency safety relay).
- [ ] Have the final installation assessed by a legally qualified occupational safety professional.
