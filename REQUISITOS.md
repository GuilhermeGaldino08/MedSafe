# Documento de Requisitos — MedSafe

**Instituição:** Escola Senai Paulo Antônio Skaf  
**Curso:** Técnico em Desenvolvimento de Sistemas  
**Projeto:** Sistema IoT com ESP32, API e AWS (São Paulo – 2026)  
**Integrantes:** Arthur Quintella, Caio Henrique Oliveira, Giselly Gomes, Guilherme Galdino e Pietro  

---

## 1. Problema e Contexto

Muitas pessoas que fazem uso contínuo de medicamentos armazenados em temperatura ambiente guardam os remédios em caixas comuns ou gavetas sujeitas a calor e umidade excessivos (como armários de cozinha e banheiros). Como essas caixas não possuem monitoramento nem alertas, o usuário corre o risco de consumir medicamentos que perderam a eficácia ou sofrer prejuízo financeiro ao precisar descartá-los. Além disso, os dispositivos conectados existentes costumam depender de aplicativos e configurações complexas para o usuário final.

O **MedSafe** resolve esse problema por meio de uma caixa organizadora inteligente que monitora continuamente temperatura, umidade e abertura da tampa, exibe as informações em um visor LCD externo, emite alertas visuais e sonoros e envia telemetria para a nuvem AWS.

---

## 2. Partes Interessadas (Atores)

| Papel | Perfil Exemplo | Responsabilidades e Interação com o Sistema |
| :--- | :--- | :--- |
| **Usuário Primário (Paciente)** | Dona Helena, 64 anos (uso doméstico) | Organiza os medicamentos, consulta o visor LCD, silencia o alarme sonoro e confirma a dose no botão baixo e seleciona intervalos padrão (6h, 8h, 12h ou 24h) no botão cima, sem depender de smartphone. |
| **Usuário Secundário (Cuidador / Profissional de Saúde)** | Enfermeira Luana, 32 anos | Acompanha remotamente o histórico de temperatura e umidade gravado no Amazon DynamoDB e configura intervalos de exceção (ex.: 2h ou 3h) à distância via AWS IoT Core. |
| **Equipe de Desenvolvimento / Manutenção** | Integrantes do grupo | Responsável pela montagem do hardware, desenvolvimento do firmware em C++ (PlatformIO), configuração da AWS (IoT Core, IoT Rule e DynamoDB) e manutenção do repositório. |

---

## 3. Lista de Materiais e Tecnologias

* **Microcontrolador:** ESP32.
* **Sensores:** Sensor de temperatura e umidade DHT22 e Sensor Magnético (Reed Switch).
* **Atuadores e Interface:** Display LCD 20x4 com módulo I2C (`0x27`), LED verde, LED vermelho, buzzer ativo e 2 botões tácteis.
* **Estrutura Física:** Caixa organizadora.
* **APIs Externas (HTTP/JSON):** Open-Meteo (clima externo em tempo real) e Time.now (data e hora oficial).
* **Nuvem e Comunicação:** Protocolo MQTT (porta 8883), AWS IoT Core, Regra do AWS IoT (IoT Rule) e Amazon DynamoDB.
* **Desenvolvimento:** PlatformIO / VS Code (C++), bibliotecas `ConectividadeESP32`, `Botao`, `LiquidCrystal_I2C`, `ArduinoJson`, `PubSubClient`, `DHT sensor library`, Git e GitHub.

---

## 4. Regras de Negócio (RN)

| ID | Nome | Descrição |
| :--- | :--- | :--- |
| **RN01** | Faixa de temperatura ideal | A temperatura interna da caixa deve permanecer entre **15 °C e 30 °C**; leituras fora dessa faixa disparam estado de alerta térmico. |
| **RN02** | Faixa de umidade ideal | A umidade relativa interna deve permanecer **abaixo de 70%**; valores iguais ou superiores caracterizam risco de umidade excessiva. |
| **RN03** | Alerta inteligente preventivo | Caso a temperatura externa obtida via API Open-Meteo seja superior a **30 °C** e a temperatura interna atinja **24 °C** ou mais, o sistema deve disparar um alerta preventivo. |
| **RN04** | Hierarquia de configuração de alarmes | Os intervalos usuais (**6h, 8h, 12h e 24h**) são configuráveis localmente pelos botões da caixa, enquanto intervalos específicos de exceção (ex.: 2h ou 3h) são definidos remotamente pela AWS. |

---

## 5. Requisitos Funcionais (RF)

