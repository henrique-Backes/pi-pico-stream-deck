import tkinter as tk
import customtkinter as ctk
import serial
import serial.tools.list_ports
import json
import threading
from tkinter import messagebox

# Configurações de Aparência
ctk.set_appearance_mode("Dark")
ctk.set_default_color_theme("blue")

# 4. Engenharia de Tradução (HID Mapping)
# Formato: (Modifier/Flag << 8) | KeyCode
HID_MAP = {
    # Vazio
    "Vazio": 0x0000,
    
    # Macros F-Keys (F13 - F24)
    "F13": 0x0068,
    "F14": 0x0069,
    "F15": 0x006A,
    "F16": 0x006B,
    "F17": 0x006C,
    "F18": 0x006D,
    "F19": 0x006E,
    "F20": 0x006F,
    "F21": 0x0070,
    "F22": 0x0071,
    "F23": 0x0072,
    "F24": 0x0073,
    
    # Atalhos (Modificadores + Tecla)
    "Copiar (Ctrl + C)": (0x01 << 8) | 0x06,
    "Colar (Ctrl + V)": (0x01 << 8) | 0x19,
    "Salvar (Ctrl + S)": (0x01 << 8) | 0x16,
    "Task Manager (Ctrl+Shift+Esc)": (0x03 << 8) | 0x29,
    
    # Ferramentas
    "Print Screen": 0x0046,
    
    # Multimídia (Flag 0xE0 + KeyCode)
    "Play / Pause": (0xE0 << 8) | 0xCD,
    "Próxima Faixa": (0xE0 << 8) | 0xB5,
    "Faixa Anterior": (0xE0 << 8) | 0xB6,
    "Mutar Áudio": (0xE0 << 8) | 0xE2,
    "Aumentar Volume": (0xE0 << 8) | 0xE9,
    "Diminuir Volume": (0xE0 << 8) | 0xEA,
}

# Organização por categorias para o menu de seleção
CATEGORIAS = {
    "Sistema": ["Vazio", "Print Screen", "Task Manager (Ctrl+Shift+Esc)"],
    "Macros (F13-F24)": [f"F{i}" for i in range(13, 25)],
    "Produtividade": ["Copiar (Ctrl + C)", "Colar (Ctrl + V)", "Salvar (Ctrl + S)"],
    "Multimídia": ["Play / Pause", "Próxima Faixa", "Faixa Anterior", "Mutar Áudio", "Aumentar Volume", "Diminuir Volume"]
}

# Dicionário reverso para preencher a interface ao ler do dispositivo
REVERSE_HID_MAP = {v: k for k, v in HID_MAP.items()}

# Esquema de cores fixo por posição (A=Azul, V=Vermelho)
# Matriz: 
# A A A V
# A A A V
# A A A V
# V A V V
BLUE = "#3B8ED0"
BLUE_HOVER = "#2D6DA3"
RED = "#E74C3C"
RED_HOVER = "#C0392B"

GRID_COLORS = [
    (BLUE, BLUE_HOVER), (BLUE, BLUE_HOVER), (BLUE, BLUE_HOVER), (RED, RED_HOVER),
    (BLUE, BLUE_HOVER), (BLUE, BLUE_HOVER), (BLUE, BLUE_HOVER), (RED, RED_HOVER),
    (BLUE, BLUE_HOVER), (BLUE, BLUE_HOVER), (BLUE, BLUE_HOVER), (RED, RED_HOVER),
    (RED, RED_HOVER),   (BLUE, BLUE_HOVER), (RED, RED_HOVER),   (RED, RED_HOVER)
]

