# Módulo de Armazenamento Flash (Append-Only EEPROM Emulation)

Este módulo é responsável pela persistência não-volátil de dados na memória Flash do RP2040, utilizando uma estratégia de escrita incremental (Append-Only) para maximizar a vida útil da memória e garantir a integridade dos dados.

## 1. Arquitetura do Registro (O Payload)

Toda transação de leitura e escrita utiliza uma estrutura padronizada, tratada pelo módulo como um bloco opaco de bytes.

*   **Padrão da Struct:** O módulo utiliza `void *` e `size_t` para transacionar dados, permitindo que qualquer estrutura seja salva sem que o módulo precise conhecer seus campos internos.
*   **Encapsulamento (Wrapping):** Ao gravar um bloco de $N$ bytes, o módulo fisicamente armazena $N + 1$ bytes. O último byte é um **Checksum** calculado sobre o payload.
*   **Alinhamento de Memória:** É mandatório que as structs de usuário utilizem a diretiva `__attribute__((packed))` para evitar padding e garantir que o cálculo de tamanho seja consistente entre RAM e Flash.

## 2. Lógica de Escrita (Append-Only)

A Flash apagada consiste em bytes `0xFF`. A escrita consiste em alterar bits de 1 para 0.

1.  **Descobrimento (Seek):** A função de escrita varre o setor reservado em saltos do tamanho exato do registro (Payload + Checksum).
2.  **Condição de Parada:** Procura-se pelo primeiro "slot" onde o primeiro byte seja `0xFF`.
3.  **Verificação de Fronteira:** Antes da gravação, verifica-se se o offset alvo somado ao tamanho do registro ultrapassa o limite do setor (4096 bytes).
4.  **Ramificação:**
    *   **Espaço Disponível:** Calcula o Checksum, anexa ao payload e grava no offset encontrado.
    *   **Setor Cheio (Garbage Collection):** Se não houver espaço, o setor inteiro é apagado (Erase), o offset retorna a 0, e os novos dados são gravados no início.
5.  **Atomicidade:** As interrupções são desabilitadas estritamente durante a chamada das APIs `flash_range_erase` e `flash_range_program` para evitar conflitos no barramento XIP.

## 3. Lógica de Leitura (Recuperação de Estado)

No boot, o módulo recupera a "última verdade conhecida":

1.  **Busca Sequencial:** Varredura linear slot a slot pelo setor.
2.  **Validação de Integridade:** Para cada slot, o Checksum é recalculado e comparado com o valor gravado.
3.  **O Registro Vencedor:** O offset do último registro válido encontrado é mantido. A busca termina ao encontrar um slot vazio (`0xFF`) ou atingir o fim do setor.
4.  **Tratamento de Falhas:** Se nenhum registro válido for encontrado, a função retorna `false`, sinalizando à aplicação a necessidade de um "Factory Reset" (valores padrão).

## 4. Boas Práticas de Design

*   **Isolamento de Hardware:** A única dependência permitida é a API de Flash do SDK (`hardware/flash.h` e `hardware/sync.h`).
*   **Single Source of Truth:** A leitura deve ocorrer apenas uma vez no boot. Durante a execução, o software utiliza a RAM. A escrita na Flash só é acionada em caso de alteração efetiva de configuração.

/*** end of file ***/
