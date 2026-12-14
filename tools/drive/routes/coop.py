"""Start local co-op from boot and verify independent controller input in Kelethin."""
import argparse
import math
import os
import struct
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from con_drive import Game
from con_game import LEVEL_NAME, PLAYER_COUNT, PLAYER_SIZE, PLAYERS


def start(game, count):
    for slot in range(count):
        game.pad(player=slot)

    def at(frame, button):
        game.run(frame - game.frame)
        game.press(button, 6, 0)

    for i in range(11):
        at(300 + 120 * i, 'CROSS' if i % 2 else 'START')
    for i in range(count - 1):
        at(1570 + 20 * i, 'DOWN')
    at(1660, 'CROSS')
    for i in range(4):
        at(1800 + 120 * i, 'CROSS')
    game.run(2250 - game.frame)
    assert game.u32(PLAYER_COUNT) == count, 'player count menu'
    assert game.text(LEVEL_NAME) == 'kelsel', 'opening cutscene'

    def tap(button, times, after):
        for _ in range(times):
            for slot in range(count):
                game.pad(button, player=slot)
            game.run(6)
            for slot in range(count):
                game.pad(player=slot)
            game.run(after)

    tap('START', 2, 90)
    game.run(160)
    for _ in range(count):
        tap('CROSS', 2, 114)
        tap('RIGHT', 24, 10)
        tap('CROSS', 1, 120)
        tap('CROSS', 2, 34)
        tap('DOWN', 6, 18)
        tap('RIGHT', 5, 18)
        tap('CROSS', 1, 145)
        tap('CROSS', 2, 174)
    tap('CROSS', 4, 120)
    tap('START', 1, 120)
    tap('CROSS', 2, 100)
    game.run(400)
    assert game.text(LEVEL_NAME) == 'kelethin', game.text(LEVEL_NAME)
    assert game.u32(PLAYER_COUNT) == count
    objects = [game.u32(PLAYERS + i * PLAYER_SIZE + 0x5570) for i in range(count)]
    assert all(objects) and len(set(objects)) == count, objects
    return objects


def check_pads(game, objects):
    def positions():
        return [struct.unpack('<2f', game.read(address + 0x10, 8)) for address in objects]

    for slot in range(len(objects)):
        before = positions()
        game.press((), frames=30, after=20, player=slot, ly=255)
        moved = [math.dist(a, b) for a, b in zip(before, positions())]
        print(f'pad {slot + 1} displacements {[round(d, 1) for d in moved]}', flush=True)
        assert moved[slot] > 10 and all(d < 1 for i, d in enumerate(moved) if i != slot), moved


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('directory')
    parser.add_argument('--players', type=int, choices=[2, 3, 4], default=4)
    args = parser.parse_args()
    with Game(os.environ['CON_DRIVE_EXE'], os.environ['CON_DRIVE_ELF'], os.environ['CON_DRIVE_ISO'], args.directory) as game:
        objects = start(game, args.players)
        check_pads(game, objects)
        game.save(os.path.join(args.directory, f'coop{args.players}.state'))


if __name__ == '__main__':
    main()
