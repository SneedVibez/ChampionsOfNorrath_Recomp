"""Act I played by the bot, one checkpoint a step: act1.py STATES_DIR [--from N] [--to N].

Needs CON_DRIVE_EXE, CON_DRIVE_ELF and CON_DRIVE_ISO. Each step starts from the state the one before saved in
STATES_DIR (step 0 starts from kelethin.state: a new game standing in Kelethin) and saves its own when it passes."""
import argparse
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from con_bot import Bot  # noqa: E402
from con_drive import Game  # noqa: E402


def kelethin_guard(bot):
    guard = bot.find(name='we_guard')[0]
    bot.talk(guard, wanted={'setve316'})
    assert bot.flag('ke_talkedToGuard') == 1, bot.snapshot.flags()
    assert 'vanquish9a8e' in bot.me().quests()


def kelethin_goblins(bot):
    bot.hunt(lambda: bot.flag('ke_goblinQuestDone') == 1)
    assert 'vanquish9a8e' not in bot.me().quests()


def kelethin_exit(bot):
    exit_ = bot.find(kind='PushTrigger', tag=('action', 'newWorldbeaf'))[0]
    bot.poke(exit_)
    bot.travel('faydark1')


def faydark1_scene(bot):
    bot.enter(bot.find(kind='Trigger', tag=('t', 'if4cfb'))[0])
    assert bot.flag('we_firstcut') == 1, bot.snapshot.flags()
    assert 'upgrade2502' in bot.me().quests()


def faydark1_leader(bot):
    bot.enter(bot.find(kind='Trigger', tag=('t', 'cutScene15b6'))[0])
    bot.hunt(lambda: bot.flag('goblinLeader1Dead') == 1, match=lambda monster: 'leader' in monster.placed.lower())


def faydark1_cave(bot):
    bot.poke(bot.find(kind='PushTrigger', tag=('action', 'newWorldffe4'))[0])
    bot.travel('goblin1')


def goblin1_leader(bot):
    boss = lambda monster: monster.placed.lower() == 'goblinleader1'
    for floor in range(4):
        if any(boss(monster) for monster in bot.monsters()):
            break
        bot.poke(bot.find(kind='PushTrigger', tag=('icon', 'ladddown'))[0])
        bot.travel('goblin1')
    bot.hunt(lambda: not any(boss(monster) for monster in bot.monsters()), match=boss)
    bot.await_flag('we_gotArmor')
    assert 'upgrade2502' not in bot.me().quests()


def goblin1_leave(bot):
    for floor in range(4):
        if bot.snapshot.level() == 'faydark1':
            break
        bot.poke(bot.find(kind='PushTrigger', tag=('icon', 'laddup'))[0])
        bot.travel()
    assert bot.snapshot.level() == 'faydark1', bot.snapshot.level()


def faydark1_south(bot):
    bot.poke(bot.find(kind='PushTrigger', tag=('action', 'newWorld7ada'))[0])
    bot.travel('faydark2')


STEPS = [kelethin_guard, kelethin_goblins, kelethin_exit, faydark1_scene, faydark1_leader, faydark1_cave, goblin1_leader,
         goblin1_leave, faydark1_south]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('states')
    parser.add_argument('--from', dest='first', type=int, default=0)
    parser.add_argument('--to', dest='last', type=int, default=len(STEPS) - 1)
    arguments = parser.parse_args()
    state = lambda n: os.path.join(arguments.states, 'kelethin.state' if n < 0 else f'act1_{n:02d}_{STEPS[n].__name__}.state')
    run_dir = os.path.join(arguments.states, 'run')
    os.makedirs(run_dir, exist_ok=True)
    cheats = {'CON_INVULNERABLE': '1', 'CON_ONE_HIT_KILL': '1'}
    with Game(os.environ['CON_DRIVE_EXE'], os.environ['CON_DRIVE_ELF'], os.environ['CON_DRIVE_ISO'], run_dir,
              load_state=state(arguments.first - 1), environment=cheats) as game:
        bot = Bot(game, os.environ['CON_DRIVE_ELF'], run_dir)
        for n in range(arguments.first, arguments.last + 1):
            start = game.frame
            print(f'step {n} {STEPS[n].__name__}: from frame {start} in {bot.snapshot.level()}', flush=True)
            try:
                bot.settle()
                STEPS[n](bot)
            except Exception:
                game.pad()
                game.run(2)
                game.save(os.path.join(arguments.states, 'failed.state'))
                me = bot.look().players()[0]
                print(f'step {n} failed at frame {game.frame} in {bot.snapshot.level()} at ({me.x:.0f}, {me.y:.0f}, {me.z:.0f})',
                      flush=True)
                raise
            bot.release(2)
            game.save(state(n))
            me = bot.look().players()[0]
            print(f'step {n} passed: {game.frame - start} frames, level {me.level}, {me.experience} xp, {me.gold} gold',
                  flush=True)


if __name__ == '__main__':
    main()
