# Amparo Família

Protótipo do TCC de Eletroeletrônica para acompanhar leituras do ESP32 por Bluetooth Low Energy (BLE).

## Abrir o site

O site é estático: abra `index.html` em um navegador compatível. Para usar BLE, publique em HTTPS e use Chrome ou Edge. O endereço planejado no GitHub Pages é:

`https://yungdeep.github.io/tcc-EletroEletronica/`

## Acesso simples

A tela inicial pede apenas um nome para abrir o painel. O nome fica somente na sessão desta aba. Este login é uma forma de organizar a entrada; ele não protege uma conta e não usa servidor. O protótipo não deve receber senhas nem dados pessoais sensíveis.

Os dados BLE são exibidos nesta página e não são enviados a um servidor. As leituras manuais, configurações e histórico são demonstrações locais.

## ESP32 e BLE

- Placa: ESP32 DevKit V1.
- Sensores: MAX30102 para estimar BPM e MPU6050 para aceleração.
- Serviço BLE: `7a230001-5475-4d5a-9d3f-9a6f6c2b0001`.
- Característica: `7a230002-5475-4d5a-9d3f-9a6f6c2b0001`.
- Nome BLE: `AmparoESP32`.
- Envio periódico: a cada 20 segundos; um novo alerta de impacto é enviado imediatamente.

Na primeira utilização, toque em **Conectar ao ESP32** e autorize o dispositivo no navegador. Depois disso, o site tenta reconectar ao ESP32 autorizado quando a versão do navegador permite.

Veja [BLE_DEPLOYMENT_TESTING.md](BLE_DEPLOYMENT_TESTING.md) para instalar o firmware e publicar o site.

O MAX30102 não mede pressão arterial. O limite de impacto é apenas um sinal aproximado e não confirma uma queda. Este protótipo não faz diagnóstico nem substitui orientação profissional.
