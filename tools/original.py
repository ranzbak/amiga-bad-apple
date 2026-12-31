"""The film as pictures of 640x480 bytes of grey, 60 a second (the Makefile's GREY), and its parts"""
import numpy as np

W, H, RATE = 640, 480, 50                       # RATE: ours
PARTS = [(0, 'girl with the bow, apple'), (11, 'witch on a broom'), (26, 'bottle, girl with the book'), (36, 'girl with wings, cup'), (41, 'knives'), (49, 'girl with crystal wings'),
         (57, 'swords'), (62.5, 'the tree'), (64, 'girl with a fan, boat'), (72, 'scythe'), (78, 'half black, half white'), (84, 'flames'), (90.5, 'white, two girls'), (97, 'moon with a glow'), (111, 'three players, double images'),
         (120, 'ears of a rabbit'), (125.5, 'leaves, girl with a staff'), (133, 'girl with a hat, the eye'), (142, 'umbrella, ribbons'), (149, 'horns, double images'), (156, 'writer, wings'), (161, 'horns and chain'),
         (167.5, 'doll'), (180, 'sparks'), (181.5, 'petals, parasol'), (189, 'scythe again'), (196, 'dots, dancer'), (203, 'black and white fields'), (209, 'yin and yang, apple'), (217, 'end')]


def pictures(path):
    return np.memmap(path, np.uint8, 'r').reshape(-1, H, W)


def nearest(n):
    """the film's picture for number n of ours"""
    return int(n * 60 / RATE + .5)


def parts(count):
    """(first picture of ours, the one after the last, name)"""
    at = [min(int(s * RATE + .5), count) for s, _ in PARTS] + [count]
    return [(a, b, name) for a, b, (_, name) in zip(at, at[1:], PARTS) if a < b]
