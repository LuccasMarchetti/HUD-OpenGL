import asyncio
import socket
import struct
from bleak import BleakClient
import time
from pymavlink import mavutil
import threading
import glob
import math
import os
import subprocess

ESP32_MAC = "E8:06:90:66:E6:92"
SERVICE_UUID = "12345678-1234-1234-1234-1234567890ab"
CHAR_UUID = "abcd1234-5678-1234-5678-abcdef123456"
SOCKET_PATH = "/tmp/hud.sock"
BAUD = 115200


def run_cpp():
    print("Iniciando ./main...")
    try:
        proc = subprocess.Popen(
            ["./main"],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            bufsize=1
        )
        # Imprime cada linha da saída do C++ em tempo real
        for line in proc.stdout:
            print(f"[C++] {line}", end="")
        proc.wait()# Se o processo terminou (normal ou por throw), finalize o Python também
        print(f"[C++] Processo C++ finalizado com código {proc.returncode}")
        if proc.returncode != 0:
            print("C++ terminou com erro. Encerrando Python.")
            os._exit(1)  # Encerra imediatamente todo o processo Python
    except Exception as e:
        print(f"Erro ao executar ./main: {e}")
        os._exit(1)

# Inicia thread para rodar o C++
threading.Thread(target=run_cpp, daemon=True).start()

# --- Conexão com o socket UNIX ---
sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
while True:
    try:
        sock.connect(SOCKET_PATH)
        print("Conectado ao socket do C++!")
        break
    except ConnectionRefusedError:
        print("Aguardando servidor C++...")
        time.sleep(1)
    except FileNotFoundError:
        print("Socket ainda não existe. Aguardando...")
        time.sleep(1)

# Dados globais
roll = 0.0
pitch = 0.0
yaw = 0.0
airspeed = 0.0
altitude = 0
alijamento = 0

last_time = 0
msgs = 0

def send_to_cpp(roll, pitch, yaw, airspeed, altitude, alijamento):
    global last_time
    now = time.time()
    if last_time is not None:
        delta = now - last_time
        print(f"Delta time: {delta:.6f} s")
    last_time = now
    try:
        msg = struct.pack("ffffiB", roll, pitch, yaw, airspeed, altitude, alijamento)
        sock.sendall(msg)
    except Exception as e:
        print("Erro ao enviar para C++:", e)

def notification_handler(sender, data):
    global alijamento
    msg = data.decode(errors='ignore').strip()
    print(f"Notificação recebida de {sender}: {msg}")
    if msg in ("0", "1"):
        alijamento = int(msg)
        print(f"Alijamento atualizado via Bluetooth: {alijamento}")
        # Envia para o C++ sempre que receber do Bluetooth
        send_to_cpp(roll, pitch, yaw, airspeed, altitude, alijamento)

def connect_mavlink():
    """Procura em todos os /dev/ttyACM* até conseguir conectar."""
    while True:
        ports = sorted(glob.glob("/dev/ttyACM*"))
        if not ports:
            print("Nenhum dispositivo /dev/ttyACM* encontrado. Tentando de novo...")
            time.sleep(2)
            continue
        for device in ports:
            try:
                print(f"Tentando conectar em {device}...")
                master = mavutil.mavlink_connection(device, baud=BAUD)
                master.wait_heartbeat(timeout=10)
                print(f"Conectado na Pixhawk via {device}")
                return master
            except Exception as e:
                print(f"Falha em {device}: {e}")
                time.sleep(1)

def mavlink_thread():
    global roll, pitch, yaw, airspeed, altitude, msgs
    master = connect_mavlink()
    last_time = None
    while True:
        try:
            msg = master.recv_match(blocking=True, timeout=5)
            print(msg)
            if not msg:
                continue
            if msg.get_type() == "ATTITUDE":
                roll = math.degrees(msg.roll)
                pitch = math.degrees(msg.pitch)
                yaw = math.degrees(msg.yaw)
                msgs = msgs + 1
            elif msg.get_type() == "VFR_HUD":
                airspeed = msg.airspeed
                altitude = int(msg.alt)
                msgs = msgs + 1
            if msgs == 2:
                # Envia para o C++ sempre que receber do MAVLink
                msgs = 0
                send_to_cpp(roll, pitch, yaw, airspeed, altitude, alijamento)
                print(f"Roll: {roll:.1f}, Pitch: {pitch:.1f}, Yaw: {yaw:.1f}, Airspeed: {airspeed}, Altitude: {altitude}, Alijamento: {alijamento}")
            time.sleep(1/200)
        except Exception as e:
            print(f"Erro de conexão MAVLink: {e}")
            print("Tentando reconectar...")
            master = connect_mavlink()
            last_time = None

# Inicia thread do MAVLink
threading.Thread(target=mavlink_thread, daemon=True).start()

async def ble_loop():
    while True:
        try:
            print(f"Tentando conectar ao ESP32 ({ESP32_MAC})...")
            client = BleakClient(ESP32_MAC)

            try:
                await client.connect(timeout=10.0)
            except Exception as e:
                print(f"Não conseguiu conectar: {e}")
                await asyncio.sleep(5)
                continue

            if client.is_connected:
                print("Conectado ao ESP32!")
                try:
                    await client.start_notify(CHAR_UUID, notification_handler)
                    while client.is_connected:
                        await asyncio.sleep(1)
                except Exception as e:
                    print(f"Erro durante comunicação BLE: {e}")
            
            print("BLE desconectado. Tentando reconectar em 5s...")
            await asyncio.sleep(5)

        except Exception as e:
            print(f"Erro inesperado no loop BLE: {e}")
            await asyncio.sleep(5)

async def main():
    # apenas roda o loop BLE para sempre
    await ble_loop()

if __name__ == "__main__":
    asyncio.run(main())