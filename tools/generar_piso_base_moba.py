"""Genera las texturas del piso circular de la tienda del MOBA (World/Moba/MobaBaseAura.cpp).

Usa las dos baldosas del suelo de la ciudad de Lorencia (TileGround02, la losa, y TileGround03, la alfombra tallada del centro)
y dibuja encima las juntas, los anillos y los simbolos tallados. Salidas, en src/bin/Data/Custom/Moba:
  BaseFloor.OZJ      color del piso
  BaseFloorGlow.OZJ  solo los simbolos sobre negro; el cliente los suma encima en verde y con pulso

Uso: python tools/generar_piso_base_moba.py [--vista carpeta]
"""
import argparse
import io
import math
import os

from PIL import Image, ImageChops, ImageDraw, ImageEnhance, ImageFilter

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LORENCIA = os.path.join(RAIZ, 'src', 'bin', 'Data', 'World1')
SALIDA = os.path.join(RAIZ, 'src', 'bin', 'Data', 'Custom', 'Moba')

LADO = 1024
CENTRO = LADO / 2
RADIO = LADO / 2
CASILLAS_DE_RADIO = 4.75                       # igual que FLOOR_RADIUS_TILES en el cliente
PIXELES_POR_BALDOSA = int(round(2 * RADIO / CASILLAS_DE_RADIO))   # una baldosa de 128 px cubre 2 casillas
ESCALA = 2                                     # se dibuja al doble y se reduce, para que las lineas salgan suaves

# Fracciones del radio.
BORDE_INTERIOR = 0.885                         # desde aqui hasta 1.0: el reborde de piedra
BANDA_EXTERIOR = 0.805
BANDA_INTERIOR = 0.560
MEDALLON = 0.525
ESTRELLA = 0.300

RUNAS = 12
CRUCES = (0, 3, 6, 9)                          # en estas posiciones va el simbolo de curacion en vez de una runa

# Runas propias: trazos en una caja de -1 a 1.
GLIFOS = [
    [[(-.5, -1), (-.5, 1)], [(-.5, -.3), (.6, -1)], [(-.5, .3), (.6, 1)]],
    [[(0, -1), (0, 1)], [(-.7, -.4), (0, -1), (.7, -.4)], [(-.5, .5), (.5, .5)]],
    [[(-.6, -1), (.6, -.2), (-.6, .4), (.6, 1)]],
    [[(-.6, 1), (-.6, -1), (.6, -.4), (-.6, .2)], [(0, .1), (.6, 1)]],
    [[(0, -1), (.7, 0), (0, 1), (-.7, 0), (0, -1)], [(0, -.4), (0, .4)]],
    [[(-.7, -1), (.7, 1)], [(.7, -1), (-.7, 1)], [(-.7, -1), (.7, -1)]],
    [[(0, 1), (0, -.2), (-.7, -1)], [(0, -.2), (.7, -1)], [(0, -.2), (0, -1)]],
    [[(-.6, -1), (-.6, 1)], [(.6, -1), (.6, 1)], [(-.6, -.3), (.6, .3)]],
]


def leer_baldosa(nombre):
    datos = open(os.path.join(LORENCIA, nombre + '.OZJ'), 'rb').read()
    return Image.open(io.BytesIO(datos[24:])).convert('RGB')


