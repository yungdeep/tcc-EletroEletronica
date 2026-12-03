# Firmware e publicação

## Arquivos principais

- `index.html`: painel acessível e conexão Web Bluetooth.
- `firmware/testgemini.ino`: firmware do ESP32.
- `manifest.webmanifest` e `sw.js`: instalação opcional e atualização do cache.

## Envio automático

O ESP32 anuncia o nome `AmparoESP32`, serviço `7a230001-5475-4d5a-9d3f-9a6f6c2b0001` e característica de dados `7a230002-5475-4d5a-9d3f-9a6f6c2b0001`.

Quando o site está conectado, o firmware envia um pacote JSON a cada 20 segundos. Se detectar aceleração acima de 2,5 g, envia o alerta de impacto imediatamente, sem esperar o próximo intervalo. O envio periódico continua depois. O campo `fall` é um alias de `impact`; não confirma uma queda.

Campos enviados: `bpm`, `accel_g`, `accel`, `accel_valid`, `impact`, `fall`, `finger` e `status`.

O site precisa ficar aberto para receber dados. Na primeira conexão, a pessoa escolhe o dispositivo no seletor do navegador. O nome de acesso pode ser lembrado neste aparelho para abrir direto o painel; depois o site tenta reconectar automaticamente quando o navegador oferece `Bluetooth.getDevices()` e a permissão anterior continua ativa. Essa função não está disponível em todos os navegadores. A API BLE exige HTTPS e navegador compatível; veja a [documentação Web Bluetooth da MDN](https://developer.mozilla.org/en-US/docs/Web/API/Web_Bluetooth_API).

## Carregar o firmware

1. Instale o pacote de placas **esp32 by Espressif Systems** no Arduino IDE.
2. Instale **SparkFun MAX3010x Pulse and Proximity Sensor Library**, **Adafruit GFX Library** e **Adafruit SSD1306**.
3. Abra `firmware/testgemini.ino`, selecione **ESP32 Dev Module** e a porta da placa.
4. Carregue o sketch. No Monitor Serial, a 115200 baud, confirme `Bluetooth BLE iniciado!` e `Nome: AmparoESP32`.

Pinos usados: I²C padrão do ESP32 DevKit V1 (SDA GPIO 21, SCL GPIO 22) e buzzer no GPIO 23.

## Publicar no GitHub Pages

Configure **Settings → Pages → Deploy from a branch**, selecione `main` e a pasta `/(root)`. Depois da publicação, o endereço será:

`https://yungdeep.github.io/tcc-EletroEletronica/`

BLE funciona no site publicado em HTTPS. Para desenvolvimento local, use `localhost` em navegador compatível.

## Limites do protótipo

O MAX30102 estima a frequência cardíaca pelo sinal óptico; não mede pressão arterial. Pressão e alertas familiares são demonstrações manuais ou simuladas. O limite de impacto não é um detector clínico de quedas. Os dados BLE são mostrados na página, sem envio a um servidor.
