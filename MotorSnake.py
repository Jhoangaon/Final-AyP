import os
import random
import time

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
RUTA_INPUT = os.path.join(BASE_DIR, "input.txt")
RUTA_ESTADO = os.path.join(BASE_DIR, "estado.txt")
RUTA_TEMP = os.path.join(BASE_DIR, "estado.tmp")

ANCHO = 25
ALTO = 16

OPUESTOS = {
    "UP": "DOWN",
    "DOWN": "UP",
    "LEFT": "RIGHT",
    "RIGHT": "LEFT"
}


def generar_comida(serpiente):
    while True:
        pos = (random.randint(0, ANCHO - 1), random.randint(0, ALTO - 1))
        if pos not in serpiente:
            return pos


def leer_comando(direccion_actual):
    if not os.path.exists(RUTA_INPUT):
        return direccion_actual, False
    try:
        with open(RUTA_INPUT, "r", encoding="utf-8") as f:
            cmd = f.read().strip().upper()
        if cmd == "RESTART":
            with open(RUTA_INPUT, "w", encoding="utf-8") as f:
                f.write("RIGHT")
            return "RIGHT", True
        if cmd in OPUESTOS and cmd != OPUESTOS[direccion_actual]:
            return cmd, False
    except Exception:
        pass
    return direccion_actual, False


def guardar_estado(estado, puntaje, serpiente, comida):
    tablero = [["0" for _ in range(ANCHO)] for _ in range(ALTO)]

    cx, cy = comida
    if 0 <= cx < ANCHO and 0 <= cy < ALTO:
        tablero[cy][cx] = "2"

    for i, (sx, sy) in enumerate(serpiente):
        if 0 <= sx < ANCHO and 0 <= sy < ALTO:
            tablero[sy][sx] = "3" if i == 0 else "1"

    try:
        with open(RUTA_TEMP, "w", encoding="utf-8") as f:
            f.write(f"{estado}\n")
            f.write(f"{puntaje}\n")
            for fila in tablero:
                f.write("".join(fila) + "\n")
        os.replace(RUTA_TEMP, RUTA_ESTADO)
    except Exception:
        pass


def reiniciar_partida():
    serpiente = [(6, 8), (5, 8), (4, 8)]
    direccion = "RIGHT"
    comida = generar_comida(serpiente)
    puntaje = 0
    velocidad = 0.16
    estado = "JUGANDO"
    try:
        with open(RUTA_INPUT, "w", encoding="utf-8") as f:
            f.write("RIGHT")
    except Exception:
        pass
    return serpiente, direccion, comida, puntaje, velocidad, estado


def main():
    serpiente, direccion, comida, puntaje, velocidad, estado = reiniciar_partida()
    guardar_estado(estado, puntaje, serpiente, comida)

    while True:
        direccion, reiniciar = leer_comando(direccion)

        if reiniciar:
            serpiente, direccion, comida, puntaje, velocidad, estado = reiniciar_partida()
            guardar_estado(estado, puntaje, serpiente, comida)
            time.sleep(0.1)
            continue

        if estado == "GAME_OVER":
            guardar_estado(estado, puntaje, serpiente, comida)
            time.sleep(0.08)
            continue

        cabeza_x, cabeza_y = serpiente[0]
        if direccion == "UP":
            cabeza_y -= 1
        elif direccion == "DOWN":
            cabeza_y += 1
        elif direccion == "LEFT":
            cabeza_x -= 1
        elif direccion == "RIGHT":
            cabeza_x += 1

        nueva_cabeza = (cabeza_x, cabeza_y)

        if (
            cabeza_x < 0 or cabeza_x >= ANCHO
            or cabeza_y < 0 or cabeza_y >= ALTO
            or nueva_cabeza in serpiente
        ):
            estado = "GAME_OVER"
        else:
            serpiente.insert(0, nueva_cabeza)
            if nueva_cabeza == comida:
                puntaje += 10
                comida = generar_comida(serpiente)
                velocidad = max(0.065, velocidad - 0.012)
            else:
                serpiente.pop()

        guardar_estado(estado, puntaje, serpiente, comida)
        time.sleep(velocidad)


if __name__ == "__main__":
    main()