class StreamDeckApp(ctk.CTk):
    def __init__(self):
        super().__init__()

        self.title("Interface PC - Stream Deck Configurator")
        self.geometry("600x750")
        self.resizable(False, False) # Tamanho Fixo

        # Estado da Aplicação
        self.current_keys = [0] * 16
        self.buttons = []
        self.serial_port = None

        self.setup_ui()
        self.refresh_ports()

    def format_text(self, text):
        # Se o texto for curto, não faz nada
        if len(text) <= 10:
            return text
            
        # Caso específico para "Play / Pause" (mantém a barra na linha de cima)
        if " / " in text:
            return text.replace(" / ", " /\n")
            
        # Caso específico para parênteses (Copiar (Ctrl+C))
        if " (" in text:
            return text.replace(" (", "\n(")
            
        # Caso geral: substitui apenas o primeiro espaço para evitar 3 linhas
        if " " in text:
            return text.replace(" ", "\n", 1)
            
        return text

    def setup_ui(self):
        # --- CABEÇALHO ---
        self.header_frame = ctk.CTkFrame(self)
        self.header_frame.pack(pady=20, padx=20, fill="x")

        self.port_label = ctk.CTkLabel(self.header_frame, text="Porta COM:")
        self.port_label.pack(side="left", padx=10)

        self.port_menu = ctk.CTkOptionMenu(self.header_frame, values=["Nenhuma"])
        self.port_menu.pack(side="left", padx=10)

        self.connect_btn = ctk.CTkButton(self.header_frame, text="Conectar", command=self.start_connect_thread)
        self.connect_btn.pack(side="left", padx=10)

        self.refresh_btn = ctk.CTkButton(self.header_frame, text="↻", width=30, command=self.refresh_ports)
        self.refresh_btn.pack(side="left", padx=5)

        # --- GRID CENTRAL (4x4) ---
        self.grid_frame = ctk.CTkFrame(self)
        self.grid_frame.pack(pady=10, padx=20, expand=True, fill="both")

        for i in range(16):
            row = i // 4
            col = i % 4
            color, hover = GRID_COLORS[i]
            btn = ctk.CTkButton(
                self.grid_frame, 
                text="Vazio", 
                width=100, 
                height=100,
                fg_color=color,
                hover_color=hover,
                text_color="white",
                font=("Arial", 11, "bold"),
                anchor="center",
                command=lambda idx=i: self.open_key_selector(idx)
            )
            btn.grid(row=row, column=col, padx=8, pady=8, sticky="nsew")
            self.buttons.append(btn)
        
        for i in range(4):
            self.grid_frame.grid_columnconfigure(i, weight=1)
            self.grid_frame.grid_rowconfigure(i, weight=1)

        # --- RODAPÉ ---
        self.footer_frame = ctk.CTkFrame(self)
        self.footer_frame.pack(pady=20, padx=20, fill="x")

        # Label de Status para Feedback
        self.status_label = ctk.CTkLabel(self.footer_frame, text="", font=("Arial", 12, "bold"))
        self.status_label.pack(pady=(5, 0))

        self.save_btn = ctk.CTkButton(
            self.footer_frame, 
            text="Salvar no Dispositivo", 
            fg_color="green", 
            hover_color="darkgreen",
            command=self.start_save_thread
        )
        self.save_btn.pack(fill="x", padx=20, pady=10)

    def show_status(self, text, color):
        self.status_label.configure(text=text, text_color=color)
        # Limpa a mensagem após 3 segundos
        self.after(3000, lambda: self.status_label.configure(text=""))

    def refresh_ports(self):
        ports = [p.device for p in serial.tools.list_ports.comports()]
        if not ports:
            ports = ["Nenhuma"]
        self.port_menu.configure(values=ports)
        self.port_menu.set(ports[0])

    def open_key_selector(self, idx):
        # Janela de seleção com scroll
        selector = ctk.CTkToplevel(self)
        selector.title(f"Configurar Tecla {idx + 1}")
        selector.geometry("350x500")
        selector.attributes("-topmost", True)

        scroll_frame = ctk.CTkScrollableFrame(selector, label_text="Escolha a função")
        scroll_frame.pack(pady=10, padx=10, fill="both", expand=True)

        for categoria, funcoes in CATEGORIAS.items():
            # Label da Categoria
            cat_label = ctk.CTkLabel(scroll_frame, text=categoria, font=("Arial", 12, "bold"), fg_color="gray30", corner_radius=5)
            cat_label.pack(pady=(10, 5), padx=5, fill="x")
            
            for key_name in funcoes:
                btn = ctk.CTkButton(
                    scroll_frame, 
                    text=key_name, 
                    fg_color="transparent",
                    border_width=1,
                    command=lambda n=key_name: self.set_key_value(idx, n, selector)
                )
                btn.pack(pady=2, padx=20, fill="x")

    def set_key_value(self, idx, name, window):
        self.current_keys[idx] = HID_MAP[name]
        color, hover = GRID_COLORS[idx]
        formatted_name = self.format_text(name)
        self.buttons[idx].configure(text=formatted_name, fg_color=color, hover_color=hover, text_color="white")
        window.destroy()

    # --- COMUNICAÇÃO SERIAL (THREADED) ---

    def start_connect_thread(self):
        port = self.port_menu.get()
        if port == "Nenhuma":
            self.show_status("Selecione uma porta COM válida.", "orange")
            return
        
        self.connect_btn.configure(state="disabled", text="Conectando...")
        threading.Thread(target=self.connect_and_sync, args=(port,), daemon=True).start()

    def connect_and_sync(self, port):
        try:
            with serial.Serial(port, 115200, timeout=2) as ser:
                # Sincronização Inicial (Boot)
                ser.write(b'{"cmd": "get_keys"}\n')
                response = ser.readline().decode('utf-8').strip()
                
                if response:
                    data = json.loads(response)
                    if "keys" in data:
                        keys = data["keys"]
                        if len(keys) == 16:
                            self.after(0, lambda: self.update_ui_from_keys(keys))
                            self.after(0, lambda: self.show_status("Conectado e Sincronizado", "green"))
                        else:
                            self.after(0, lambda: self.show_status("Erro: Dados Inválidos", "red"))
                else:
                    self.after(0, lambda: self.show_status("Dispositivo não respondeu", "orange"))
        
        except Exception as e:
            self.after(0, lambda: self.show_status("Erro de Conexão", "red"))
        finally:
            self.after(0, lambda: self.connect_btn.configure(state="normal", text="Conectar"))

    def update_ui_from_keys(self, keys):
        self.current_keys = keys
        for i, val in enumerate(keys):
            name = REVERSE_HID_MAP.get(val, f"Cod: {val}")
            color, hover = GRID_COLORS[i]
            formatted_name = self.format_text(name)
            self.buttons[i].configure(text=formatted_name, fg_color=color, hover_color=hover, text_color="white")

    def start_save_thread(self):
        port = self.port_menu.get()
        if port == "Nenhuma":
            self.show_status("Selecione uma porta COM", "orange")
            return
        
        self.save_btn.configure(state="disabled", text="Salvando...")
        threading.Thread(target=self.save_to_device, args=(port,), daemon=True).start()

    def save_to_device(self, port):
        try:
            payload = {
                "cmd": "set_keys",
                "profile": 0,
                "keys": self.current_keys
            }
            pacote_final = json.dumps(payload) + "\n"

            # Timeout de 2 segundos para o Serial
            with serial.Serial(port, 115200, timeout=2) as ser:
                ser.write(pacote_final.encode('utf-8'))
                resposta = ser.readline().decode('utf-8').strip()
                
                if "ACK" in resposta:
                    self.after(0, lambda: self.show_status("Salvo com sucesso", "green"))
                else:
                    self.after(0, lambda: self.show_status("Erro ao salvar", "red"))
        
        except (serial.SerialException, serial.SerialTimeoutException):
            self.after(0, lambda: self.show_status("Erro ao salvar", "red"))
        except Exception as e:
            self.after(0, lambda: self.show_status("Erro Fatal", "red"))
        finally:
            self.after(0, lambda: self.save_btn.configure(state="normal", text="Salvar no Dispositivo"))

if __name__ == "__main__":
    app = StreamDeckApp()
    app.mainloop()
