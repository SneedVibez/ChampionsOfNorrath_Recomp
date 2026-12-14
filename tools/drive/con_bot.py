"""A bot that plays Champions of Norrath through con_drive: walks along the game's own routes, fights, talks, uses
exits. It reads the game's memory and answers with pad input only (plus the game's route service)."""
import heapq
import math
import os
import random
import struct

import con_game as G

STEP = 6


class Stuck(Exception):
    pass


class Bot:
    def __init__(self, game, elf, run_dir, log=print):
        self.game, self.log = game, log
        self.classes = G.class_names(elf)
        self.snapshot_path = os.path.join(run_dir, 'ram.bin')
        self.random = random.Random(1)
        self.snapshot = None
        self.avoid, self.clock = {}, 0
        self.look()

    def look(self):
        self.game.dump(self.snapshot_path)
        with open(self.snapshot_path, 'rb') as file:
            self.snapshot = G.Snapshot(file.read(), self.classes)
        clock = self.snapshot.clock()
        if clock < self.clock:
            self.avoid = {}
        self.clock = clock
        return self.snapshot

    def me(self):
        return self.snapshot.players()[0]

    def flag(self, name):
        return self.snapshot.flags().get(name.lower(), 0)

    def find(self, kind=None, name=None, placed=None, tag=None, near=None):
        """Objects by class, `name=` tag, placed class name or (key, value) tag, nearest first."""
        me = self.me()
        x, y = near or (me.x, me.y)
        out = [o for o in self.snapshot.objects()
               if (kind is None or o.kind == kind) and (name is None or o.name == name)
               and (placed is None or o.placed == placed)
               and (tag is None or (o.tags.get(tag[0]) is not None and (tag[1] is None or o.tags.get(tag[0]) == tag[1])))]
        return sorted(out, key=lambda o: o.distance(x, y))

    def release(self, frames=1):
        self.game.pad()
        self.game.run(frames)

    def wait(self, frames):
        self.game.run(frames)
        return frames

    def tap(self, button, hold=4, after=8):
        self.game.pad(button)
        self.game.run(hold)
        self.game.pad()
        self.game.run(after)

    def settle(self, limit=3600, dialog=None):
        """Runs until the player has control: skips cutscenes, waits for loads, answers dialogs."""
        waited = 0
        while waited < limit:
            busy = self.look().busy()
            if not busy:
                return
            waited += self.pass_(busy, dialog)
        raise Stuck(f'no control after {limit} frames: {self.snapshot.busy()}')

    def pass_(self, busy, dialog=None):
        """One step through what holds the player: skips a cutscene, answers a dialog, confirms a message, waits for
        a load. Returns the frames it took."""
        if busy == 'cutscene':
            self.tap('START', 4, 20)
            return 24
        if busy == 'dialog':
            self.answer(dialog)
            return 12
        if busy == 'message':
            self.tap('CROSS', 4, 20)
            return 24
        self.game.run(30)
        return 30

    def answer(self, wanted=None):
        """One step of a dialog: confirms the text, or picks the reply whose script is in `wanted` (else the first
        reply that runs a script, else the first)."""
        dialog = self.snapshot.dialog()
        if not dialog:
            return
        options = dialog['options']
        if not options:
            self.tap('CROSS', 4, 8)
            return
        choice = next((i for i, script in enumerate(options) if wanted and script in wanted), None)
        if choice is None:
            choice = next((i for i, script in enumerate(options) if script), 0)
        if dialog['index'] != choice:
            self.tap('DOWN' if dialog['index'] < choice else 'UP', 3, 6)
            return
        self.log(f'  reply {choice} of {options}')
        self.tap('CROSS', 4, 8)

    def route(self, x, y, z=None, close=24.0):
        me = self.me()
        game, buffer = self.game, me.object + 0x244
        game.write(buffer, struct.pack('<2i', 0x5A5A5A5A, 0x5A5A5A5A))
        game.call(G.PLOT_ROUTE, self.snapshot.u32(G.WORLD), struct.pack('<3f', me.x, me.y, me.z),
                  struct.pack('<3f', x, y, me.z if z is None else z), me.object, buffer, 16, float(close))
        for _ in range(20):
            points = struct.unpack('<32i', game.read(buffer, 128))
            if points[0] != 0x5A5A5A5A:
                break
            game.run(2)
        else:
            return []
        out = []
        for i in range(0, 32, 2):
            if points[i] == -1 and points[i + 1] == -1:
                break
            out.append((float(points[i]), float(points[i + 1])))
        return out

    def floor_at(self, x, y, z=None):
        """The height of the floor to stand on near (x, y, z), from the route lattice: an object's own z can be a
        ladder's foot or a box in the air. Without z, the floor of the nearest route point."""
        nodes = self.snapshot.route_nodes().values()
        weight = 0 if z is None else 4
        best = min(nodes, key=lambda n: math.hypot(n[0] - x, n[1] - y) + weight * abs(n[2] - (z or 0)), default=None)
        if best is None or math.hypot(best[0] - x, best[1] - y) > 700:
            return z
        return best[2]

    def game_path(self, x, y, z=None, close=24.0):
        """The game's own route to (x, y), whole: a long one comes back without its beginning, which is asked for in
        turn. [] when the game finds none."""
        points = self.route(x, y, z, close)
        for _ in range(8):
            self.look()
            me = self.me()
            if not points:
                return []
            if math.hypot(points[0][0] - me.x, points[0][1] - me.y) < 80:
                return points
            head = self.route(points[0][0], points[0][1], self.floor_at(points[0][0], points[0][1]))
            if not head:
                return []
            points = head + points
        return []

    def lattice_path(self, x, y, z=None):
        """The way to (x, y) along the level's route lattice, ending at (x, y); [] when there is none."""
        me = self.me()
        z = me.z if z is None else z
        nodes = self.snapshot.route_nodes()

        def near(px, py, pz):
            return sorted((math.hypot(n[0] - px, n[1] - py) + 4 * abs(n[2] - pz) + self.avoid.get(i, 0), i)
                          for i, n in nodes.items())[:4]

        goals = {index: cost for cost, index in near(x, y, z)}
        queue = [(cost, index, -1) for cost, index in near(me.x, me.y, me.z)]
        heapq.heapify(queue)
        came, best, end = {}, None, None
        while queue:
            cost, index, previous = heapq.heappop(queue)
            if index in came:
                continue
            came[index] = previous
            if index in goals and (best is None or cost + goals[index] < best):
                best, end = cost + goals[index], index
            if best is not None and cost > best:
                break
            node = nodes[index]
            for link in node[3]:
                if link not in came:
                    step = math.hypot(nodes[link][0] - node[0], nodes[link][1] - node[1]) + self.avoid.get(link, 0)
                    heapq.heappush(queue, (cost + step, link, index))
        if end is None:
            return []
        out = []
        while end != -1:
            out.append((nodes[end][0], nodes[end][1]))
            end = came[end]
        out.reverse()
        while len(out) > 1 and math.hypot(out[1][0] - me.x, out[1][1] - me.y) < math.hypot(out[1][0] - out[0][0], out[1][1] - out[0][1]):
            out.pop(0)
        return out + [(float(x), float(y))]

    def plan(self, x, y, z=None, close=24.0, lattice=False):
        """Waypoints to (x, y): the game's own route, or (when it has none, or `lattice` asks) the route lattice."""
        if not lattice:
            points = self.game_path(x, y, z, close)
            if points:
                return points + [(float(x), float(y))]
        return self.lattice_path(x, y, z)

    def steer(self, x, y, strength=1.0, buttons=()):
        me = self.me()
        lx, ly = G.stick_toward(self.snapshot.camera_yaw(), x - me.x, y - me.y, strength)
        self.game.pad(buttons, lx=lx, ly=ly)

    def monsters(self, within=None):
        me = self.me()
        out = [o for o in self.snapshot.objects() if o.monster and (within is None or o.distance(me.x, me.y) <= within)
               and abs(o.z - me.z) < 150]
        return sorted(out, key=lambda o: o.distance(me.x, me.y))

    def fight(self, target, limit=600):
        """Attacks one monster until it is dead or gone."""
        spent = 0
        while spent < limit:
            snapshot = self.look()
            if snapshot.busy():
                self.release()
                return
            monster = G.Object(snapshot, target.address)
            if monster.kind != target.kind or not monster.monster:
                break
            me = self.me()
            if monster.distance(me.x, me.y) > 70:
                self.steer(monster.x, monster.y)
                self.game.run(4)
                spent += 4
                continue
            self.steer(monster.x, monster.y, 0.6, ['CROSS'])
            self.game.run(4)
            self.steer(monster.x, monster.y, 0.6)
            self.game.run(4)
            spent += 8
        self.release()

    def goto(self, x, y, z=None, radius=40.0, fight=True, limit=7200, dialog=None, until=None, short=0.0):
        """Walks to (x, y), on the floor at height `z` when the level has several. True when there, or when `until()`
        says so; False when it stays stuck within `short` of it. Raises Stuck after `limit` frames."""
        waypoints, planned, spent, stuck, told = [], -10 ** 9, 0, 0, 0
        history, trail, target_z, lattice = [], [], z, False
        z = self.floor_at(x, y, target_z)
        while spent < limit:
            snapshot = self.look()
            if spent - told >= 600:
                told = spent
                me = self.me()
                self.log(f'  at ({me.x:.0f}, {me.y:.0f}, {me.z:.0f}) toward ({x:.0f}, {y:.0f}), next {waypoints[:2]}')
            if snapshot.busy():
                self.release()
                self.settle(dialog=dialog)
                waypoints, planned = [], -10 ** 9
                continue
            me = self.me()
            if math.hypot(x - me.x, y - me.y) <= radius and (z is None or abs(z - me.z) < 55) or until and until():
                self.release()
                return True
            if stuck >= 2 and math.hypot(x - me.x, y - me.y) <= short:
                self.release()
                return False
            if fight:
                near = self.monsters(160)
                if near:
                    self.fight(near[0])
                    waypoints, planned = [], -10 ** 9
                    history.clear()
                    spent += STEP
                    continue
            history.append((me.x, me.y))
            if not trail or math.hypot(me.x - trail[-1][0], me.y - trail[-1][1]) > 40:
                trail.append((me.x, me.y))
            if len(history) > 8 and math.hypot(me.x - history[-8][0], me.y - history[-8][1]) < 6:
                stuck += 1
                spent += self.back_off(trail, waypoints, stuck)
                history.clear()
                waypoints, planned, lattice = [], -10 ** 9, not lattice
                continue
            if spent - planned >= 180 or not waypoints:
                z = self.floor_at(x, y, target_z)
                waypoints = self.plan(x, y, z, max(radius - 8, 24.0), lattice)
                planned = spent
                self.look()
                me = self.me()
            while waypoints and math.hypot(waypoints[0][0] - me.x, waypoints[0][1] - me.y) < 36:
                waypoints.pop(0)
            tx, ty = waypoints[0] if waypoints else (x, y)
            self.steer(tx, ty)
            self.game.run(STEP)
            spent += STEP
        self.release()
        raise Stuck(f'did not reach ({x:.0f}, {y:.0f}) in {limit} frames, at ({self.me().x:.0f}, {self.me().y:.0f})')

    def back_off(self, trail, waypoints, count):
        """Out of a spot where the player no longer moves: back along the way it came, or (every third time) off in a
        random direction; the route point it was heading for costs more from now on. Returns the frames it took."""
        me = self.me()
        if waypoints:
            nodes = self.snapshot.route_nodes()
            index = min(nodes, key=lambda i: math.hypot(nodes[i][0] - waypoints[0][0], nodes[i][1] - waypoints[0][1]), default=None)
            if index is not None and math.hypot(nodes[index][0] - waypoints[0][0], nodes[index][1] - waypoints[0][1]) < 40:
                self.avoid[index] = self.avoid.get(index, 0) + 400
        while trail and math.hypot(trail[-1][0] - me.x, trail[-1][1] - me.y) < 60:
            trail.pop()
        frames = 20 + 10 * min(count, 6)
        if trail and count % 3:
            self.steer(*trail[-1])
        else:
            angle = self.random.uniform(0, 2 * math.pi)
            self.steer(me.x + 100 * math.cos(angle), me.y + 100 * math.sin(angle))
        self.game.run(frames)
        return frames

    def poke(self, target, limit=7200, dialog=None, front=None):
        """Walks to an object and uses it with the action button. `front`: stand on the side the object faces (NPCs).
        An object the first way does not reach (a ladder in a pit) is tried from the route points around it."""
        if front is None:
            front = bool(target.flags & G.CREATURE)
        x, y, reach = target.x, target.y, 46 + target.radius
        if front:
            angle = target.yaw * 2 * math.pi / 65536
            x, y = x + 42 * math.cos(angle), y + 42 * math.sin(angle)

        def ready():
            me = self.me()
            return self.snapshot.s32(G.POKE_PROMPT) != 0 and abs(target.x - me.x) <= reach and abs(target.y - me.y) <= reach

        nodes = self.snapshot.route_nodes().values()
        sides = sorted(nodes, key=lambda n: math.hypot(n[0] - target.x, n[1] - target.y) + 4 * abs(n[2] - self.floor_at(x, y, target.z)))
        for side in [None] + sides[:4]:
            if side is not None:
                self.log(f'  no prompt at {target}, trying from ({side[0]:.0f}, {side[1]:.0f})')
                self.goto(side[0], side[1], side[2], 45.0, limit=limit, dialog=dialog)
            self.goto(x, y, target.z, 26.0 if front else 30.0, limit=limit, dialog=dialog, until=ready, short=250.0)
            for _ in range(10):
                self.release(4)
                self.look()
                if ready():
                    self.tap('SQUARE', 4, 10)
                    return True
        raise Stuck(f'no prompt at {target}')

    def talk(self, target, wanted=None, limit=7200):
        """Talks to an NPC until the dialog ends."""
        self.poke(target, limit, front=True)
        for _ in range(40):
            if self.look().dialog():
                break
            self.game.run(5)
        else:
            raise Stuck(f'no dialog from {target}')
        spent = 0
        while self.look().busy() and spent < 3600:
            spent += self.pass_(self.snapshot.busy(), wanted)
        self.release(30)

    def enter(self, trigger, limit=7200, dialog=None):
        """Walks into a Trigger's box."""
        left, bottom, right, top = self.snapshot.unpack('4f', trigger.address + 0x4C)
        self.goto((left + right) / 2, (bottom + top) / 2, None, 30.0, limit=limit, dialog=dialog)
        self.release(30)
        self.settle(dialog=dialog)

    def hunt(self, done, limit=36000, within=None, match=None):
        """Kills monsters (those `match` accepts, when given), nearest first, until `done()` is true."""
        spent = 0
        while spent < limit:
            self.settle()
            if done():
                return True
            monsters = [m for m in self.monsters(within) if match is None or match(m)]
            if not monsters:
                self.game.run(30)
                spent += 30
                continue
            target = monsters[0]
            try:
                self.goto(target.x, target.y, target.z, 60.0, limit=3000)
            except Stuck as error:
                self.log(f'  {error}')
            spent += 300
        raise Stuck('the hunt did not finish')

    def travel(self, level=None, limit=3600):
        """Waits for the level to change (to `level`, a name prefix, when given) and for control in the new one."""
        spent, clock, name, left = 0, self.snapshot.clock(), self.snapshot.level(), False
        while spent < limit:
            snapshot = self.look()
            left = left or snapshot.clock() < clock or snapshot.level() != name or snapshot.busy() == 'loading'
            if left and not snapshot.busy() and snapshot.clock() >= 60 and self.me().object:
                if level and not snapshot.level().startswith(level):
                    raise Stuck(f'in {snapshot.level()}, not {level}')
                return
            spent += self.pass_(snapshot.busy()) if snapshot.busy() else self.wait(15)
        raise Stuck(f'no level change after {limit} frames (in {self.snapshot.level()}, {self.snapshot.busy()})')

    def await_flag(self, name, value=1, limit=3600):
        """Waits for a story flag, passing whatever comes up meanwhile."""
        spent = 0
        while spent < limit:
            self.settle()
            if self.flag(name) == value:
                return
            spent += self.wait(30)
        raise Stuck(f'{name} is {self.flag(name)}, not {value}, after {limit} frames')
