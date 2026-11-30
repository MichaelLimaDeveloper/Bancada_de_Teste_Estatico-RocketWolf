# 🚀 Bancada de Teste Estático — RocketWolf

Sistema integrado de hardware (PCB dedicada), firmware embarcado e software de telemetria web desenvolvido pela equipe de foguetemodelismo experimental **RocketWolf** (CEFET/RJ) para ensaios estáticos de motores-foguete a propelente sólido.

---

## 🎯 Objetivo do Projeto

O principal objetivo desta bancada é validar o desempenho propulsivo de motores-foguete antes dos lançamentos em campo (como na competição LASC). Através da aquisição de dados em alta taxa de amostragem, o sistema permite:

* **Levantar a curva de Empuxo ($N$) $\times$ Tempo ($s$):** Essencial para calcular o impulso total, empuxo médio, empuxo máximo (pico) e tempo de queima do motor.
* **Garantir segurança operacional:** Permitir o monitoramento remoto via telemetria sem fio e armazenamento redundante local.
* **Calibrar simulações:** Comparar os dados reais obtidos na queima com as projeções teóricas feitas em softwares de simulação (como OpenRocket e Ansys).

---

## 🛠️ Arquitetura de Hardware e PCB

A eletrônica embarcada foi projetada em uma PCB dupla-face dedicada (`120 mm x 100 mm`) para suportar vibrações e garantir integridade de sinal durante os disparos estáticos:

* **Microcontrolador:** ESP32 DevKit V1 responsável pelo processamento, comunicação serial/sem fio e gerenciamento dos periféricos.
* **Aquisição de Força:** Módulo amplificador **HX711** acoplado à célula de carga estrutural para medição precisa do empuxo axial.
* **Armazenamento Redundante:** Módulo **MicroSD** via barramento SPI para gravação local contínua de todos os dados brutos, prevenindo perdas em caso de falha de comunicação.
* **Telemetria Sem Fio:** Módulo transceptor **LoRa Ra-01** para transmissão de dados à distância com segurança.
* **Sensores Auxiliares:** Suporte integrado para unidade inercial e barômetro (**GY-91** - MPU9250 + BMP280) para monitoramento de vibração, temperatura e pressão ambiente.
* **Alimentação:** Entrada para bateria externa com chave seletora (`EG1218S`), regulagem de tensão via conversor step-down **LM2596** e LED indicador de energia.

### Esquema Elétrico e Layout da PCB

| Esquemático do Circuito | Top Layer (Camada Superior) | Bottom Layer (Camada Inferior) |
| :---: | :---: | :---: |
| ![Esquemático](images/esquematico.png) | ![PCB Top Layer](images/pcb_top_layer.png) | ![PCB Bottom Layer](images/pcb_bottom_layer.png) |

---

## 💻 Software de Telemetria e Análise (Interface Web)

O sistema conta com uma aplicação web responsiva (HTML/JS/CSS) executada diretamente no navegador via **Web Serial API** ou carregamento de arquivos `.txt` extraídos do cartão SD.

### Funcionalidades Principais:
* **Versão Padrão (`Força × Tempo`):** Focada na curva de empuxo em tempo real, exibindo métricas instantâneas de Força Atual, Força Máxima (Pico), Força Média, Duração da queima e Total de Amostras.
* **Versão Advanced (`Multi-sensores`):** Painel completo que integra simultaneamente os gráficos de **Força ($N$)**, **Pressão Barométrica ($hPa$) / Altitude ($m$)** e **Aceleração nos eixos X, Y e Z ($g$)**.
* **Terminal Serial Integrado:** Permite enviar comandos de tara (`t`), recalibração (`r` / `c`) e salvar fatores de calibração diretamente na memória EEPROM do ESP32.
* **Exportação de Dados:** Geração rápida de relatórios em **PDF** e planilhas **CSV** para pós-processamento.

### Capturas de Tela da Aplicação

**Modo Padrão — Curva de Empuxo e Calibração Serial:**
![App Padrão](images/exemplo%20app%20padrao.png)

**Modo Padrão — Análise de Disparo Completo:**
![App no PC](images/exemplo%20do%20app%20no%20pc.png)

**Modo Advanced — Telemetria Completa (Força, Barômetro e Acelerômetro):**
![App Advanced](images/exemplo%20app%20advanced.jpg)

---

## 🔥 Ensaios Estáticos em Campo

Registros de disparos estáticos realizados com a estrutura mecânica da bancada em testes de queima de motores experimentais:

| Teste Estático — Estrutura e Queima | Teste Estático — Ensaio em Trincheira |
| :---: | :---: |
| ![Teste Estático 1](images/image_7d24ae.png) | ![Teste Estático 2](images/image_7d2523.jpg.png) |

---

## 👥 Autores e Menções

Este projeto foi desenvolvido com a colaboração dos seguintes membros da equipe **RocketWolf**:

* **Michael Lima**
* **Pedro Henrique Themoteo**
* **Nathan Deodato**
* **Luis Otávio Erthal**
* **Henrique Fabricio Vitral**
* **Pedro Felix Pereira**
