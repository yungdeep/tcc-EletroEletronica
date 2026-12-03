# Amparo Família

Protótipo do TCC de Eletroeletrônica para acompanhar leituras do ESP32 por Bluetooth Low Energy (BLE).

## Abrir o site

O site é estático: abra `index.html` em um navegador compatível. Para usar BLE, publique em HTTPS e use Chrome ou Edge. O endereço planejado no GitHub Pages é:

`https://yungdeep.github.io/tcc-EletroEletronica/`

## Acesso simples

A tela inicial tem um nome opcional. O nome é guardado somente neste aparelho e o painel abre diretamente nas próximas visitas. Também é possível tocar em **Abrir o painel** sem digitar um nome. **Sair** apaga o nome lembrado. Este acesso simplificado não protege uma conta e não usa servidor.

Os dados BLE são exibidos nesta página e não são enviados a um servidor. O histórico existe somente nesta página/sessão. O registro de pressão pode receber e salvar uma leitura automaticamente quando o aparelho usa o serviço BLE padrão de pressão; também há opção manual.

## ESP32 e BLE

- Placa: ESP32 DevKit V1.
- Sensores: MAX30102 para estimar BPM e MPU6050 para aceleração.
- Serviço BLE: `7a230001-5475-4d5a-9d3f-9a6f6c2b0001`.
- Característica: `7a230002-5475-4d5a-9d3f-9a6f6c2b0001`.
- Nome BLE: `AmparoESP32`.
- Envio periódico: a cada 20 segundos; um novo alerta de impacto é enviado imediatamente.

Na primeira utilização, toque em **Conectar ao ESP32** e autorize o dispositivo no navegador. Depois disso, o site tenta reconectar ao ESP32 autorizado ao abrir o painel, quando a versão do navegador permite. A preferência de letras maiores também fica guardada neste aparelho.

## Registro automático de pressão

Na área **Registrar pressão**, toque em **Conectar aparelho de pressão**, escolha o monitor e inicie a medição nele. O site salva a pressão sistólica e diastólica quando recebe uma leitura pelo serviço Bluetooth SIG **Blood Pressure Service** (`0x1810`, característica `0x2A35`). A primeira conexão exige autorização no navegador; depois o site pode tentar reconectar automaticamente, se o navegador oferecer essa função. O aparelho precisa usar esse padrão BLE — alguns modelos usam aplicativos ou protocolos próprios e não aparecem na lista. A opção **Registro manual** continua disponível.

O ESP32 deste projeto mede frequência cardíaca estimada e aceleração; ele não tem sensor de pressão arterial. A conexão de um monitor de pressão é independente do ESP32.

Veja [BLE_DEPLOYMENT_TESTING.md](BLE_DEPLOYMENT_TESTING.md) para instalar o firmware e publicar o site.

O MAX30102 não mede pressão arterial. O limite de impacto é apenas um sinal aproximado e não confirma uma queda. Este protótipo não faz diagnóstico nem substitui orientação profissional.
