# Pi Pico Stream Deck

Stream Deck completo com 16 teclas configuraveis, persistencia em flash e protocolo JSON over CDC.

## Visao Geral

Um stream deck DIY com Raspberry Pi Pico que funciona como dispositivo HID (keyboard + consumer control). As 16 teclas sao configuraveis via interface Python ou comandos JSON via serial CDC.

A interface Python (`interface_pico/`) fornece uma GUI para configurar as teclas visualmente.

## Estrutura do Repositorio

```
├── firmware/                 # Firmware Pi Pico (Pico SDK)
│   ├── stream_deck.c         # Entry point
│   ├── keypad/               # 4x4 matrix scanner
│   ├── usb_hid/              # TinyUSB composite
│   ├── flash_storage/        # EEPROM emulation
│   ├── json_protocol/        # CDC JSON parser
│   └── cJSON-master/         # Vendored JSON lib
├── interface_pico/           # Python GUI configurator
│   ├── interface_pico.pyw
│   └── GEMINI.md
└── README.md
```

## Diagrama

```
[PC] -- Python GUI (interface_pico/) --> [USB CDC] --> [Pi Pico]
         (CustomTkinter)                 JSON config    firmware
                                                       |
                                            [USB HID] --> [OS]
                                               (keyboard + media)
```

## Hardware

- Raspberry Pi Pico (RP2040)
- Keypad matricial 4x4

### Pinos

| Sinal   | GPIO |
|---------|------|
| ROW 1   | GP9  |
| ROW 2   | GP8  |
| ROW 3   | GP7  |
| ROW 4   | GP6  |
| COL 1   | GP5  |
| COL 2   | GP4  |
| COL 3   | GP3  |
| COL 4   | GP2  |

## Firmware

### Arquitetura

```
stream_deck.c          -- main loop: keypad_scan -> usb_hid_send_code
keypad/                -- matrix scanner (GPIO), retorna 16-bit press mask
usb_hid/               -- TinyUSB composite (HID keyboard + HID consumer + CDC)
flash_storage/         -- EEPROM emulation (ultimo setor 4KB da flash)
json_protocol/         -- CDC JSON command parser (cJSON): set_keys / get_keys
cJSON-master/          -- Third-party JSON library (vendored)
configs.h              -- Pin definitions, board constants
tusb_config.h          -- TinyUSB config (1 HID + 1 CDC interface)
```

### USB Composite

- **HID Keyboard** (report ID 1) -- teclas normais com modifiers
- **HID Consumer Control** (report ID 2) -- media keys (volume, play/pause)
- **CDC Serial** -- protocolo JSON para configuracao

### HID Code Contract

16-bit key codes: `high byte = modifier/flag, low byte = HID usage ID`

| Range | Tipo |
|-------|------|
| `0x0000` | Desabilitado |
| `0x00XX` | Keyboard report (modifier + key code) |
| `0xE0XX` | Consumer control (media keys) |

### Protocolo JSON (CDC)

**set_keys:**
```json
{"cmd":"set_keys","keys":[0x0000,0x0006,0xE0CD,...]}
```

**get_keys:**
```json
{"cmd":"get_keys"}
```

**Respostas:**
```json
{"status":"ack","cmd":"set_keys"}
{"status":"ack","cmd":"get_keys","keys":[...]}
{"status":"error","msg":"..."}
```

### Flash Storage

- Emulacao EEPROM no ultimo setor de 4KB da flash
- Append-only, 16 slots de 256 bytes
- Quando cheio, setor e apagado e reescrito do inicio
- Interrupts desabilitados durante erase/program (XIP conflict)
- Structs usam `__attribute__((packed))`

### Build

Requer Pico SDK 2.2.0 + ARM toolchain 14_2_Rel1.

```bash
cmake -G Ninja -B build
ninja -C build
```

### Flash

```bash
picotool load build/stream_deck.uf2 -fx
```

## Interface Python

GUI em CustomTkinter para configurar as 16 teclas visualmente.

### Funcionalidades

- Auto-deteccao de portas COM
- Categorias de funcoes: Sistema, Macros F13-F24, Produtividade, Multimidia
- Sincronizacao com dispositivo (`get_keys`)
- Salvamento no dispositivo (`set_keys`)
- Grid 4x4 com cores por posicao

### Instalacao

```bash
cd interface_pico/
pip install customtkinter pyserial
```

### Uso

```bash
python interface_pico.pyw
```

### Teclas Disponiveis

| Categoria | Funcoes |
|-----------|---------|
| Sistema | Vazio, Print Screen, Task Manager |
| Macros | F13 - F24 |
| Produtividade | Copiar, Colar, Salvar |
| Multimidia | Play/Pause, Proxima Faixa, Faixa Anterior, Mutar, Volume +/- |

## Padrao de Codigo

Barr-C: Allman braces, Yoda conditions, fixed-width types, suffixes `u`/`f`, Doxygen headers, `for (;;)` loops. Veja `docs/barr_c.md`.