def mosaico(baldosa, lado_px, lado):
    pieza = baldosa.resize((lado_px, lado_px), Image.LANCZOS)
    lienzo = Image.new('RGB', (lado, lado))
    inicio = (lado // 2) % lado_px - lado_px
    for y in range(inicio, lado, lado_px):
        for x in range(inicio, lado, lado_px):
            lienzo.paste(pieza, (x, y))
    return lienzo


def circulo(fraccion, lado=LADO):
    mascara = Image.new('L', (lado * ESCALA, lado * ESCALA), 0)
    r = fraccion * lado / 2 * ESCALA
    c = lado / 2 * ESCALA
    ImageDraw.Draw(mascara).ellipse((c - r, c - r, c + r, c + r), fill=255)
    return mascara.resize((lado, lado), Image.LANCZOS)


class Trazos:
    """Mascara dibujada al doble de tamano, en fracciones del radio y angulos."""

    def __init__(self):
        self.imagen = Image.new('L', (LADO * ESCALA, LADO * ESCALA), 0)
        self.dibujo = ImageDraw.Draw(self.imagen)

    @staticmethod
    def punto(fraccion, angulo):
        return ((CENTRO + math.cos(angulo) * fraccion * RADIO) * ESCALA,
                (CENTRO + math.sin(angulo) * fraccion * RADIO) * ESCALA)

    def anillo(self, fraccion, grosor):
        r = fraccion * RADIO * ESCALA
        c = CENTRO * ESCALA
        self.dibujo.ellipse((c - r, c - r, c + r, c + r), outline=255, width=int(grosor * ESCALA))

    def linea(self, puntos, grosor):
        self.dibujo.line(puntos, fill=255, width=int(grosor * ESCALA), joint='curve')
        medio = grosor * ESCALA / 2
        for x, y in (puntos[0], puntos[-1]):
            self.dibujo.ellipse((x - medio, y - medio, x + medio, y + medio), fill=255)

    def final(self):
        return self.imagen.resize((LADO, LADO), Image.LANCZOS)


def simbolos():
    t = Trazos()
    alto = (BANDA_EXTERIOR - BANDA_INTERIOR) * RADIO * ESCALA * 0.34
    medio_radio = (BANDA_EXTERIOR + BANDA_INTERIOR) / 2
    glifo = 0
    for i in range(RUNAS):
        angulo = 2 * math.pi * i / RUNAS - math.pi / 2
        cx, cy = t.punto(medio_radio, angulo)
        # "arriba" de cada simbolo mira hacia fuera
        fuera = (math.cos(angulo), math.sin(angulo))
        lado = (-math.sin(angulo), math.cos(angulo))

        def local(u, v, ancho=0.72):
            return (cx + lado[0] * u * alto * ancho - fuera[0] * v * alto,
                    cy + lado[1] * u * alto * ancho - fuera[1] * v * alto)

        if i in CRUCES:
            r = alto * 1.12
            t.dibujo.ellipse((cx - r, cy - r, cx + r, cy + r), outline=255, width=7 * ESCALA)
            for a, b in (((-.62, 0), (.62, 0)), ((0, -.62), (0, .62))):
                t.linea([local(*a, ancho=1), local(*b, ancho=1)], 15)
        else:
            for trazo in GLIFOS[glifo % len(GLIFOS)]:
                t.linea([local(u, v) for u, v in trazo], 9)
            glifo += 1

        # rombo pequeno entre dos simbolos
        entre = angulo + math.pi / RUNAS
        rombo = [t.punto(medio_radio + 0.035, entre), t.punto(medio_radio, entre + 0.028),
                 t.punto(medio_radio - 0.035, entre), t.punto(medio_radio, entre - 0.028)]
        t.dibujo.polygon(rombo, fill=255)

    # estrella de ocho puntas bajo el herrero
    for giro, largo in ((0.0, ESTRELLA), (math.pi / 4, ESTRELLA * 0.72)):
        puntas = []
        for k in range(8):
            puntas.append(t.punto(largo if k % 2 == 0 else largo * 0.34, giro + math.pi * k / 4))
        t.linea(puntas + [puntas[0]], 7)
    t.anillo(ESTRELLA + 0.045, 6)
    return t.final()


def surcos():
    t = Trazos()
    t.anillo(BORDE_INTERIOR, 11)
    t.anillo(BANDA_EXTERIOR, 7)
    t.anillo(BANDA_INTERIOR, 7)
    t.anillo(MEDALLON, 12)
    # juntas entre las losas del reborde y de la franja de fuera
    for i in range(32):
        a = 2 * math.pi * i / 32
        t.linea([t.punto(BORDE_INTERIOR + 0.008, a), t.punto(0.998, a)], 5)
    for i in range(16):
        a = 2 * math.pi * (i + 0.5) / 16
        t.linea([t.punto(BANDA_EXTERIOR + 0.008, a), t.punto(BORDE_INTERIOR - 0.008, a)], 4)
    return t.final()


def tallar(base, mascara, hondo, desplazamiento=3):
    """Relieve hundido: el fondo del surco oscuro, sombra en un labio y luz en el otro."""
    sombra = ImageChops.offset(mascara, -desplazamiento, -desplazamiento)
    luz = ImageChops.offset(mascara, desplazamiento, desplazamiento)
    labio_luz = ImageChops.subtract(luz, mascara)
    labio_sombra = ImageChops.subtract(sombra, mascara)
    base = Image.composite(ImageEnhance.Brightness(base).enhance(1.55), base, labio_luz)
    base = Image.composite(ImageEnhance.Brightness(base).enhance(0.45), base, labio_sombra)
    return Image.composite(ImageEnhance.Brightness(base).enhance(hondo), base, mascara)


def guardar_ozj(imagen, ruta):
    memoria = io.BytesIO()
    imagen.save(memoria, 'JPEG', quality=94, subsampling=0)
    datos = memoria.getvalue()
    with open(ruta, 'wb') as archivo:
        archivo.write(datos[:24] + datos)   # el OZJ del cliente: 24 bytes de cabecera y el JPG entero


def main():
    parametros = argparse.ArgumentParser()
    parametros.add_argument('--vista', help='carpeta donde dejar los PNG para mirarlos')
    argumentos = parametros.parse_args()

    losa = mosaico(leer_baldosa('TileGround02'), PIXELES_POR_BALDOSA, LADO)
    alfombra = mosaico(leer_baldosa('TileGround03'), PIXELES_POR_BALDOSA, LADO)

    piso = ImageEnhance.Brightness(losa).enhance(1.04)
    banda = ImageChops.subtract(circulo(BANDA_EXTERIOR), circulo(BANDA_INTERIOR))
    piso = Image.composite(ImageEnhance.Brightness(losa).enhance(0.86), piso, banda)
    reborde = ImageChops.invert(circulo(BORDE_INTERIOR))
    piso = Image.composite(ImageEnhance.Brightness(losa).enhance(0.74), piso, reborde)
    piso = Image.composite(ImageEnhance.Brightness(alfombra).enhance(1.12), piso, circulo(MEDALLON))

    marcas = simbolos()
    piso = tallar(piso, surcos(), 0.50)
    piso = tallar(piso, marcas, 0.40)

    halo = marcas.filter(ImageFilter.GaussianBlur(9))
    brillo = ImageChops.add(ImageEnhance.Brightness(marcas).enhance(0.75), ImageEnhance.Brightness(halo).enhance(0.9))

    os.makedirs(SALIDA, exist_ok=True)
    guardar_ozj(piso, os.path.join(SALIDA, 'BaseFloor.OZJ'))
    guardar_ozj(brillo.convert('RGB'), os.path.join(SALIDA, 'BaseFloorGlow.OZJ'))

    if argumentos.vista:
        verde = Image.merge('RGB', (brillo.point(lambda v: v * 0.12), brillo.point(lambda v: v * 0.55), brillo.point(lambda v: v * 0.22)))
        vista = Image.composite(ImageChops.add(piso, verde), Image.new('RGB', (LADO, LADO), (25, 25, 25)), circulo(1.0))
        vista.save(os.path.join(argumentos.vista, 'piso_vista.png'))


if __name__ == '__main__':
    main()