| ID | Nome | Descrição |
| :--- | :--- | :--- |
| **RF01** | Monitoramento de temperatura e umidade interna | O sistema deve ler continuamente a temperatura e a umidade internas por meio do sensor DHT22. |
| **RF02** | Detecção de abertura da tampa | O sistema deve detectar o estado da tampa (aberta ou fechada) por meio do sensor magnético, acionando o alerta caso permaneça aberta por mais de **60 segundos**. |
| **RF03** | Consulta climática externa | O sistema deve consultar periodicamente a API Open-Meteo via HTTP para obter a temperatura e a umidade externas da localidade. |
| **RF04** | Exibição de dados no display LCD | O sistema deve exibir no display LCD as leituras internas, os dados climáticos da API, o próximo alarme programado e o status da conexão Wi-Fi/AWS. |
| **RF05** | Navegação e configuração local de alarmes | O sistema deve permitir alternar telas de visualização e selecionar intervalos padrão de alarme (6h, 8h, 12h ou 24h) por meio do botão cima. |
| **RF06** | Sinalização visual e sonora de status e alertas | O sistema deve manter o LED verde aceso em condições estáveis e acionar o LED vermelho piscando junto com o buzzer em casos de anomalia ambiental, tampa aberta ou horário de medicação. |
| **RF07** | Silenciamento de alarme | O sistema deve silenciar o buzzer e registrar a confirmação da dose ao pressionar o botão baixo, mantendo o alerta visual caso a condição de temperatura ou umidade permaneça fora do padrão. |
| **RF08** | Envio de telemetria e persistência na nuvem | O sistema deve publicar via protocolo MQTT no AWS IoT Core a telemetria contendo sensores, dados da API e *timestamp*, gravando os registros no Amazon DynamoDB através de uma Regra do IoT. |
| **RF09** | Configuração remota de alarmes de exceção | O sistema deve receber configurações remotas de intervalos personalizados de alarme via AWS IoT Core (tópico `/comando`, com confirmação em `/resposta`), atualizando o agendamento no dispositivo. |

---

## 6. Requisitos Não Funcionais (RNF)

| ID | Nome | Descrição |
| :--- | :--- | :--- |
| **RNF01** | Isolamento físico | O compartimento destinado ao ESP32, fonte e fiação deve ser fisicamente isolado das repartições de medicamentos. |
| **RNF02** | Latência de comunicação | As mensagens MQTT publicadas pelo dispositivo devem chegar ao AWS IoT Core e ser gravadas no DynamoDB em menos de **2 segundos** em condições normais de rede. |
| **RNF03** | Segurança de credenciais | Os certificados digitais (`data/certs/`) e chaves/credenciais da AWS devem ser isolados em arquivo local protegido (`include/confidencial.h`), sendo proibida sua publicação no repositório GitHub. |
| **RNF04** | Tolerância a falhas e resposta não-bloqueante | Em caso de queda de internet, indisponibilidade da API ou desconexão do sensor, o monitoramento local (DHT22, LEDs, LCD 20x4, buzzer e alarmes) deve continuar operando normalmente sem travar a resposta dos botões, exibindo aviso no visor. |
| **RNF05** | Usabilidade | A interface física deve garantir leitura nítida no LCD 20x4 e operação completa das rotinas diárias com apenas 2 botões, sem exigir conhecimento técnico do usuário final. |

---

## 7. Histórias de Usuário (HU)

| ID | História de Usuário | Critérios de Aceitação |
| :--- | :--- | :--- |
| **HU01** | Como Paciente (Dona Helena), quero ver temperatura/umidade internas e externas no visor LCD e receber alertas se o ambiente sair do ideal ou a tampa ficar aberta, para manter meus remédios conservados. | • Exibir dados internos (DHT22) e externos (Open-Meteo) no LCD.<br>• Manter LED verde aceso entre 15 °C e 30 °C e umidade < 70%.<br>• Piscar LED vermelho e tocar buzzer fora da faixa ou tampa aberta > 60s. |
| **HU02** | Como Paciente (Dona Helena), quero configurar horários padrão (6h, 8h, 12h, 24h) no botão cima e silenciar o alarme no botão baixo, para controlar minhas doses sem usar celular. | • Botão cima alterna telas do LCD e seleciona intervalos de 6h, 8h, 12h ou 24h.<br>• No horário da dose, buzzer toca, LED vermelho pisca e LCD exibe alerta.<br>• Botão baixo silencia o buzzer e reinicia a contagem da próxima dose. |
| **HU03** | Como Cuidadora (Enfermeira Luana), quero que o dispositivo envie as leituras e o horário oficial para a nuvem, para acompanhar o histórico de conservação dos medicamentos. | • ESP32 sincroniza hora via NTP e publica payload JSON via MQTT no AWS IoT Core.<br>• Regra do AWS IoT grava os registros no Amazon DynamoDB em menos de 2s. |
| **HU04** | Como Cuidadora (Enfermeira Luana), quero programar intervalos de exceção (2h ou 3h) remotamente pela AWS, para ajustar tratamentos temporários sem intervenção do paciente. | • Ao publicar no tópico `/comando` na AWS, o ESP32 recebe via MQTT, atualiza o próximo alarme no LCD e responde em `/resposta`. |

---